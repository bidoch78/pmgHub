#include <pmgHubClientSession.hpp>
#include <pmgHubConfigLog.h>
#include <pmgLog.hpp>

namespace pmgHub {

    wsClientSession::~wsClientSession() {
        LOG_SYSTEM(Log::CONSTRnDESTR, "Destructor(wsClientSession) %s", _device.getUID().c_str());
    }

    wsClientSession::wsClientSession(webSocket& ws, device& dv): _ws(ws), _device(dv) {

        ws.onMessage([this](int socketfd) {

            if (_ws.rx().getType() == pmg::core::webSocketRx::dType::Json) {

                std::string jsonString; 
                serializeJson(_ws.rx().getJson(), jsonString);
                LOG_NETWORK(pmg::core::Log::WEBSOCKET, "JSON: %s", jsonString.c_str());

            }

            JsonDocument doc;
            doc["type"] = "device.test";

            JsonArray data = doc["data"].to<JsonArray>();
            doc["data"] = data;

            data.add("Test");
            data.add("Et");
            data.add("Oui.....");

            _ws.tx().sendJson(socketfd, doc, "J:");

            // cSocketData* socketData = getBySocketFD(socketfd);
            // if (socketData == nullptr) return;
            
            // String clientUID = socketData->clientSession.getDevice().getUID();

            // JsonDocument doc;
            // DeserializationError error = deserializeJson(doc, message.c_str(), message.length());
            
            // if (error || !doc.is<JsonObject>() || !doc["type"].is<const char*>()) return;

            // const char* type = doc["type"].as<const char*>();
            // if (doc["type"] == "pong" && socketData->awaitingPong) {

            //     Serial.printf("Heartbeat receive pong from (%s)\n", clientUID.c_str());

            //     socketData->lastPong = millis();
            //     socketData->awaitingPong = false;
            //     socketData->pongDeadline = 0;
            //     socketData->nextPing = socketData->lastPong + _pingInterval;

            // }
            
            // socketData->createdAt = 0;

        });

        ws.onClose([this](int socketfd, int32_t code, const std::string& message) {

            // cSocketData* socketData = getBySocketFD(socketfd);
            // if (socketData == nullptr) return;

            // String clientUID = socketData->clientSession.getDevice().getUID();

            // Serial.printf("WSS Close (%s)\n", clientUID.c_str());
            // remove(clientUID);

        });        

    }

    device& wsClientSession::getDevice() { return _device; }
    const device& wsClientSession::getDevice() const { return _device; }

    webSocket& wsClientSession::getWebSocket() { return _ws; }
    const webSocket& wsClientSession::getWebSocket() const { return _ws; }

    bool wsClientSession::isConnected() {
        return _device.isConnected() && _ws.getReadyState() == webSocketState::OPEN;
    }

}