// all under a firmware namespace
#pragma once

namespace FW {
	// put it back in TreeExecution class
	namespace TreeExecution{
		enum class NodeType {
			ROOT,
			COMMAND,
			RULE,
			CONDITION,
			ACTION
		};
	}
	namespace Command{
		//    fW::Command::Origin of the command 
		enum class Origin {
			UNKNOWN = 0,
			GRPC,
			NPipe,
			CMDR,   // commander generated (exception handling, etc.)
			DEVICE  // device-originated command (device error/status)
		};
		// status for commands
		enum class Status {
			UNK,
			CREATED,
			CONSUMED,
			WAITING,
			REFUSED,
			ACCEPTED,
			ISSUED,
			STOPPED,
			FAILED,
			DONE
		};
		enum class Type {
			UNKNOWN = 0,
			INIT_CONTROLLER,
			ON_OFF_DEVICE,
			MOVE_ELEMENT
		};
		struct MoveElementPayload {
			Type type = Type::MOVE_ELEMENT;
			int device;
			int motion_type;
			int unit;
			double x,y,z;
			double speed;
		};
	}
	//    simple lock mode
	enum class LockMode {
		SHARED,
		EXCLUSIVE
	};

	struct LockRequest {
		int deviceId;
		LockMode mode;
	};
}