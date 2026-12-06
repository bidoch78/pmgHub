#pragma once

#include <pmgHubDevice.hpp>
#include <pmgWebSocket.hpp>

using namespace pmg::core;

namespace pmgHub {

    class wsClientSession {

        private:

            webSocket& _ws;
            device& _device;
            
        public:

            wsClientSession(webSocket& ws, device& dv);
            ~wsClientSession() = default;

            device& getDevice();
            webSocket& getWebSocket();

    };

}