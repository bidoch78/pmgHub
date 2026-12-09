#include <pmgHubClientSessionManager.hpp>
#include <pmgLog.hpp>
#include <pmgHubServices.hpp>

namespace pmgHub {

    wsClientSession& wsClientSessionManager::add(webSocket& ws, device& dv) {

        auto [it, inserted] = _cSockets.try_emplace(dv.getUID(), ws, dv, _pingInterval);

        LOG_NETWORK(pmg::core::Log::WEBSOCKET, "wsClientSessionManager - add socket: fd=%d device:%s", ws.getSocketFd(), dv.getUID().c_str());
        LOG_NETWORK(pmg::core::Log::WEBSOCKET, "wsClientSessionManager - NB SESSIONS: %zu", _cSockets.size());

        ws.onMessage([this](int socketfd) {
            
            cSocketData* socketData = getBySocketFD(socketfd);
            if (socketData == nullptr) return;

            // socketData->createdAt = 0;
            
            // // Here we update also the pong
            // // Just to avoid to send a ping
            // socketData->lastPing = pmg::util::time::millis();
            // socketData->lastPong = pmg::util::time::millis();
            // socketData->awaitingPong = false;
            // socketData->pongDeadline = 0;
            // socketData->nextPing = socketData->lastPong + _pingInterval;

        });

        ws.onClose([this](int socketfd, int32_t code, const std::string& message) {

            cSocketData* socketData = getBySocketFD(socketfd);
            if (socketData == nullptr) return;

            dUID_t clientUID = socketData->clientSession.getDevice().getUID();
            LOG_NETWORK(pmg::core::Log::WEBSOCKET, "wsClientSessionManager onClose (%s) - WebSocket %d", clientUID.c_str(), socketfd);

            _services->deviceCloseConnection(clientUID);
            remove(clientUID);

        });

        ws.onPong([this](int socketfd) {

            cSocketData* socketData = getBySocketFD(socketfd);
            if (socketData == nullptr) return;
            
            //If no ping has been sent
            if (socketData->awaitingPong) return;

            //Refresh data
            socketData->lastPong = pmg::util::time::millis();
            socketData->awaitingPong = false;
            socketData->pongDeadline = 0;
            socketData->nextPing = socketData->lastPong + _pingInterval;


        });

        return it->second.clientSession;

    }

    bool wsClientSessionManager::close(const dUID_t& clientUID, uint32_t error, const std::string& message) {

        wsClientSession* client = getById(clientUID);
        if (client == nullptr) return false;

        LOG_NETWORK(pmg::core::Log::WEBSOCKET, "wsClientSessionManager close (%s) - WebSocket %d", clientUID.c_str(), client->getWebSocket().getSocketFd());

        if (client->isConnected()) client->getWebSocket().close(error, message);

        return true;
        
    }

    bool wsClientSessionManager::remove(const dUID_t& clientUID) {

        wsClientSession* client = getById(clientUID);
        if (client == nullptr) return false;

        client->getDevice().setConnected(false);

        _cSockets.erase(clientUID);
        
        LOG_NETWORK(pmg::core::Log::WEBSOCKET, "wsClientSessionManager removed: %s", clientUID.c_str());
        LOG_NETWORK(pmg::core::Log::WEBSOCKET, "wsClientSessionManager - NB SESSIONS: %zu", _cSockets.size());

        return true;
        
    }

    void wsClientSessionManager::checkHeartbeat() {

        const uint32_t now = pmg::util::time::millis();

        if (_lastHeartBeatCall && (_lastHeartBeatCall - now) < _checkInterval) return;

        std::vector<dUID_t> toRemove;

        for (auto& [uid, socket] : _cSockets) {
            
            webSocket& ws = socket.clientSession.getWebSocket();
            
            if (ws.getReadyState() == webSocketState::CLOSED) {
                _services->deviceCloseConnection(uid);
                toRemove.push_back(uid);
                continue;
            }

            if (ws.getReadyState() != webSocketState::OPEN) continue;

            // Check if client is authenticated
            if (!socket.clientSession.isAuthenticated() && socket.createdAt && (now - socket.createdAt) > _authenticationTimeout) {
                LOG_NETWORK(pmg::core::Log::WEBSOCKET, "wsClientSessionManager - Authentication timeout %s", uid.c_str());
                _services->deviceCloseConnection(uid);
                toRemove.push_back(uid);
                continue;                
            }

            // Waiting a Pong
            if (socket.awaitingPong) {

                if (now >= socket.pongDeadline) {
                    LOG_NETWORK(pmg::core::Log::WEBSOCKET, "wsClientSessionManager - Heartbeat timeout %s", uid.c_str());
                    toRemove.push_back(uid);
                    continue;
                }

            }

            // wait
            if (now < socket.nextPing) continue;

            socket.awaitingPong = true;
            socket.lastPing = now;
            socket.pongDeadline = now + _pongTimeout;

            // send ping
            ws.ping();

        }        
        
        for (const auto& uid : toRemove) remove(uid);

    }

    wsClientSession* wsClientSessionManager::getById(const dUID_t& clientUID) {

        auto it = _cSockets.find(clientUID);
        if (it == _cSockets.end()) return nullptr;
        return &it->second.clientSession;  

    }

    wsClientSessionManager::cSocketData* wsClientSessionManager::getBySocketFD(int socketfd) {

        for (auto& [uid, data] : _cSockets) {
            if (data.clientSession.getWebSocket().getSocketFd() == socketfd) return &data;
        }

        return nullptr;    

    }

    // void wsClientSessionManager::broadcastToWebAdmin(const String& message) {

    //     for (auto& [uid, data] : _cSockets) {
    //         device& dv = data.clientSession.getDevice();
    //         if (dv.isWebAdmin() && dv.isConnected()) {
    //             data.clientSession.getWebSocket().send(message);
    //         }
    //     }

    // }

    // void wsClientSessionManager::sendToDevice(const String& clientUID, const String& message) {

    //     for (auto& [uid, data] : _cSockets) {
    //         device& dv = data.clientSession.getDevice();
    //         if (dv.getUID() == clientUID && dv.isConnected()) {
    //             data.clientSession.getWebSocket().send(message);
    //         }
    //     }    

    // }

    uint32_t wsClientSessionManager::countSessions() { return _cSockets.size(); }

}