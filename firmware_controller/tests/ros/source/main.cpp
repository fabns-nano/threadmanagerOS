#include <ros/ros.h>
#include "thread_manager_ros/thread_manager.h"

auto heartbeatTask = [](int id){ ROS_INFO("Heartbeat from %d", id); ros::Duration(1.0).sleep(); };
// sample custom task with workload
auto customTask = [](int id){ ROS_INFO("Custom task %d", id); ros::Duration(2.0).sleep(); };

int main(int argc, char** argv) {
    ros::init(argc, argv, "thread_manager_node");
    ros::NodeHandle nh;
    ThreadManager manager(nh);

    manager.startWorker(1, heartbeatTask);
    manager.startWorker(2, customTask);

    // Schedule: one-time on worker 1 after 5s
    manager.scheduleOnce(1, ros::Duration(5.0), heartbeatTask);
    // Schedule: periodic on worker 2 every 3s
    manager.schedulePeriodic(2, ros::Duration(3.0), customTask);

    ros::AsyncSpinner spinner(0);
    spinner.start();
    ros::waitForShutdown();
    manager.shutdown();
    return 0;
}