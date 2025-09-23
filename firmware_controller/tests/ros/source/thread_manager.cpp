// #include "thread_manager_ros/thread_manager.h"
#include <iostream>
#include <sstream>

ThreadManager::ThreadManager(ros::NodeHandle& nh)
    : nh_(nh)
{
    startCommandListener();
    scheduler_thread_ = std::thread(&ThreadManager::schedulerLoop, this);
}

ThreadManager::~ThreadManager() {
    shutdown();
}

void ThreadManager::startWorker(int id, std::function<void(int)> task) {
    std::lock_guard<std::mutex> lock(threads_mtx_);
    if (threads_.count(id)) {
        ROS_WARN("Worker %d already exists", id);
        return;
    }
    ThreadControlBlock tcb;
    tcb.id = id;
    sem_init(&tcb.semaphore, 0, 0);
    tcb.worker = std::thread(&ThreadManager::workerWrapper, this, id, task);
    threads_[id] = std::move(tcb);
    ROS_INFO("Started worker %d", id);
}

void ThreadManager::stopWorker(int id) {
    std::lock_guard<std::mutex> lock(threads_mtx_);
    auto it = threads_.find(id);
    if (it == threads_.end()) {
        ROS_WARN("No such worker %d to stop", id);
        return;
    }
    {
        std::lock_guard<std::mutex> tlock(it->second.mtx);
        it->second.should_run = false;
    }
    it->second.cv.notify_all();
    sem_post(&it->second.semaphore);
    if (it->second.worker.joinable()) it->second.worker.join();
    sem_destroy(&it->second.semaphore);
    threads_.erase(it);
    ROS_INFO("Stopped worker %d", id);
}

void ThreadManager::restartWorker(int id, std::function<void(int)> task) {
    stopWorker(id);
    startWorker(id, task);
}

void ThreadManager::scheduleOnce(int id, ros::Duration delay, std::function<void(int)> task) {
    ros::Time now = ros::Time::now();
    ScheduledTask st{ id, ros::Duration(0), now + delay, false, task };
    std::lock_guard<std::mutex> lock(schedule_mtx_);
    schedule_queue_.push(st);
    schedule_cv_.notify_one();
}

void ThreadManager::schedulePeriodic(int id, ros::Duration period, std::function<void(int)> task) {
    ros::Time now = ros::Time::now();
    ScheduledTask st{ id, period, now + period, true, task };
    std::lock_guard<std::mutex> lock(schedule_mtx_);
    schedule_queue_.push(st);
    schedule_cv_.notify_one();
}

void ThreadManager::schedulerLoop() {
    while (scheduling_) {
        std::unique_lock<std::mutex> lock(schedule_mtx_);
        if (schedule_queue_.empty()) {
            schedule_cv_.wait(lock);
        } else {
            auto next = schedule_queue_.top();
            ros::Time now = ros::Time::now();
            if (next.next_run <= now) {
                // Trigger



                sem_post(&threads_[next.thread_id].semaphore);
                
                
                schedule_queue_.pop();
                if (next.recurring) {
                    next.next_run = now + next.period;
                    schedule_queue_.push(next);
                }
            } else {
                // Sleep until next_run or new schedule
                ros::Duration wait = next.next_run - now;
                schedule_cv_.wait_for(lock, std::chrono::duration<double>(wait.toSec()));
            }
        }
    }
}

void ThreadManager::startCommandListener() {
    command_thread_ = std::thread(&ThreadManager::commandLoop, this);
}

void ThreadManager::commandLoop() {
    ROS_INFO("Command listener started. Commands: restart/stop/start/schedule_once/schedule_periodic <id> <sec>");
    std::string line;
    while (running_ && std::getline(std::cin, line)) {
        std::istringstream iss(line);
        std::string cmd;
        int id;
        double sec;
        iss >> cmd >> id;
        if (cmd == "schedule_once") {
            iss >> sec;
            scheduleOnce(id, ros::Duration(sec), [&](int tid){ ROS_INFO("One-time task on %d","tid"); });
        } else if (cmd == "schedule_periodic") {
            iss >> sec;
            schedulePeriodic(id, ros::Duration(sec), [&](int tid){ ROS_INFO("Periodic task on %d","tid"); });
        } else {
            FW::Command::Type type;
            if (cmd == "restart") type = FW::Command::Type::RESTART;
            else if (cmd == "stop") type = FW::Command::Type::STOP;
            else if (cmd == "start") type = FW::Command::Type::START;
            else {
                ROS_WARN("Unknown command: %s", cmd.c_str());
                // continue;
            }
            {
                std::lock_guard<std::mutex> lock(queue_mtx_);
                command_queue_.push({type, id});
            }
            queue_cv_.notify_one();
            // std::unique_lock<std::mutex> qlock(queue_mtx_);


            queue_cv_.wait(qlock, [this]{ return !command_queue_.empty(); });

            Command c = command_queue_.front(); command_queue_.pop();
            if (c.type == FW::Command::Type::RESTART) restartWorker(c.thread_id, [&](int tid){ ROS_INFO("Worker %d: restarted.", tid); });
            else if (c.type == FW::Command::Type::STOP) stopWorker(c.thread_id);
            else if (c.type == FW::Command::Type::START) startWorker(c.thread_id, [&](int tid){ ROS_INFO("Worker %d: started.", tid); });
        }
    }
    ROS_INFO("Command listener terminating");
}

void ThreadManager::workerWrapper(int id, std::function<void(int)> task) {
    ThreadControlBlock* tcb;
    {
        std::lock_guard<std::mutex> lock(threads_mtx_);
        tcb = &threads_.at(id);
    }
    while (true) {
        sem_wait(&tcb->semaphore);
        std::unique_lock<std::mutex> lock(tcb->mtx);
        if (!tcb->should_run) break;
        lock.unlock();
        task(id);
    }
    ROS_INFO("Worker %d exiting", id);
}

void ThreadManager::shutdown() {
    running_ = false;
    scheduling_ = false;
    queue_cv_.notify_all();
    schedule_cv_.notify_all();
    if (command_thread_.joinable()) command_thread_.join();
    if (scheduler_thread_.joinable()) scheduler_thread_.join();

    std::lock_guard<std::mutex> lock(threads_mtx_);
    for (auto& kv : threads_) {
        {
            std::lock_guard<std::mutex> tlock(kv.second.mtx);
            kv.second.should_run = false;
        }
        sem_post(&kv.second.semaphore);
        if (kv.second.worker.joinable()) kv.second.worker.join();
        sem_destroy(&kv.second.semaphore);
    }
    threads_.clear();
}