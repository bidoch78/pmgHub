#include <pmgHubClientSession.hpp>
#include <pmgHubConfigLog.h>
#include <pmgLog.hpp>
#include <pmgHubServices.hpp>
#include <pmgHubJson.hpp>

namespace pmgHub {

    wsClientSession::wsClientSession(webSocket& ws, device& dv): _ws(ws), _device(dv), _authHasBeenRequested(false) {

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
                    else if (type == "pairing.window") {
                        err = pairingWindow(doc);
                        if (err.error == procError::None) return;
                    }
                    else if (type == "device.identify") {
                        err = deviceIdentify(doc);
                        if (err.error == procError::None) return;
                    }
                    else if (type == "pairing.code") {
                        err = pairingCode(doc);
                        if (err.error == procError::None) return;
                    }
                    else if (type == "pairing.reject" || type == "device.reject") {
                        err = deviceReject(doc);
                        if (err.error == procError::None) return;
                    }
             
                    if (err.error == procError::None) err = { procError::InvalidCommand };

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

    bool wsClientSession::authHasBeenRequested() { return _authHasBeenRequested; }

    //////////////////////////////////////////
    // MESSAGES

    wsClientSession::processReturn wsClientSession::deviceConnect(const JsonDocument& doc) {

        JsonObjectConst data = doc["data"].as<JsonObjectConst>();
        if (data.isNull()) return { procError::InvalidData };

        bool admin = data["admin"] | false;

        if (_device.isWebAdmin() && admin) {

            token_t ticket = data["ticket"] | "";

            LOG_NETWORK(pmg::core::Log::WEBSOCKET, "connect admin with ticket %s", ticket.c_str());

            // Ticket is not defined
            if (ticket == "") return { procError::MissingTicket };

            //Check if the ticket is validated
            if (!_device.getServices()->getSessions().validateWsTicket(ticket)) return { procError::InvalidTicket };

            _authHasBeenRequested = true; // Flag the session as authenticated

            // Send Json data based on buffersize
            JsonDocument msg;
            msg["type"] = "init.sensorunit";
            JsonObject jData = msg["data"].to<JsonObject>();

            json::chunkedJsonData chunker(msg, [&]() {
                _ws.sendJson(msg);
            }, _ws.tx().getBufferSize() - 100); //add bit of margin

            _device.getServices()->getSensors().forEach([&](sensorId id, const sensor& s) {
                chunker.add(jData, [&](JsonObject obj) {
                    json::sensorToJson(obj, s, true);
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
                        json::unitToJson(uArray.add<JsonObject>(), unitD, false);
                    }
                });

            }

            chunker.finish(jData);

            chunker.reset();
            msg.clear();

            ////////////////////////////////////////
            // Send devices & pairing requests to admins
            json::sendRegisteredAndPairingReqDevicesToAdmin(*_device.getServices());

            return { procError::None };

        }
        else {

            pairingDevices& pairing = _device.getServices()->getPairing();
            std::string mac = data["mac"] | "";
            std::string pairingCode = data["pairingCode"] | "";

            pairingDevices::checkReturnPairingConn checkPairing = pairing.checkDevicePairingConnect(mac, pairingCode);
            if (!checkPairing.validate) {
                LOG_APPLICATION(pmg::core::log::PAIRING, "Pairing - Request rejected (%s) - Device: %s - Reason: %s", mac.c_str(), _device.getUID().c_str(), checkPairing.msg.c_str());
                return { procError::PairingNotAvailaible, checkPairing.msg.c_str() };
            }

            LOG_APPLICATION(pmg::core::log::PAIRING, "Pairing - Request accepted (%s) - Device: %s", mac.c_str(), _device.getUID().c_str());

            _authHasBeenRequested = true; // Flag the session as authenticated for the internal mechanism - so heartbeat will not close the connection
            _device.setMAC(mac);
            pairing.addPairingDevice(_device, pairingCode);
        
            //Send pairing requests to admins
            JsonDocument msg;
            msg["type"] = "pairing.pending";
            _ws.sendJson(msg);

            json::sendRegisteredAndPairingReqDevicesToAdmin(*_device.getServices());

            return { procError::None };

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

    wsClientSession::processReturn wsClientSession::pairingWindow(const JsonDocument& doc) {

        const std::string action = doc["data"].is<const char*>() ? doc["data"].as<const char*>() : "";

        if (!_device.isWebAdmin()) return { procError::InvalidCommand };

        pairingDevices& pairing = _device.getServices()->getPairing();

        if (!pairing.windowIsOpened() && action == "start") {
            pairing.openWindow();
        }
        else if (pairing.windowIsOpened() && action == "stop") {
            pairing.closeWindow();
            _device.getServices()->removeAllPairingDevices();
        }

        return { procError::None };

    }

    wsClientSession::processReturn wsClientSession::deviceIdentify(const JsonDocument& doc) {
        
        if (!_device.isWebAdmin()) return { procError::InvalidCommand };

        JsonObjectConst data = doc["data"].as<JsonObjectConst>();
        if (data.isNull()) return { procError::InvalidData };

        dUID_t dUID = data["uID"] | "";

        wsClientSession* cliSession = _device.getServices()->getCSManager().find(dUID);
        if (cliSession != nullptr) {
            JsonDocument msg;
            msg["type"] = "device.identify";
            cliSession->getWebSocket().sendJson(msg);
        }

        return { procError::None };

    }


    wsClientSession::processReturn wsClientSession::pairingCode(const JsonDocument& doc) {

        if (!_device.isWebAdmin()) return { procError::InvalidCommand };

        JsonObjectConst data = doc["data"].as<JsonObjectConst>();
        if (data.isNull()) return { procError::InvalidData };

        dUID_t dUID = data["uID"] | "";
        std::string code = data["code"] | "";

        if (dUID == "" || code == "") return { procError::InvalidData };

        pairingDevices& pairing = _device.getServices()->getPairing();
        pairingDevices::checkReturnPairingCode check = pairing.checkPairingCode(dUID, code);

        if (check.validate) {

            devices& ds = _device.getServices()->getDevices();
            device* devicePaired = ds.get(dUID);
            wsClientSession* wsDevicePaired = _device.getServices()->getCSManager().find(dUID);

            if (wsDevicePaired == nullptr) return { procError::InternalError };

            pairing.removePairindDevice(*devicePaired);
            devicePaired->setToken(CryptoManager::generateToken());
            devicePaired->setNounce(CryptoManager::generateNonce());
            devicePaired->setPersistent(true);

            //Remove all previous MAC 
            ds.cleanMACDevices(*devicePaired);

            //Send authentification data
            std::string signature;
            bool cpHMAC = CryptoManager::computeHMAC(devicePaired->getToken(), devicePaired->getNonce(), signature);
            if (!cpHMAC) return { procError::InternalError };

            json::sendAuthentificationData(wsDevicePaired->getWebSocket(), devicePaired->getToken(), devicePaired->getNonce(), signature);
            
            json::sendRegisteredAndPairingReqDevicesToAdmin(*_device.getServices());

        }

        if (check.remainingAttempts) {
            json::sendPairingWrongCode(_ws, dUID, check.remainingAttempts);
            return { procError::None };
        }

        return { procError::PairingReject };

    }

    wsClientSession::processReturn wsClientSession::deviceReject(const JsonDocument& doc) {

        if (!_device.isWebAdmin()) return { procError::InvalidCommand };

        JsonObjectConst data = doc["data"].as<JsonObjectConst>();
        if (data.isNull()) return { procError::InvalidData };

        dUID_t dUID = data["uID"] | "";
        if (dUID == "") return { procError::InvalidData };

        devices& ds = _device.getServices()->getDevices();
        wsClientSessionManager& csManager = _device.getServices()->getCSManager();
            
        LOG_APPLICATION(pmg::core::log::PAIRING, "Reject device %s", dUID.c_str());

        device* deviceRejected = ds.get(dUID);
        if (deviceRejected != nullptr) {
            deviceRejected->setPersistent(false);
            // if closing return true so it means websocket is connected so no need to send the list (it will be done automatically)
            if (csManager.close(dUID, static_cast<uint32_t>(procError::PairingReject), getErrorMessage(procError::PairingReject))) {
                json::sendRegisteredAndPairingReqDevicesToAdmin(*_device.getServices());
            }
        }

        return { procError::None };

    }

}