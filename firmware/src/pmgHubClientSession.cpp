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

                if (type.empty()) err = { procError::InvalidData };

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
                    else if (type == "device.setname") {
                        err = deviceSetName(doc);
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
            if (ticket.empty()) return { procError::MissingTicket };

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
            ////////////
            ////////////

            std::string mac = data["mac"] | "";
            std::string nonce = data["nonce"] | "";
            std::string signature = data["signature"] | "";

            devices& refToDevices = _device.getServices()->getDevices();

            if (!mac.empty() && !nonce.empty() && !signature.empty()) {

                mac = pmg::util::string::toLower(mac);

                // Try to connect
                LOG_APPLICATION(pmg::core::log::PAIRING, "Device connection - Init");

                device* dev = refToDevices.getByMAC(mac);

                if (dev != nullptr) {

                    LOG_APPLICATION(pmg::core::log::PAIRING, "Device %s (uID: %s) found", mac.c_str(), dev->getUID().c_str());

                    //Calculate Signature 
                    std::string calculateSignature;
                    bool cpHMAC = CryptoManager::computeHMAC(dev->getToken(), nonce, calculateSignature);
                    if (!cpHMAC) return { procError::InternalError };

                    if (calculateSignature == signature) {

                        LOG_APPLICATION(pmg::core::log::PAIRING, "Device %s (uID: %s) accepted", mac.c_str(), dev->getUID().c_str());

                        _authHasBeenRequested = true; // Flag the session as authenticated
                    
                        //Update the connection device with dev
                        refToDevices.swapDevice(*dev, _device);
                        _device.setNounce(nonce); //keep the new nonce
                        _device.setConnected(true);
                        
                        json::sendAuthentificationData(_ws, emptyToken(), nonce, signature);

                        //Send auth
                        json::sendRegisteredAndPairingReqDevicesToAdmin(*_device.getServices());

                         return { procError::None };

                    }
                    else {
                        LOG_APPLICATION(pmg::core::log::PAIRING, "Device %s (uID: %s) - Signature error", mac.c_str(), dev->getUID().c_str());
                        LOG_APPLICATION(pmg::core::log::PAIRING, "Device %s (uID: %s) - RCV: %s", mac.c_str(), dev->getUID().c_str(), signature.c_str());
                        LOG_APPLICATION(pmg::core::log::PAIRING, "Device %s (uID: %s) - CAL: %s", mac.c_str(), dev->getUID().c_str(), calculateSignature.c_str());
                    }

                }
                else {
                    LOG_APPLICATION(pmg::core::log::PAIRING, "Device %s not found", mac.c_str());
                }

            }

            ////////////
            ////////////
            // PAIRING

            pairingDevices& pairing = _device.getServices()->getPairing();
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
            json::sendPairingPending(_ws);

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
            json::sendIdentify(cliSession->getWebSocket());
        }

        return { procError::None };

    }

    wsClientSession::processReturn wsClientSession::pairingCode(const JsonDocument& doc) {

        if (!_device.isWebAdmin()) return { procError::InvalidCommand };

        JsonObjectConst data = doc["data"].as<JsonObjectConst>();
        if (data.isNull()) return { procError::InvalidData };

        dUID_t dUID = data["uID"] | "";
        std::string code = data["code"] | "";

        if (dUID.empty() || code.empty()) return { procError::InvalidData };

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
            devicePaired->setConnected(true);

            //Remove all previous MAC 
            ds.cleanMACDevices(*devicePaired);

            //Send authentification data
            std::string signature;
            bool cpHMAC = CryptoManager::computeHMAC(devicePaired->getToken(), devicePaired->getNonce(), signature);
            if (!cpHMAC) return { procError::InternalError };

            json::sendAuthentificationData(wsDevicePaired->getWebSocket(), devicePaired->getToken(), devicePaired->getNonce(), signature);
            
            json::sendRegisteredAndPairingReqDevicesToAdmin(*_device.getServices());

            //Save registered devices
            ds.save();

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
        if (dUID.empty()) return { procError::InvalidData };

        devices& ds = _device.getServices()->getDevices();
        wsClientSessionManager& csManager = _device.getServices()->getCSManager();

        LOG_APPLICATION(pmg::core::log::PAIRING, "Reject device %s", dUID.c_str());

        device* deviceRejected = ds.get(dUID);
        if (deviceRejected != nullptr) {

            bool isPeristent = deviceRejected->isPersistent();
            deviceRejected->setPersistent(false);

            // if closing return true so it means websocket is connected so no need to send the list (it will be done automatically)
            if (!csManager.close(dUID, static_cast<uint32_t>(procError::PairingReject), getErrorMessage(procError::PairingReject))) {
                json::sendRegisteredAndPairingReqDevicesToAdmin(*_device.getServices());
            }

            //Save the registered devices
            if (isPeristent) ds.save();

        }

        return { procError::None };

    }

wsClientSession::processReturn wsClientSession::deviceSetName(const JsonDocument& doc) {

        if (!_device.isWebAdmin()) return { procError::InvalidCommand };

        JsonObjectConst data = doc["data"].as<JsonObjectConst>();
        if (data.isNull()) return { procError::InvalidData };

        dUID_t dUID = data["uID"] | "";
        if (dUID.empty()) return { procError::InvalidData };

        devices& ds = _device.getServices()->getDevices();
        device* d = ds.get(dUID);

        if (d != nullptr) {

            bool isPeristent = d->isPersistent();
            if (isPeristent) {
                std::string name = data["name"] | "";
                d->setName(name);
                ds.save();
                json::sendRegisteredAndPairingReqDevicesToAdmin(*_device.getServices());
            }

        }

        return { procError::None };

    }

}