// main.cpp
// #include "thread_pool.h"
// #include "async_component.h"
#include "components.h"
#include "thread_pool.h"

#include <csignal>
#include <vector>
#include <memory>
#include <iostream>
#include <thread>
#include <chrono>
#include <atomic>

//    flag to control the main loop
static std::atomic<bool> keepRunning{false};

std::string siglookup(int signum) {
    switch(signum) {
        case SIGINT: return "SIGINT";
        case SIGTERM: return "SIGTERM"; // std when calling kill <pid> // unless kill -9:SIGKILL
        case SIGHUP: return "SIGHUP";
        case SIGQUIT: return "SIGQUIT";
        default: return "Unknown Signal";
    }
}

//    signal handler to allow graceful shutdown
void signalHandler(int signum) {
    std::cout << "[FW] Signal " << siglookup(signum) << " received, shutting down..." << std::endl;
    keepRunning.store(false);
}

int main(int argc, char** argv) { // set log level latter with args

    try {
        //    register signal handlers for graceful shutdown
        std::signal(SIGINT, signalHandler);
        std::signal(SIGTERM, signalHandler);
        std::signal(SIGHUP, signalHandler);
        std::signal(SIGQUIT, signalHandler);

        //    create dependency injector to obtain configured components
        Components injector;

        //    initialize all components (sequentially)
        std::cout << "[FW] Initializing firmware threads..." << std::endl;
        if(!injector.initializeAll()){
            std::cout << "[FW] Error Initializing..." << std::endl;
            return -1;
        }
        std::cout << "[FW] All firmware components initialized. " << std::endl;

        std::cout << "[FW] Starting firmware threads..." << std::endl;
        injector.startAll();
        // wait 3 sec to start up
        std::this_thread::sleep_for(std::chrono::seconds(3));
        std::cout << "[FW] All firmware components started. " << std::endl;


        //    moved to Components ThreadPool    
            // //    create a thread pool — choose size according to need
            // size_t pool_size = std::max<size_t>(1, static_cast<size_t>(std::thread::hardware_concurrency()));
            //    threadPool pool(pool_size);

        //    main loop: wait until signal/some interfacing maybe
        // in standby
        std::cout << "[FW] Firmware main loop running." << std::endl;
        keepRunning.store(true);
        while (keepRunning.load()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
            // system("pause");
        }
        
                //    move to Components ThreadPool
                    // //    shutdown the pool explicitly (optional; destructor will do it)
                    // pool.shutdown();

        std::cout << "[FW] Shutdown requested. Stopping and Joining components..." << std::endl;
        injector.stopAll();
        injector.joinAll();
        std::cout << "[FW] All firmware components stopped and joined. Exited Cleanly." << std::endl;
                    
        // give it 3 seconds to shutdown gracefully        
        std::this_thread::sleep_for(std::chrono::seconds(3));
        return 0;
    } catch (const std::exception& e) { // wish it never happens
        std::cerr << "[FW] Exception occurred: " << e.what() << std::endl;
        return 1;
    } catch (...) {
        std::cerr << "[FW] Unknown exception occurred." << std::endl;
        return 1;
    }
}
