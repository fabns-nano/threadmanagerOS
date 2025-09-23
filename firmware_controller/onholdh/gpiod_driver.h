#pragma once

#include "async_component.h"
#include <gpiod.h>

#include <string>
#include <functional>
#include <map>
#include <mutex>
#include <vector>
#include <poll.h>

/*
 Config (.cfg / INI) format example:

 [LED1]
 chip = gpiochip0
 offset = 24
 direction = out
 initial = 0
 edge = none
*/

class GpiodDriver : public AsyncComponent {
public:
    using EdgeCallback = std::function<void(const std::string& pin_name, bool rising)>;

    explicit GpiodDriver(const std::string& consumer = "gpiod_driver");
    ~GpiodDriver() override;

    //    load config .cfg file. Return true on success.
    bool load_config(const std::string &path);

    //    initialize (open chips and request lines). Call after load_config.
    void initialize() override;

    //    deinitialize and release resources.
    void deinitialize();

    //    set an output line by symbolic name. Returns true if ok.
    bool set_output(const std::string &pin_name, bool value);

    //    read input value into 'value' and return true if ok.
    bool read_input(const std::string &pin_name, bool &value);

    //    register callback for edge events on the named pin (must have edge != "none").
    //    returns true if callback registered.
    bool register_edge_callback(const std::string &pin_name, EdgeCallback cb);

    //    remove callback
    void unregister_edge_callback(const std::string &pin_name);

    //    asyncComponent run() override
    void run();

private:
    struct PinConfig {
        std::string name;
        std::string chip;   // e.g. "gpiochip0"
        unsigned int offset = 0;
        std::string direction = "in"; // "in" | "out"
        std::string edge = "none";    // "none" | "rising" | "falling" | "both"
        int initial = 0;              // used for outputs
    };

    struct PinHandle {
        PinConfig cfg;
        gpiod_chip* chip = nullptr;
        gpiod_line* line = nullptr;
        int event_fd = -1; // fd for poll (if edge requested)
    };

    std::string _consumer;
    std::map<std::string, PinConfig> _configs;
    std::map<std::string, PinHandle> _handles;
    std::map<std::string, EdgeCallback> _callbacks;

    std::mutex _mtx;

    // parse .cfg -> map<section, map<key, value>>
    bool parse_cfg_file(const std::string &path,
                        std::map<std::string, std::map<std::string, std::string>> &out) const;

    //    build pollfd list from current handles with event_fd >= 0
    std::vector<struct pollfd> build_pollfds_locked();

    //    helper to request line according to config
    bool request_line_locked(PinHandle &ph);

    //    helper to release line/chip
    void release_handle_locked(PinHandle &ph);
};
