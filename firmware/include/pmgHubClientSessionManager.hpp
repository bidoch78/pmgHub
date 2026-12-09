#pragma once

#include <pmgHubServicesBase.hpp>
#include <pmgHubClientSession.hpp>
#include <pmgUtils.hpp>
// #include <map>
// #include <Arduino.h>
// #include <pmgHubDevice.h>
// #include <pmgHubWebSocket.h>

#include <cstdint>

namespace pmgHub {

    class wsClientSessionManager : public servicesBase {

        private:

            uint32_t _pingInterval = 0;
            uint32_t _pongTimeout = 0;
            uint32_t _checkInterval = 0;
            uint32_t _authenticationTimeout = 0;
            uint32_t _lastHeartBeatCall = 0;

            struct cSocketData {
                wsClientSession clientSession;
                uint32_t lastPing;
                uint32_t lastPong;
                bool awaitingPong;
                uint32_t pongDeadline;
                uint32_t nextPing;
                uint32_t createdAt;
                cSocketData(webSocket& ws, device& dv, uint32_t pingInterval): clientSession(ws, dv) {
                    uint32_t now = pmg::util::time::millis();
                    lastPing = 0;
                    lastPong = now;
                    pongDeadline = 0;
                    nextPing = now + pingInterval;
                    createdAt = now;
                    awaitingPong = false;
                }
            };

            std::map<dUID_t, cSocketData> _cSockets;

            cSocketData* getBySocketFD(int socketfd);

        public:

            wsClientSessionManager(uint32_t pingInterval, uint32_t pongTimeout, uint32_t checkInterval, uint32_t authenticationTimeout):
                    _pingInterval(pingInterval), _pongTimeout(pongTimeout), _checkInterval(checkInterval), _authenticationTimeout(authenticationTimeout) {}
            
            ~wsClientSessionManager() = default;

            wsClientSession& add(webSocket& ws, device& dv);

            bool close(const dUID_t& clientUID, uint32_t error = 4200, const std::string& message = "device.reject");
            bool remove(const dUID_t& clientUID);
            
//             void checkHeartbeat();

            wsClientSession* getById(const dUID_t& clientUID);

//             void broadcastToWebAdmin(const std::string& message);
//             void sendToDevice(const dUID_t& clientUID, const std::string& message);

            uint32_t countSessions();

    };

}