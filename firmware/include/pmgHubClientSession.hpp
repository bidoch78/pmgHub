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
            ~wsClientSession();
            
            device& getDevice();
            const device& getDevice() const ;

            webSocket& getWebSocket();
            const webSocket& getWebSocket() const;

            bool isConnected();

    };

}