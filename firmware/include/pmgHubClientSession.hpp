#pragma once

#include <pmgHubDevice.hpp>
#include <pmgWebSocket.hpp>

using namespace pmg::core;

namespace pmgHub {

    class wsClientSession {

        private:

            enum class procError : uint16_t {
                None                    = 0,
                InternalError           = 4000,
                InvalidData             = 4101,
                MissingTicket           = 4104,
                InvalidTicket           = 4105,
                PairingNotAvailaible    = 4103,
                InvalidCommand          = 4102,
                PairingReject           = 4110
            };

            struct processReturn {
                procError error;
                const char* message;
                processReturn(procError code) : error(code), message(getErrorMessage(code)) {}
                processReturn(procError code, const char* m) : error(code), message(m) {}
            };

            static constexpr const char* getErrorMessage(procError error) {
                switch (error) {
                    case procError::None:                   return "Success";
                    case procError::InvalidData:            return "Invalid data";
                    case procError::MissingTicket:          return "Missing ticket";
                    case procError::InvalidTicket:          return "Invalid ticket";
                    case procError::PairingNotAvailaible:   return "Unauthorized";
                    case procError::InternalError:          return "Internal error";
                    case procError::PairingReject:          return "Pairing rejected";
                    default:                                return "Unknown error";
                }
            };

            webSocket& _ws;
            device& _device;
            
            bool _authHasBeenRequested = false;
            
            processReturn deviceConnect(const JsonDocument& doc);
            processReturn sensorsRead(const JsonDocument& doc);
            processReturn pairingWindow(const JsonDocument& doc);
            processReturn deviceIdentify(const JsonDocument& doc);
            processReturn pairingCode(const JsonDocument& doc);
            processReturn deviceReject(const JsonDocument& doc);
            processReturn deviceSetName(const JsonDocument& doc);
            
        public:

            wsClientSession(webSocket& ws, device& dv);
            ~wsClientSession();
            
            device& getDevice();
            const device& getDevice() const ;

            webSocket& getWebSocket();
            const webSocket& getWebSocket() const;

            bool authHasBeenRequested();
            bool isConnected();

    };

}