#include <pmgHubDevice.hpp>
#include <pmgUtils.hpp>
#include <pmgHubServices.hpp>
#include <pmgUnits.hpp>

namespace pmgHub {

    device::device() {
        _uid = CryptoManager::generateUID();
        LOG_SYSTEM(Log::CONSTRnDESTR, "Constructor(device default) %s", _uid.c_str());
    }

    device::device(token_t token) {
        _token = token;
        _uid = CryptoManager::generateUID();
        LOG_SYSTEM(Log::CONSTRnDESTR, "Constructor(device token) %s", _uid.c_str());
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

    bool device::isPairing() const  { return _pairing; }
    void device::setPairing(bool p) { _pairing = p; }
    
    const token_t& device::getToken() const { return _token; }
    void device::setToken(const token_t token) { _token = token; }

    const std::string& device::getNonce() const { return _nonce; }
    void device::setNounce(const std::string nonce) { _nonce = nonce; }

    const std::string& device::getName() const { return _name; }
    void device::setName(const std::string name) { _name = name; }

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

    bool device::isValidMAC(std::string &mac) {

        if (mac.length() != 17) return false;

        for (size_t i = 0; i < 17; ++i) {

            if (i % 3 == 2) {
                if (mac[i] != ':') return false;
            }
            else {
                char c = mac[i];

                if (!((c >= '0' && c <= '9') ||
                    (c >= 'a' && c <= 'f') ||
                    (c >= 'A' && c <= 'F'))) {
                    return false;
                }
            }
            
        }

        return true;        

    }

    std::string device::generateVirtualMac() {

        uint8_t mac[6];

        esp_fill_random(mac, sizeof(mac));

        // Locally administered + unicast
        mac[0] = (mac[0] & 0xFC) | 0x02;

        char buffer[18];

        snprintf(buffer, sizeof(buffer), "%02x:%02x:%02x:%02x:%02x:%02x",
            mac[0], mac[1], mac[2],
            mac[3], mac[4], mac[5]
        );

        return std::string(buffer);

    }

}