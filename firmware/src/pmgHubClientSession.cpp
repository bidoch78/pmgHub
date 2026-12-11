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
                LOG_NETWORK(pmg::core::Log::WEBSOCKET, "JSON: %s", jsonString.c_str());

                std::string type = doc["type"] | "";

                if (type == "") err = { procError::InvalidData };

                if (err.error == procError::None) {

                    //device Connection
                    if (type == "device.connect") {
                        err = deviceConnect(doc);
                        if (err.error == procError::None) return;
                    }
                    else if (type == "sensors.read") {
                        err = sensorsRead();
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

            JsonDocument sendMsg;
            sendMsg["type"] = "initialize";

            JsonObject sendData = sendMsg["data"].to<JsonObject>();

            json::sensorsToJson(sendData["sensors"].to<JsonArray>(), _device.getServices()->getSensors());
            json::allUnitsByTypeToJson(sendData["units"].to<JsonObject>(), _device.getServices()->getSensors());

        //    const initData = { 'init': true, 'sensors': this._device.services.getSensors().get(), 'devices': devices.getDevices(true), 'units': this._device.services.getSensors().getAllUnits() };

        //                 //If some pairing device are waiting return them
        //                 if (pairing.pairingDeviceCount()) initData.pairingrequests = pairing.getPairingDevices(true);
                        
        //                 this._rxtx.sendJson(this._ws, { type: "initialize", data: initData });
        //                 csManager.broadcastToWebAdmin(WSRxTx.dType.Json, { type: "devices.list", "data": devices.getDevices(true) });

            _ws.sendJson(sendMsg);

            return { procError::None };

        }
        else {


        }

        return { procError::InvalidCommand };

    }

    wsClientSession::processReturn wsClientSession::sensorsRead() {


        return { procError::None };

    }

}