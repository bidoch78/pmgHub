#include <pmgHubClientSession.hpp>
#include <pmgHubConfigLog.h>
#include <pmgLog.hpp>

namespace pmgHub {

    wsClientSession::wsClientSession(webSocket& ws, device& dv): _ws(ws), _device(dv), _isAuth(false) {

        ws.onMessage([this](int socketfd) {

            if (_ws.rx().getType() == pmg::core::webSocketRx::dType::Json) {

                std::string jsonString; 
                serializeJson(_ws.rx().getJson(), jsonString);
                LOG_NETWORK(pmg::core::Log::WEBSOCKET, "JSON: %s", jsonString.c_str());

            }
          
        });

        ws.onClose([this](int socketfd, int32_t code, const std::string& message) {

            // cSocketData* socketData = getBySocketFD(socketfd);
            // if (socketData == nullptr) return;

            // String clientUID = socketData->clientSession.getDevice().getUID();

            // Serial.printf("WSS Close (%s)\n", clientUID.c_str());
            // remove(clientUID);

        });        

    }

    wsClientSession::~wsClientSession() {
        LOG_SYSTEM(Log::CONSTRnDESTR, "Destructor(wsClientSession) %s", _device.getUID().c_str());
    }

    device& wsClientSession::getDevice() { return _device; }
    const device& wsClientSession::getDevice() const { return _device; }

    webSocket& wsClientSession::getWebSocket() { return _ws; }
    const webSocket& wsClientSession::getWebSocket() const { return _ws; }

    bool wsClientSession::isConnected() {
        return _device.isConnected() && _ws.getReadyState() == webSocketState::OPEN;
    }

    bool wsClientSession::isAuthenticated() { return _isAuth; }

}