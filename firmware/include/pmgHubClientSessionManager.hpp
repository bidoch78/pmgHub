#pragma once

#include <pmgHubServicesBase.hpp>
#include <pmgHubClientSession.hpp>
#include <pmgUtils.hpp>
#include <pmgLockGuard.hpp>
// #include <map>
// #include <Arduino.h>
// #include <pmgHubDevice.h>
// #include <pmgHubWebSocket.h>

#include <cstdint>
#include <freertos/semphr.h>

namespace pmgHub {

    class wsClientSessionManager : public servicesBase {

        private:

            uint32_t _pingInterval = 0;
            uint32_t _pongTimeout = 0;
            uint32_t _checkInterval = 0;
            uint32_t _authenticationTimeout = 0;
            uint32_t _lastHeartBeatCall = 0;
            SemaphoreHandle_t _mutex = nullptr;

            struct cSocketData {
                wsClientSession clientSession;
                uint32_t lastPing;
                uint32_t lastPong;
                bool awaitingPong;
                uint32_t createdAt;
                cSocketData(webSocket& ws, device& dv): clientSession(ws, dv) {
                    uint32_t now = pmg::util::time::millis();
                    lastPing = 0;
                    lastPong = now;
                    createdAt = now;
                    awaitingPong = false;
                }
            };

            std::map<dUID_t, cSocketData> _cSockets;
            uint32_t _lastExecSendSensorValuesMs = 0;
            
            cSocketData* getBySocketFDLocked(int socketfd);
            bool removeLocked(const dUID_t& clientUID);

        public:

            inline static uint32_t execSendSensorValuesMs = 50;

            wsClientSessionManager(uint32_t pingInterval, uint32_t pongTimeout, uint32_t checkInterval, uint32_t authenticationTimeout);
            
            ~wsClientSessionManager();

            wsClientSession& add(webSocket& ws, device& dv);

            bool close(const dUID_t& clientUID, uint32_t error = 4200, const std::string& message = "device.reject");
            bool remove(const dUID_t& clientUID);
            
            void checkHeartbeat();

            wsClientSession* find(const dUID_t& clientUID);
            wsClientSession* find(const device& dev);

            void broadcastToWebAdmin(const JsonDocument& message);
            void sendToDevice(const dUID_t& clientUID, const JsonDocument& message);
            void sendSensorValues();

            uint32_t countSessions();

            wsClientSession* getFirstAdmin();

    };

}