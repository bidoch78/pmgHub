#include <pmgHubClientSession.hpp>
#include <pmgHubConfigLog.h>
#include <pmgLog.hpp>
#include <pmgHubServices.hpp>
#include <pmgHubJson.hpp>

namespace pmgHub {

    wsClientSession::wsClientSession(webSocket& ws, device& dv): _ws(ws), _device(dv), _isAuth(false) {

        ws.onMessage([this](int socketfd) {

            processReturn err { procError::None };

            if (_ws.rx().getType() == pmg::core::webSocketRx::dType::Json) {

                const JsonDocument& doc = _ws.rx().getJson();

                std::string jsonString; 
                serializeJson(_ws.rx().getJson(), jsonString);
                LOG_NETWORK(pmg::core::Log::WEBSOCKET, "device: %s, received: %s", _device.getUID().c_str(), jsonString.c_str());

                std::string type = doc["type"] | "";

                if (type == "") err = { procError::InvalidData };

                if (err.error == procError::None) {

                    //device Connection
                    if (type == "device.connect") {
                        err = deviceConnect(doc);
                        if (err.error == procError::None) return;
                    }
                    else if (type == "sensors.read") {
                        err = sensorsRead(doc);
                        if (err.error == procError::None) return;
                    }
                    else

                    err = { procError::InvalidCommand };

                }

            }

            // Close websocket
            if (err.error != procError::None) _ws.close(static_cast<uint16_t>(err.error), err.message);
          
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

    //////////////////////////////////////////
    // MESSAGES

    wsClientSession::processReturn wsClientSession::deviceConnect(const JsonDocument& doc) {

        JsonObjectConst data = doc["data"].as<JsonObjectConst>();
        if (data.isNull()) return { procError::InvalidData };

        bool admin = data["admin"] | false;
        token_t ticket = data["ticket"] | "";

        if (_device.isWebAdmin() && admin) {

            LOG_NETWORK(pmg::core::Log::WEBSOCKET, "connect admin with ticket %s", ticket.c_str());

            // Ticket is not defined
            if (ticket == "") return { procError::MissingTicket };

            //Check if the ticket is validated
            if (!_device.getServices()->getSessions().validateWsTicket(ticket)) return { procError::InvalidTicket };

            _isAuth = true; // Flag the session as authenticated

            // Send Json data based on buffersize
            JsonDocument msg;
            msg["type"] = "init.sensorunit";
            JsonObject jData = msg["data"].to<JsonObject>();

            pmgHub::json::chunkedJsonData chunker(msg, [&]() {
                _ws.sendJson(msg);
            }, _ws.tx().getBufferSize() - 100); //add bit of margin

            _device.getServices()->getSensors().forEach([&](sensorId id, const sensor& s) {
                chunker.add(jData, [&](JsonObject obj) {
                    pmgHub::json::sensorToJson(obj, s, true);
                    obj["_t"] = "s";
                });
            });

            const std::map<typeId, std::vector<units::unitData>>& unitByType = _device.getServices()->getSensors().getUnits().getAllUnits();
            for(const auto& [tId, lstUnits]: unitByType) {

                chunker.add(jData, [&](JsonObject obj) {
                    obj["_t"] = "u";
                    obj["type"] = std::to_string(tId);
                    JsonArray uArray = obj["units"].to<JsonArray>();
                    for(const auto& unitD: lstUnits) {
                        pmgHub::json::unitToJson(uArray.add<JsonObject>(), unitD, false);
                    }
                });

            }        

            chunker.finish(jData);

            chunker.reset();
            msg.clear();

            ////////////////////////////////////////
            // Send devices to admins
            pmgHub::json::sendDevicesListToAdmin(*_device.getServices());

            // _device.getServices()->getDevices().forEachRegisteredDevices([&](dUID_t id, const device& d) {
            //     chunker.add(jData, [&](JsonObject obj) {
            //         pmgHub::json::deviceToJson(obj, d);
            //     });
            // });


            // JsonDocument sendMsg;
            // sendMsg["type"] = "initialize";

            // JsonObject sendData = sendMsg["data"].to<JsonObject>();

            // json::sensorsToJson(sendData["sensors"].to<JsonArray>(), _device.getServices()->getSensors());
            // json::allUnitsByTypeToJson(sendData["units"].to<JsonObject>(), _device.getServices()->getSensors());
            // _ws.sendJson(sendMsg);
            
            // sendMsg.clear();
            // sendMsg["type"] = "devices.list";
            // json::deviceRegisteredToJson(sendMsg["data"].to<JsonArray>(), _device.getServices()->getDevices());

            // _device.getServices()->getCSManager().broadcastToWebAdmin(sendMsg);

        //                 //If some pairing device are waiting return them
        //                 if (pairing.pairingDeviceCount()) initData.pairingrequests = pairing.getPairingDevices(true);

            return { procError::None };

        }
        else {


        }

        return { procError::InvalidCommand };

    }

    wsClientSession::processReturn wsClientSession::sensorsRead(const JsonDocument& doc) {

        if (_device.isWebAdmin()) {
            _device.startListenAllSensors();
        }
        else {

        }

        return { procError::None };

    }

}