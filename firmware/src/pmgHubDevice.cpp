#include <pmgHubDevice.hpp>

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
        std::transform(_mac.begin(), _mac.end(), _mac.begin(), [](unsigned char c) { return std::tolower(c); });
    }

    const std::string& device::getMAC() const { return _mac; }

    bool device::isWebAdmin() { return _isWebAdmin; }
    void device::setWebAdmin(bool admin) { _isWebAdmin = admin; }

    bool device::isConnected() { return _connected; };
    void device::setConnected(bool conn) { _connected = conn; }

}