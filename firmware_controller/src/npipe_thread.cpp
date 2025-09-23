#include "npipe_thread.h"

NPipeThread::NPipeThread(ConcurrentDeque<std::shared_ptr<Command>>& incomingQueue)
    : _incomingQueue(incomingQueue)
{
    AsyncComponent::setThreadName((char*)"NPipeThread");
}

NPipeThread::~NPipeThread() {
    stop();
    join();
}

bool NPipeThread::initialize() {
	std::cout << "[NPipe] NPipeThread::initialize() called" << std::endl;
    return true;
}

void NPipeThread::stop() {
	std::cout << "[NPipe] NPipeThread::stop() called" << std::endl;
    AsyncComponent::stop();
}

void NPipeThread::start(){
    std::cout << "[NPipe] NPipeThread::start() called" << std::endl;
    AsyncComponent::start();
}

void NPipeThread::run() {
    AsyncComponent::setRunning(true);
    std::cout << "[NPipe] NPipeThread::run() called" << std::endl;
    const char* fifo_path = "/tmp/fw_cmds";
    //    create FIFO if it doesn't exist
    if (access(fifo_path, F_OK) == -1) {
        if (mkfifo(fifo_path, 0644) != 0) {
            perror("mkfifo");
            return;
        }
    }

    std::cout << "[NPipe] Listening under " << fifo_path << std::endl;

    //    loop while running: open the FIFO for reading (this will block until a writer opens it),
    // read all lines until EOF (writer closed), then reopen and wait for next writer.
    while (AsyncComponent::isRunning()) {
        std::ifstream fifo(fifo_path);
        if (!fifo.is_open()) {
            std::cerr << "[NPipe] Failed to open FIFO, retrying..." << std::endl;
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            continue;
        }

        std::string line;
        while (AsyncComponent::isRunning() && std::getline(fifo, line)) {
            if (line.empty()) continue;              // ignore empty lines
            if (receiveCommand(line))
                std::cout << "[NPipe]: received command: " << line << std::endl;
            else
                std::cout << "[NPipe]: unknown command: " << line << std::endl;
        }

        //    when getline fails we likely hit EOF because writer closed.
        //    close and loop back to reopen and wait for next writer.
        fifo.clear();
        fifo.close();

        // small sleep to avoid busy reopen loop
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    std::cout << "[NPipe] exiting." << std::endl;
}

/*
<command> ::= "fabns" "fw" <type> 
<type> ::= "start" [<tid>] 
            | "pause" [<tid>] 
            | "resume" [<tid>]
            | "stop" [<tid>]
            | "write" <var> 
<var> ::= <name> <value>
<name> ::= <string>
<string> ::= <letter> | <letter><string>
value ::= <number> | <number><value>
*/

void parseCommand(const std::string command)  {
    // std::vector<std::string> tokens;
    // std::istringstream stream(command);
    // std::string token;
    // std::string next_token;

    // while (std::getline(stream, token, ' ')) {
    //     if (!token.empty()) {
    //         tokens.push_back(token);
    //     }
    // }



    // auto next = [&]() -> std::string
    // { 
    //     if (tokens.empty()) return "";
    //     std::string temp = tokens.front();
    //     tokens.erase(tokens.begin());
    //     return  temp;
    // };

    // while(next_token = next(tokens).empty()) {
    //     switch (next_token) {
    //     case "fabns":
    //         next_token = next(tokens);
    //     case "fw":
    //         next_token = next(tokens);
    //         break;
    //     case "start":
    //         next_token = next(tokens);
    //         if (next_token == "tid") {
    //             //    handle start command with thread ID
    //             std::cout << "Start command received for thread ID: " << next_token << std::endl;
    //         }
    //         break;
    //     case "pause":
    //         next_token = next(tokens);
    //         if (next_token == "tid") {
    //             //    handle pause command with thread ID
    //             std::cout << "Pause command received for thread ID: " << next_token << std::endl;
    //             //    command cmd = new 
    //         }
    //         break;
    //     case "resume":
    //         next_token = next(tokens);
    //         if (next_token == "tid") {
    //             //    handle resume command with thread ID
    //             std::cout << "Resume command received for thread ID: " << next_token << std::endl;
    //         }
    //         break;
    //     case "stop":
    //         next_token = next(tokens);
    //         if (next_token == "tid") {
    //             //    handle stop command with thread ID
    //             std::cout << "Stop command received for thread ID: " << next_token << std::endl;
    //         }
    //         break;
    //     case "write":
    //         next_token = next(tokens);
    //         if (next_token == "var") {
    //             std::string var_name = next(tokens);
    //             std::string var_value = next(tokens);
    //             //    handle write command with variable name and value
    //             std::cout << "Write command received for variable: " << var_name << " with value: " << var_value << std::endl;
    //         }
    //         break;
    //     default:
    //         //    handle unknown command 
    //         std::cerr << "Unknown command type: " << next_token << std::endl;
    //     }
    // }

    // return cmd; // type <Command>
}

bool NPipeThread::receiveCommand(const std::string& command) {
    {
        std::lock_guard<std::mutex> lock(_queueMutex);
        if (command.empty()) return false;
        _commandStrVet.push_back(command); // parsed_cmd substitute
        // debug: print only the pushed command (not entire queue) to reduce spam
        std::cout << "[NPipe]: queued commandStr: " << std::endl;
        // print fully commandStrVet
        for (const auto& cmd : _commandStrVet) {
            std::cout << "  " << cmd << std::endl;
        }
    }
    _cv.notify_one();
    return true;
}

// bool NPipeThread::receiveCommand(const std::string& command) {
//     {
//         std::lock_guard<std::mutex> lock(_queueMutex);
//         if (command.empty()) return false;

//         //    attempt to parse as a MoveElementRequest textproto
//    namoComm::MoveElementRequest req;
//         bool parsed = false;

//         //    if the writer sends a full textproto with braces, try parsing whole text.
//         if (google::protobuf::TextFormat::ParseFromString(command, &req)) {
//             parsed = true;
//         } else {
//             //    if the message is in a simpler single-line custom format, can parse manually,
//             // or attempt to extract a substring that is the textproto payload, etc.
//         }

//         if (parsed) {
//             auto cmd = Command::fromProto(req, FW::Command::Origin::NPIPE, /*priority=*/80);
//             // push high priority to front so it gets processed quickly
//             _incomingQueue.push_front(cmd);
//             std::cout << "[NPipe] parsed MoveElementRequest and enqueued command, protoType=" << cmd->payloadType() << std::endl;
//         } else {
//             // fallback: just push the raw text as a simple command or queue it for manual handling
//             // optionally store raw text in a Command that holds text as protobuf Any or as serialized data.
//             //    for minimal behavior, push the text into a simple std::string queue as before:
//             _commandStrVet.push_back(command);
//             std::cout << "[NPipe]: queued raw command: " << command << std::endl;
//         }
//     }
//     _cv.notify_one();
//     return true;
// }