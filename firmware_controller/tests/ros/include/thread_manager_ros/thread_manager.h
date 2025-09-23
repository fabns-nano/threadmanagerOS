#ifndef THREAD_MANAGER_H
#define THREAD_MANAGER_H

#include <ros/ros.h>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <map>
#include <functional>
#include <semaphore.h>
#include <chrono>

enum class FW::Command::Type { RESTART, STOP, START };

struct Command {
    FW::Command::Type type;
    int thread_id;
};

// thread Control Block
struct ThreadControlBlock {
    int id;
    std::thread worker;
    sem_t semaphore;                 // POSIX semaphore
    std::mutex mtx;
    std::condition_variable cv;
    bool should_run{true};
};

// scheduled Task descriptor
struct ScheduledTask {
    int thread_id;
    ros::Duration period;
    ros::Time next_run;
    bool recurring;
    std::function<void(int)> task;
    bool operator>(ScheduledTask const& other) const {
        return next_run > other.next_run;
    }
};

class ThreadManager {
public:
    ThreadManager(ros::NodeHandle& nh);
    ~ThreadManager();

    // basic thread control
    void startWorker(int id, std::function<void(int)> task);
    void stopWorker(int id);
    void restartWorker(int id, std::function<void(int)> task);

    // scheduler API
    void scheduleOnce(int id, ros::Duration delay, std::function<void(int)> task);
    void schedulePeriodic(int id, ros::Duration period, std::function<void(int)> task);

    void startCommandListener();
    void shutdown();

private:
    // core loops
    void commandLoop();
    void schedulerLoop();
    void workerWrapper(int id, std::function<void(int)> task);

    ros::NodeHandle& nh_;
    std::map<int, ThreadControlBlock> threads_;
    std::mutex threads_mtx_;

    // command queue
    std::queue<Command> command_queue_;
    std::mutex queue_mtx_;
    std::condition_variable queue_cv_;
    std::thread command_thread_;
    bool running_{true};

    // scheduler
    std::priority_queue<ScheduledTask, std::vector<ScheduledTask>, std::greater<>> schedule_queue_;
    std::mutex schedule_mtx_;
    std::condition_variable schedule_cv_;
    std::thread scheduler_thread_;
    bool scheduling_{true};
};

#endif // THREAD_MANAGER_H