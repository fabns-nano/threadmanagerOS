// grpc_move_client.cpp
#include <grpcpp/grpcpp.h>
#include <iostream>
#include <thread>
#include <chrono>
#include <string>

// Adjust includes to match generated files' locations/names
// Common generated headers:
#include "../../protobuf/tests/all_protos.grpc.pb.h"
#include "../../protobuf/tests/all_protos.pb.h"

using namespace std::chrono_literals;

int main(int argc, char** argv) {
    // Usage: ./grpc_move_client <address> [count] [interval_ms]
    // Example: ./grpc_move_client 127.0.0.1:50051 5 200
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <server_address> [count] [interval_ms]\n";
        return 1;
    }
    std::string address = argv[1];
    int count = 1;
    int interval_ms = 1000;
    if (argc >= 3) count = std::stoi(argv[2]);
    if (argc >= 4) interval_ms = std::stoi(argv[3]);

    // Create channel & stub for ScanheadService (moveElement is in ScanheadService)
    auto channel = grpc::CreateChannel(address, grpc::InsecureChannelCredentials());
    std::unique_ptr<NamoComm::ScanheadService::Stub> stub = NamoComm::ScanheadService::NewStub(channel);

    for (int i = 0; i < count; ++i) {
        NamoComm::MoveElementRequest req;

        // Set Device (fields depend on Device proto)
        // Example from sample:
        // {"device":{"id":"kScanHeadCoarseDriveZ","idx":0}, ...}
        // If Device message has set_id() and set_idx():
        if (req.has_device() || true) {
            auto dev = req.mutable_device(); // creates nested Device message
            dev->set_id(NamoComm::IdOfDevice::kScanHeadCoarseDriveZ); // adjust enum value as needed
            dev->set_idx(0);
        }

        // Set Motion type enum (adjust enum name if different)
        // Assuming enum placed under namoenums::MotionType and name kRelative
        // If enum values differ, replace with enum identifier
        req.set_type(NamoComm::MotionType::kRelative);

        // Set unit enum (replace KNoneUnit with actual enum identifier in proto)
        req.set_unit(NamoComm::IdOfUnit::KNoneUnit);

        // Set axes
        auto axes = req.mutable_axes();
        axes->set_x(0.0);
        axes->set_y(0.0);
        axes->set_z(-30.0);

        // speed
        req.set_speed(0.0);

        // Optionally set lastUpdated timestamp
        // auto now = google::protobuf::Timestamp();
        // now.set_seconds(std::time(nullptr));
        // req.mutable_lastupdated()->CopyFrom(now);

        // Make RPC call
        NamoComm::MoveElementResponse resp;
        grpc::ClientContext ctx;

        grpc::Status status = stub->moveElement(&ctx, req, &resp);

        if (status.ok()) {
            std::cout << "[client] moveElement RPC succeeded (iteration " << i << ")\n";
            // print response
            std::cout << resp.DebugString() << std::endl;
            // Optionally print some response fields:
            // if (resp.has_request()) { std::cout << resp.request().DebugString() << std::endl; }
        } else {
            std::cerr << "[client] moveElement RPC failed: " << status.error_code()
                      << " - " << status.error_message() << std::endl;
        }

        if (i + 1 < count) std::this_thread::sleep_for(std::chrono::milliseconds(interval_ms));
    }

    return 0;
}
