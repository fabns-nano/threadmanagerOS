#include "gpiod_driver.h"

#include <fstream>
#include <iostream>
#include <cstring>
#include <unistd.h>
#include <sys/poll.h>
#include <sstream>
#include <algorithm>

static inline std::string trim(const std::string &s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

GpiodDriver::GpiodDriver(const std::string& consumer)
: _consumer(consumer)
{
}

GpiodDriver::~GpiodDriver()
{
    deinitialize();
    stop();
    join();
}

bool GpiodDriver::parse_cfg_file(const std::string &path,
    std::map<std::string, std::map<std::string, std::string>> &out) const
{
    std::ifstream ifs(path);
    if (!ifs.is_open()) {
        std::cerr << "GpiodDriver: failed to open cfg: " << path << std::endl;
        return false;
    }

    std::string line;
    std::string cur_section;
    while (std::getline(ifs, line)) {
        std::string s = trim(line);
        if (s.empty()) continue;
        if (s[0] == '#' || s[0] == ';') continue;

        if (s.front() == '[' && s.back() == ']') {
            cur_section = trim(s.substr(1, s.size() - 2));
            if (cur_section.empty()) {
                std::cerr << "GpiodDriver: empty section name in cfg\n";
                return false;
            }
            out[cur_section]; // ensure exists
            continue;
        }

        auto eq = s.find('=');
        if (eq == std::string::npos) continue; // ignore malformed lines
        std::string key = trim(s.substr(0, eq));
        std::string val = trim(s.substr(eq + 1));
        if (key.empty()) continue;
        if (cur_section.empty()) continue; // ignore key/value outside section
        out[cur_section][key] = val;
    }

    return true;
}

bool GpiodDriver::load_config(const std::string &path)
{
    std::map<std::string, std::map<std::string, std::string>> parsed;
    if (!parse_cfg_file(path, parsed)) return false;

    std::lock_guard<std::mutex> lk(_mtx);
    _configs.clear();

    for (const auto &sec : parsed) {
        const std::string &name = sec.first;
        const auto &kv = sec.second;

        PinConfig cfg;
        cfg.name = name;

        auto it_chip = kv.find("chip");
        auto it_offset = kv.find("offset");
        if (it_chip == kv.end() || it_offset == kv.end()) {
            std::cerr << "GpiodDriver: missing 'chip' or 'offset' for pin: " << name << std::endl;
            continue;
        }
        cfg.chip = it_chip->second;

        try {
            cfg.offset = static_cast<unsigned int>(std::stoul(it_offset->second));
        } catch (...) {
            std::cerr << "GpiodDriver: invalid offset for pin " << name << std::endl;
            continue;
        }

        auto it_dir = kv.find("direction");
        if (it_dir != kv.end()) cfg.direction = it_dir->second;

        auto it_edge = kv.find("edge");
        if (it_edge != kv.end()) cfg.edge = it_edge->second;

        auto it_init = kv.find("initial");
        if (it_init != kv.end()) {
            try {
                cfg.initial = std::stoi(it_init->second);
            } catch (...) {
                cfg.initial = 0;
            }
        }

        // normalize some strings to lower-case
        std::transform(cfg.direction.begin(), cfg.direction.end(), cfg.direction.begin(), ::tolower);
        std::transform(cfg.edge.begin(), cfg.edge.end(), cfg.edge.begin(), ::tolower);

        _configs[name] = cfg;
    }

    return true;
}

void GpiodDriver::initialize()
{
    std::lock_guard<std::mutex> lk(_mtx);

    // release any existing handles first
    for (auto &kv : _handles) {
        release_handle_locked(kv.second);
    }
    _handles.clear();

    // bool ok = true;
    for (auto &kv : _configs) {
        PinHandle ph;
        ph.cfg = kv.second;

        if (!request_line_locked(ph)) {
            std::cerr << "GpiodDriver: failed to request line for pin " << ph.cfg.name << std::endl;
            // ok = false;
            // continue: keep trying to init other pins
        }
        _handles[ph.cfg.name] = ph;
    }

    // return ok;
}

void GpiodDriver::deinitialize()
{
    std::lock_guard<std::mutex> lk(_mtx);
    for (auto &kv : _handles) {
        release_handle_locked(kv.second);
    }
    _handles.clear();
    _callbacks.clear();
}

bool GpiodDriver::request_line_locked(PinHandle &ph)
{
    //    open chip
    ph.chip = gpiod_chip_open_by_name(ph.cfg.chip.c_str());
    if (!ph.chip) {
        std::cerr << "GpiodDriver: failed to open chip " << ph.cfg.chip << " for pin " << ph.cfg.name << std::endl;
        return false;
    }

    ph.line = gpiod_chip_get_line(ph.chip, ph.cfg.offset);
    if (!ph.line) {
        std::cerr << "GpiodDriver: failed to get line offset " << ph.cfg.offset << " on " << ph.cfg.chip << std::endl;
        gpiod_chip_close(ph.chip);
        ph.chip = nullptr;
        return false;
    }

    int rv = 0;

    if (ph.cfg.direction == "out") {
        rv = gpiod_line_request_output(ph.line, _consumer.c_str(), ph.cfg.initial);
        if (rv < 0) {
            std::cerr << "GpiodDriver: request_output failed for " << ph.cfg.name << " : " << strerror(errno) << std::endl;
            gpiod_chip_close(ph.chip);
            ph.chip = nullptr;
            ph.line = nullptr;
            return false;
        }
        ph.event_fd = -1;
    } else {
        if (ph.cfg.edge == "rising") {
            rv = gpiod_line_request_rising_edge_events(ph.line, _consumer.c_str());
        } else if (ph.cfg.edge == "falling") {
            rv = gpiod_line_request_falling_edge_events(ph.line, _consumer.c_str());
        } else if (ph.cfg.edge == "both") {
            rv = gpiod_line_request_both_edges_events(ph.line, _consumer.c_str());
        } else {
            rv = gpiod_line_request_input(ph.line, _consumer.c_str());
        }

        if (rv < 0) {
            std::cerr << "GpiodDriver: request input/event failed for " << ph.cfg.name << " : " << strerror(errno) << std::endl;
            gpiod_chip_close(ph.chip);
            ph.chip = nullptr;
            ph.line = nullptr;
            return false;
        }

        if (ph.cfg.edge != "none") {
            ph.event_fd = gpiod_line_event_get_fd(ph.line);
            if (ph.event_fd < 0) {
                std::cerr << "GpiodDriver: event fd not available for " << ph.cfg.name << std::endl;
            }
        } else {
            ph.event_fd = -1;
        }
    }

    return true;
}

void GpiodDriver::release_handle_locked(PinHandle &ph)
{
    if (ph.line) {
        gpiod_line_release(ph.line);
        ph.line = nullptr;
    }
    if (ph.chip) {
        gpiod_chip_close(ph.chip);
        ph.chip = nullptr;
    }
    ph.event_fd = -1;
}

bool GpiodDriver::set_output(const std::string &pin_name, bool value)
{
    std::lock_guard<std::mutex> lk(_mtx);
    auto it = _handles.find(pin_name);
    if (it == _handles.end()) {
        std::cerr << "GpiodDriver: set_output: unknown pin: " << pin_name << std::endl;
        return false;
    }
    PinHandle &ph = it->second;
    if (!ph.line) {
        std::cerr << "GpiodDriver: set_output: line not requested for " << pin_name << std::endl;
        return false;
    }
    int rv = gpiod_line_set_value(ph.line, value ? 1 : 0);
    if (rv < 0) {
        std::cerr << "GpiodDriver: set_output failed for " << pin_name << " : " << strerror(errno) << std::endl;
        return false;
    }
    return true;
}

bool GpiodDriver::read_input(const std::string &pin_name, bool &value)
{
    std::lock_guard<std::mutex> lk(_mtx);
    auto it = _handles.find(pin_name);
    if (it == _handles.end()) {
        std::cerr << "GpiodDriver: read_input: unknown pin: " << pin_name << std::endl;
        return false;
    }
    PinHandle &ph = it->second;
    if (!ph.line) {
        std::cerr << "GpiodDriver: read_input: line not requested for " << pin_name << std::endl;
        return false;
    }
    int v = gpiod_line_get_value(ph.line);
    if (v < 0) {
        std::cerr << "GpiodDriver: read_input failed for " << pin_name << " : " << strerror(errno) << std::endl;
        return false;
    }
    value = (v != 0);
    return true;
}

bool GpiodDriver::register_edge_callback(const std::string &pin_name, EdgeCallback cb)
{
    std::lock_guard<std::mutex> lk(_mtx);
    auto it = _handles.find(pin_name);
    if (it == _handles.end()) {
        std::cerr << "GpiodDriver: register_edge_callback: unknown pin: " << pin_name << std::endl;
        return false;
    }
    if (it->second.cfg.edge == "none") {
        std::cerr << "GpiodDriver: register_edge_callback: pin not configured for edges: " << pin_name << std::endl;
        return false;
    }
    _callbacks[pin_name] = std::move(cb);
    return true;
}

void GpiodDriver::unregister_edge_callback(const std::string &pin_name)
{
    std::lock_guard<std::mutex> lk(_mtx);
    _callbacks.erase(pin_name);
}

std::vector<struct pollfd> GpiodDriver::build_pollfds_locked()
{
    std::vector<struct pollfd> fds;
    for (auto &kv : _handles) {
        PinHandle &ph = kv.second;
        if (ph.event_fd >= 0) {
            struct pollfd pfd;
            pfd.fd = ph.event_fd;
            pfd.events = POLLIN;
            pfd.revents = 0;
            fds.push_back(pfd);
        }
    }
    return fds;
}

void GpiodDriver::run()
{
    while (AsyncComponent::isRunning()) {
        std::vector<struct pollfd> fds;
        {
            std::lock_guard<std::mutex> lk(_mtx);
            fds = build_pollfds_locked();
        }

        if (fds.empty()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
            continue;
        }

        int rv = poll(fds.data(), static_cast<nfds_t>(fds.size()), 500);
        if (rv < 0) {
            if (errno == EINTR) continue;
            std::cerr << "GpiodDriver: poll failed: " << strerror(errno) << std::endl;
            continue;
        } else if (rv == 0) {
            continue;
        }

        std::lock_guard<std::mutex> lk(_mtx);
        for (const auto &pfd : fds) {
            if (pfd.revents & POLLIN) {
                for (auto &kv : _handles) {
                    PinHandle &ph = kv.second;
                    if (ph.event_fd == pfd.fd) {
                        struct gpiod_line_event ev;
                        int r = gpiod_line_event_read(ph.line, &ev);
                        if (r < 0) {
                            std::cerr << "GpiodDriver: event_read failed for " << ph.cfg.name << " : " << strerror(errno) << std::endl;
                            break;
                        }
                        bool rising = (ev.event_type == GPIOD_LINE_EVENT_RISING_EDGE);
                        auto cit = _callbacks.find(ph.cfg.name);
                        if (cit != _callbacks.end() && cit->second) {
                            try {
                                cit->second(ph.cfg.name, rising);
                            } catch (const std::exception &ex) {
                                std::cerr << "GpiodDriver: callback threw: " << ex.what() << std::endl;
                            }
                        }
                        break;
                    }
                }
            }
        }
    }
}


// 	//    set edge callback for a pin
// 	void set_edge_callback(const std::string& pin_name, EdgeCallback cb);

// 	//    set pin value (for outputs)
// 	bool set_pin_value(const std::string& pin_name, int value);

// 	//    get pin value (for inputs)
// 	int get_pin_value(const std::string& pin_name);

// 	//    poll for events (call in run loop)
// 	void poll_events();

// 	//    get pin names
// 	std::vector<std::string> get_pin_names() const;

// private:
// 	struct Pin {
// 		std::string name;
// 		gpiod_chip* chip = nullptr;
// 		gpiod_line* line = nullptr;
// 		int offset = -1;
// 		bool is_output = false;
// 		int initial_value = 0; // for outputs
// 		std::string edge; // "none", "rising", "falling", "both"
// 	};

// 	std::map<std::string, Pin> _pins; // pin name -> Pin struct
// 	std::vector<gpiod_line*> _poll_lines; // for polling events
// 	std::mutex _mutex; // for thread safety

//    edgeCallback _edge_callback; // callback for edge events
