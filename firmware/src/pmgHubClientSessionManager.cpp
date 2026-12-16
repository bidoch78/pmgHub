#include <pmgHubClientSessionManager.hpp>
#include <pmgLog.hpp>
#include <pmgHubServices.hpp>
#include <pmgHubJson.hpp>
#include <cstdlib>

namespace pmgHub {

    wsClientSessionManager::wsClientSessionManager(uint32_t pingInterval, uint32_t pongTimeout, uint32_t checkInterval, uint32_t authenticationTimeout):
            _pingInterval(pingInterval), _pongTimeout(pongTimeout), _checkInterval(checkInterval), _authenticationTimeout(authenticationTimeout),
            _mutex(xSemaphoreCreateMutex()) {
        if (_mutex == nullptr) {
            LOG_SYSTEM(pmg::core::Log::MEMORY, "Unable to create client session manager mutex");
        }
    }

    wsClientSessionManager::~wsClientSessionManager() {
        if (_mutex != nullptr) vSemaphoreDelete(_mutex);
    }

    wsClientSession& wsClientSessionManager::add(webSocket& ws, device& dv) {

        std::size_t sessionCount = 0;
        wsClientSession* session = nullptr;

        {
            const LockGuard lock(_mutex);
            if (!lock.locked()) {
                LOG_SYSTEM(pmg::core::Log::MEMORY, "Unable to lock client session manager");
                std::abort();
            }

            auto result = _cSockets.try_emplace(dv.getUID(), ws, dv);
            session = &result.first->second.clientSession;
            sessionCount = _cSockets.size();
        }

        LOG_NETWORK(pmg::core::Log::WEBSOCKET, "wsClientSessionManager - add socket: fd=%d device:%s", ws.getSocketFd(), dv.getUID().c_str());
        LOG_NETWORK(pmg::core::Log::WEBSOCKET, "wsClientSessionManager - NB SESSIONS: %zu", sessionCount);

        ws.onMessage([this](int socketfd) {

            const LockGuard lock(_mutex);
            if (!lock.locked()) {
                LOG_SYSTEM(pmg::core::Log::MEMORY, "Unable to lock client session manager");
                return;
            }

            cSocketData* socketData = getBySocketFDLocked(socketfd);
            if (socketData == nullptr) return;
            
            // Here we update also the pong
            // Just to avoid to send a ping
            socketData->lastPing = pmg::util::time::millis();
            socketData->lastPong = pmg::util::time::millis();
            socketData->awaitingPong = false;

        });

        ws.onClose([this](int socketfd, int32_t code, const std::string& message) {

            dUID_t clientUID;
            {
                const LockGuard lock(_mutex);
                if (!lock.locked()) {
                    LOG_SYSTEM(pmg::core::Log::MEMORY, "Unable to lock client session manager");
                    return;
                }

                cSocketData* socketData = getBySocketFDLocked(socketfd);
                if (socketData == nullptr) return;

                clientUID = socketData->clientSession.getDevice().getUID();
                LOG_NETWORK(pmg::core::Log::WEBSOCKET, "wsClientSessionManager onClose (%s) - WebSocket %d", clientUID.c_str(), socketfd);
                removeLocked(clientUID);
            }

            _services->deviceCloseConnection(clientUID);

        });

        ws.onPong([this](int socketfd) {

            const LockGuard lock(_mutex);
            if (!lock.locked()) {
                LOG_SYSTEM(pmg::core::Log::MEMORY, "Unable to lock client session manager");
                return;
            }

            cSocketData* socketData = getBySocketFDLocked(socketfd);
            if (socketData == nullptr) return;
            
            //If no ping has been sent
            if (!socketData->awaitingPong) return;

            //Refresh data
            socketData->lastPong = pmg::util::time::millis();
            socketData->awaitingPong = false;

        });

        return *session;

    }

    bool wsClientSessionManager::close(const dUID_t& clientUID, uint32_t error, const std::string& message) {

        const LockGuard lock(_mutex);
        if (!lock.locked()) {
            LOG_SYSTEM(pmg::core::Log::MEMORY, "Unable to lock client session manager");
            return false;
        }

        auto it = _cSockets.find(clientUID);
        if (it == _cSockets.end()) return false;

        wsClientSession& client = it->second.clientSession;
        LOG_NETWORK(pmg::core::Log::WEBSOCKET, "wsClientSessionManager close (%s) - WebSocket %d", clientUID.c_str(), client.getWebSocket().getSocketFd());

        if (client.isConnected()) client.getWebSocket().close(error, message);

        return true;
        
    }

    bool wsClientSessionManager::remove(const dUID_t& clientUID) {

        const LockGuard lock(_mutex);
        if (!lock.locked()) {
            LOG_SYSTEM(pmg::core::Log::MEMORY, "Unable to lock client session manager");
            return false;
        }

        return removeLocked(clientUID);
        
    }

    bool wsClientSessionManager::removeLocked(const dUID_t& clientUID) {
        auto it = _cSockets.find(clientUID);
        if (it == _cSockets.end()) return false;

        it->second.clientSession.getDevice().setConnected(false);
        _cSockets.erase(it);

        LOG_NETWORK(pmg::core::Log::WEBSOCKET, "wsClientSessionManager removed: %s", clientUID.c_str());
        LOG_NETWORK(pmg::core::Log::WEBSOCKET, "wsClientSessionManager - NB SESSIONS: %zu", _cSockets.size());

        return true;
    }

    void wsClientSessionManager::checkHeartbeat() {

        const uint32_t now = pmg::util::time::millis();

        std::vector<dUID_t> toRemove;
        std::vector<dUID_t> toNotify;

        {
            const LockGuard lock(_mutex);
            if (!lock.locked()) {
                LOG_SYSTEM(pmg::core::Log::MEMORY, "Unable to lock client session manager");
                return;
            }

            if (_lastHeartBeatCall && (now - _lastHeartBeatCall) < _checkInterval) return;
            _lastHeartBeatCall = now;

            for (auto& [uid, socket] : _cSockets) {
            
                webSocket& ws = socket.clientSession.getWebSocket();
            
                if (ws.getReadyState() == webSocketState::CLOSED) {
                    toNotify.push_back(uid);
                    toRemove.push_back(uid);
                    continue;
                }

                if (ws.getReadyState() != webSocketState::OPEN) continue;

                // Check if client is authenticated
                if (!socket.clientSession.authHasBeenRequested()) {
                    if ((now - socket.createdAt) > _authenticationTimeout) {
                        LOG_NETWORK(pmg::core::Log::WEBSOCKET, "wsClientSessionManager - Authentication timeout %s", uid.c_str());
                        toNotify.push_back(uid);
                        toRemove.push_back(uid);
                        ws.close();
                        continue;
                    }                
                }

                // Waiting a Pong
                if (socket.awaitingPong) {

                    if ((now - socket.lastPing) >= _pongTimeout) {
                        LOG_NETWORK(pmg::core::Log::WEBSOCKET, "wsClientSessionManager - Heartbeat timeout %s", uid.c_str());
                        toRemove.push_back(uid);
                        ws.close();
                    }

                    continue;
                }

                // Wait until the next ping interval has elapsed.
                if ((now - socket.lastPong) < _pingInterval) continue;

                socket.awaitingPong = true;
                socket.lastPing = now;

                // send ping
                if (ws.ping() == ESP_FAIL) {
                    toRemove.push_back(uid);
                    ws.close();
                }
            }

        }        

        for (const auto& uid : toNotify) _services->deviceCloseConnection(uid);
        for (const auto& uid : toRemove) remove(uid);

    }

    wsClientSession* wsClientSessionManager::find(const dUID_t& clientUID) {

        const LockGuard lock(_mutex);
        if (!lock.locked()) {
            LOG_SYSTEM(pmg::core::Log::MEMORY, "Unable to lock client session manager");
            return nullptr;
        }

        auto it = _cSockets.find(clientUID);
        if (it == _cSockets.end()) return nullptr;
        return &it->second.clientSession;  

    }

    wsClientSession* wsClientSessionManager::find(const device& dev) {

        const LockGuard lock(_mutex);
        if (!lock.locked()) {
            LOG_SYSTEM(pmg::core::Log::MEMORY, "Unable to lock client session manager");
            return nullptr;
        }

        auto it = _cSockets.find(dev.getUID());
        if (it == _cSockets.end()) return nullptr;
        return &it->second.clientSession;  

    }

    wsClientSessionManager::cSocketData* wsClientSessionManager::getBySocketFDLocked(int socketfd) {

        for (auto& [uid, data] : _cSockets) {
            if (data.clientSession.getWebSocket().getSocketFd() == socketfd) return &data;
        }

        return nullptr;    

    }

    uint32_t wsClientSessionManager::countSessions() {
        const LockGuard lock(_mutex);
        if (!lock.locked()) {
            LOG_SYSTEM(pmg::core::Log::MEMORY, "Unable to lock client session manager");
            return 0;
        }
        return _cSockets.size();
    }

    wsClientSession* wsClientSessionManager::getFirstAdmin() {
        for (auto& [uid, data] : _cSockets) {
            device& dv = data.clientSession.getDevice();
            if (dv.isWebAdmin() && dv.isConnected()) return &data.clientSession;
        }
        return nullptr;   
    }

    //////////////////////////
    //////////////////////////

    void wsClientSessionManager::broadcastToWebAdmin(const JsonDocument& message) {

        for (auto& [uid, data] : _cSockets) {
            device& dv = data.clientSession.getDevice();
            if (dv.isWebAdmin() && dv.isConnected()) data.clientSession.getWebSocket().sendJson(message);
        }

    }

    void wsClientSessionManager::sendToDevice(const dUID_t& clientUID, const JsonDocument& message) {

        for (auto& [uid, data] : _cSockets) {
            device& dv = data.clientSession.getDevice();
            if (dv.getUID() == clientUID && dv.isConnected()) data.clientSession.getWebSocket().sendJson(message);
        }

    }

    void wsClientSessionManager::sendSensorValues() {

        //Avoid to call with high frequency
        uint32_t now = pmg::util::time::millis();
        if (now - _lastExecSendSensorValuesMs < wsClientSessionManager::execSendSensorValuesMs) return;
        _lastExecSendSensorValuesMs = now;

        const LockGuard lock(_mutex);
        if (!lock.locked()) {
            LOG_SYSTEM(pmg::core::Log::MEMORY, "Unable to lock client session manager");
            return;
        }

        JsonDocument sendMsg;
        sendMsg["type"] = "sensors.value";
        JsonObject sendData = sendMsg["data"].to<JsonObject>();

        for (auto& [uid, data] : _cSockets) {
            
            device& dv = data.clientSession.getDevice();
            if (!(dv.isConnected() && data.clientSession.authHasBeenRequested())) continue;
        
            const std::vector<pmg::core::sensor::sensorData>& valuesToSend = dv.sensorsValueToSend();
            if (valuesToSend.empty()) continue;

            webSocket& ws = data.clientSession.getWebSocket();
            if (!ws.isConnected()) continue;

            //Send data
            sendData.clear();
            pmgHub::json::sensorsDataToJson(sendData, valuesToSend);
            ws.sendJson(sendMsg);

        }

    }

}