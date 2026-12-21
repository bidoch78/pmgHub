#include <pmgHubStorage.hpp>
#include <pmgHubDevices.hpp>
#include <pmgHubDevice.hpp>
#include <pmgUtils.hpp>
#include <pmgHubServices.hpp>
#include <pmgLog.hpp>
#include <pmgHubConfigLog.h>
#include <LittleFS.h>

namespace pmgHub {

    device& devices::registerWebAdmin(const token_t token) { 
        device nDev(token);
        auto [it, inserted] = _devices.emplace(nDev.getUID(), std::move(nDev));
        device& mapDevice = it->second; 
        mapDevice.setServices(*_services);
        mapDevice.setWebAdmin(true);
        mapDevice.setConnected(true);
        LOG_SYSTEM(pmg::core::Log::CONSTRnDESTR, "Registered web admin device %s (created=%d)", mapDevice.getUID().c_str(), inserted);
        return mapDevice;
    }

    device& devices::registerDevice() {
        device nDev;
        auto [it, inserted] = _devices.emplace(nDev.getUID(), std::move(nDev));
        device& mapDevice = it->second; 
        mapDevice.setServices(*_services);
        LOG_SYSTEM(pmg::core::Log::CONSTRnDESTR, "Registered device %s (created=%d)", mapDevice.getUID().c_str(), inserted);
        return mapDevice;
    }

    device* devices::get(const dUID_t& uID) {
        auto it = _devices.find(uID);
        if (it == _devices.end()) return nullptr;
        return &it->second;
    }

    device* devices::getByMAC(const std::string& mac) {

        if (mac.empty()) return nullptr;

        for (auto& [key, current] : _devices) {
            if (current.getMAC() == mac) return &current;
        }

        return nullptr;

    }

    void devices::unregister(device& d) {
        LOG_APPLICATION(pmg::core::Log::STDOUTPUT, "unregister device %s", d.getUID().c_str());
        d.stopListenSensors();
        _devices.erase(d.getUID());
    }

    void devices::unregisterByUID(const dUID_t& uID) {
        device* d = get(uID);
        if (d != nullptr) unregister(*d);
    }

    void devices::disconnectDevice(device& d) {
        d.setConnected(false);
        d.stopListenSensors();
    }

    //Unregistered all devices with the same MAC address
    void devices::cleanMACDevices(const device& d) {

        for (auto it = _devices.begin(); it != _devices.end();) {
            device& current = it->second;
            if (current.getUID() == d.getUID() || current.getMAC() != d.getMAC()) { ++it; continue; }
            ++it;
            unregister(current);
        }

    }

    /** USE WHEN A DEVICE IS CONNECTED
     * server has created a new device and attach the websocket
     * the goal is to transfert the persistant info (like token ..) to this new device
     */
    void devices::swapDevice(device& from, device& to) {

        if (&from == &to) return;

        to._token = from._token;
        to._isWebAdmin = from._isWebAdmin;
        to._connected = from._connected;
        to._pairing = from._pairing;
        to._persistent = from._persistent;
        to._name = from._name;
        to._mac = from._mac;
        to._nonce = from._nonce;
        to._listenSensors = from._listenSensors;
        
        //Create a copy of the map
        to._sensors = from._sensors;

        // device_to.typeUnits = device_from.typeUnits;

        unregister(from);

    }

    void devices::save() {

        JsonDocument doc;
        JsonArray devicesArray = doc.to<JsonArray>();
        size_t countRegDevices = 0;

        for (const auto& [uid, dev] : _devices) {

            if (!dev._persistent || isTokenEmpty(dev._token)) {
                continue;
            }

            JsonObject deviceJson = devicesArray.add<JsonObject>();

            deviceJson["token"] = dev._token;
            deviceJson["mac"] = dev._mac;
            deviceJson["name"] = dev._name;
            countRegDevices++;

        }        

        storageWriteFile cFile = _services->getStorage().getDataFile(devices::filename);

        if (!cFile.open()) {
            LOG_SYSTEM(pmg::core::Log::STORAGE, cFile.getError().c_str());
            return;
        }
        
        size_t expectedSize = measureJson(doc);
        size_t bytesWritten = serializeJson(doc, cFile.get());
        
        if (bytesWritten != expectedSize) {
            LOG_SYSTEM(pmg::core::Log::STORAGE, "Failed to write registered devices.");
            cFile.abort();
            return;
        }

        if (!cFile.close()) {
            LOG_SYSTEM(pmg::core::Log::STORAGE, cFile.getError().c_str());
            return;
        }
        
        LOG_SYSTEM(pmg::core::Log::STORAGE, "Saved %zu registered devices", countRegDevices);

    }

    void devices::load() {

        if (!_services->getStorage().isDataReady()) {
           LOG_SYSTEM(pmg::core::Log::STARTUP, "Impossible to load devices. Storage not ready");
           return;
        }
        
        fs::LittleFSFS& dataFS = _services->getStorage().getDataFS();

        if (!dataFS.exists(devices::filename)) {
            LOG_SYSTEM(pmg::core::Log::STORAGE, "%s file does not exist. No registered devices to load", devices::filename);
            return;
        }

        File file = dataFS.open(devices::filename, "r");

        JsonDocument doc;
        DeserializationError error = deserializeJson(doc, file);
        file.close();

        if (error) {
            LOG_SYSTEM(Log::STARTUP, "%s file is corrupted. Impossible to read JSON", devices::filename);
            return;
        }

        JsonArray devicesArray = doc.as<JsonArray>();
        for (JsonObject deviceOnFile : devicesArray) {

            if (!deviceOnFile["token"].is<const char*>() || !deviceOnFile["mac"].is<const char*>()) continue;
            
            const std::string name = deviceOnFile["name"] | "";
            const std::string mac = deviceOnFile["mac"];
            const std::string token = deviceOnFile["token"];

            device& dev = registerDevice();
            dev.setToken(token);
            dev.setMAC(mac);
            if (!name.empty()) dev.setName(name);
            dev.setPersistent(true);

        }

        LOG_SYSTEM(Log::STARTUP, "Loaded %zu registered devices", _devices.size());

    }

}