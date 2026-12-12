#include <pmgHubDevice.hpp>
#include <pmgUtils.hpp>
#include <pmgHubServices.hpp>
#include <pmgUnits.hpp>

namespace pmgHub {

    device::device() {
        _uid = CryptoManager::generateUID();
    }

    device::device(token_t token) {
        _token = token;
        _uid = CryptoManager::generateUID();
    }

    device::~device() {
        LOG_SYSTEM(Log::CONSTRnDESTR, "Destructor(device) %s", _uid.c_str());        
    }

    const dUID_t& device::getUID() const { return _uid; }

    void device::setMAC(const std::string mac) { 
        _mac = mac;
        _mac = pmg::util::string::toLower(_mac);
    }

    const std::string& device::getMAC() const { return _mac; }

    bool device::isWebAdmin() const  { return _isWebAdmin; }
    void device::setWebAdmin(bool admin) { _isWebAdmin = admin; }

    bool device::isConnected() const  { return _connected; }
    void device::setConnected(bool conn) { _connected = conn; }

    bool device::isPersistent() const  { return _persistent; }
    void device::setPersistent(bool p) { _persistent = p; }

    void device::startListenAllSensors() {

        _sensors.clear();

        _services->getSensors().forEach([&](sensorId id, const sensor s) {
            _sensors.try_emplace(id, std::monostate{}, s.getUnit().id);
        });

        _listenSensors = true;

    }

    // void device::startListenSensors(const std::vector<sensorId>& sensors) {



    // }

    void device::stopListenSensors() {
        _listenSensors = false;
        _sensors.clear();
    }

    std::vector<pmg::core::sensor::sensorData> device::sensorsValueToSend() {

        std::vector<pmg::core::sensor::sensorData> toSend;

        const sensors& Sensors = _services->getSensors();
        const units& Units = _services->getSensors().getUnits();

        for(auto& [sId, dSensor] : _sensors ) {

            const sensor* Sensor = Sensors.find(sId);
            if (Sensor == nullptr) continue;

            const unitValue& value = Sensor->getValue();
            if (units::hasValue(dSensor.lastValue) && (dSensor.lastValue == value)) continue;
            
            dSensor.lastValue = value;

            toSend.emplace_back(Sensor->getSensorData(Units, dSensor.unitToSent));

        }

        return toSend;

    }

}