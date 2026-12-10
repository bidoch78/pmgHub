#include <pmgHubDevice.hpp>
#include <pmgUtils.hpp>
#include <pmgHubServices.hpp>

namespace pmgHub {

    device::device() {
        _uid = CryptoManager::generateUID();
    }

    device::device(token_t token) {
        _token = token;
        _uid = CryptoManager::generateUID();
    }

    const dUID_t& device::getUID() const { return _uid; };

    void device::setMAC(const std::string mac) { 
        _mac = mac;
        _mac = pmg::util::string::toLower(_mac);
    }

    const std::string& device::getMAC() const { return _mac; }

    bool device::isWebAdmin() { return _isWebAdmin; }
    void device::setWebAdmin(bool admin) { _isWebAdmin = admin; }

    bool device::isConnected() { return _connected; };
    void device::setConnected(bool conn) { _connected = conn; }

    /////////////////////
    /////////////////////

    void device::sensorsToJson(JsonArray& sensorArray, const std::vector<uint32_t>& sensorIds, bool withAllUnits = false) {

        _services->getSensors().forEach([&](sensorId id, const sensor& s) {
            
            JsonObject JSensorData = sensorArray.add<JsonObject>();
            JsonObject JSensor;
            JSensorData["sensor"] = JSensor;
            
            const units::unitData sensorUnit = s.getUnit();

            JSensor["id"] = s.getId();
            JSensor["category"] = s.getCategory();
            JSensor["name"] = s.getName();
            JSensor["type"] = sensorUnit.type;
            JSensor["rate"] = s.getSampleRate();
        
            if (!withAllUnits) {

                JsonObject JUnit;
                JSensorData["unit"] = JUnit;
        
                JUnit["type"] = sensorUnit.type;
                JUnit["id"] = sensorUnit.id;
                JUnit["name"] = sensorUnit.unitName;
                JUnit["decimal"] = sensorUnit.decimals;
                JUnit["default"] = true; // the unit assigned to sensor is default one

            }

        });

    }

}