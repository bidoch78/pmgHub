#include <pmgHubPairing.hpp>
#include <pmgHubServices.hpp>
#include <pmgLog.hpp>
#include <pmgHubConfigLog.h>

namespace pmgHub {

    void pairingDevices::openWindow() {
        LOG_APPLICATION(pmg::core::log::PAIRING, "Pairing Window is opened");
        _pairingWindowStartAtMs = pmg::util::time::millis();
        _pairingWindowRemainingSentMs = 0;
    }
    
    void pairingDevices::closeWindow() {
        LOG_APPLICATION(pmg::core::log::PAIRING, "Pairing Window is closed");
        _pairingWindowStartAtMs = 0;
        _pairingWindowRemainingSentMs = 0;        
    }

    bool pairingDevices::windowIsOpened() {
        if (!_pairingWindowStartAtMs) return false;
        return (pmg::util::time::millis() - _pairingWindowStartAtMs) < _pairingWindowMs;
    }

    int32_t pairingDevices::getNextRemainingTimeMs() {

        if (!this->windowIsOpened()) return -1;

        uint32_t elapsedMs = millis() - _pairingWindowStartAtMs;
        uint32_t remainingTimeMs = (elapsedMs < _pairingWindowMs) ? (_pairingWindowMs - elapsedMs) / 1000: 0;

        if (remainingTimeMs == _pairingWindowRemainingSentMs) return -1;
            
        _pairingWindowRemainingSentMs = remainingTimeMs;

        if (remainingTimeMs == 0) {
            _pairingWindowStartAtMs = 0; 
            _pairingWindowRemainingSentMs = 0;
        }

        return remainingTimeMs * 1000;

    }

    pairingDevices::checkReturnPairingConn pairingDevices::checkDevicePairingConnect(std::string &mac, std::string &pairingcode) {

        if (!this->windowIsOpened()) {
            LOG_APPLICATION(pmg::core::log::PAIRING, "Pairing Window is closed - Reject");
            return pairingDevices::checkReturnPairingConn { false, "PAIRING_WINDOW_CLOSED" };
        }

        if (!device::isValidMAC(mac)) {
            LOG_APPLICATION(pmg::core::log::PAIRING, "Wrong MAC address - Reject");
            return pairingDevices::checkReturnPairingConn { false, "MAC_ERROR" };            
        }

        if (!pairingcode.length()) {
            LOG_APPLICATION(pmg::core::log::PAIRING, "No pairing code - Reject");
            return pairingDevices::checkReturnPairingConn { false, "NO_PAIRING_CODE" };
        }

        return pairingDevices::checkReturnPairingConn { true };

    }

    void pairingDevices::addPairingDevice(device& d, std::string &pairingCode) {
       d.setPairing(true);
       _pairingDevices.emplace(d.getUID(), pairingData{pairingCode, 0});
       LOG_APPLICATION(pmg::core::log::PAIRING, "Pairing add new device %s - count: %d", d.getUID().c_str(), _pairingDevices.size());
    }

    void pairingDevices::removePairindDevice(device& d) {
        d.setPairing(false);
        _pairingDevices.erase(d.getUID());
        LOG_APPLICATION(pmg::core::log::PAIRING, "Pairing remove device %s - count: %d", d.getUID().c_str(), _pairingDevices.size());
    }

    pairingDevices::checkReturnPairingCode pairingDevices::checkPairingCode(dUID_t& uID, std::string& code) {

        auto it = _pairingDevices.find(uID);
        if (it == _pairingDevices.end()) return checkReturnPairingCode { false, 0 };

        pairingData& devData = it->second;

        if (devData.attempts >= pairingDevices::maxAttempts) return checkReturnPairingCode { false, 0 };

        if (code == devData.pairingCode) return checkReturnPairingCode { true, maxAttempts - devData.attempts };
        
        devData.attempts++;

        return checkReturnPairingCode { false, pairingDevices::maxAttempts - devData.attempts };

    }

    std::vector<dUID_t> pairingDevices::cleanPairingDevices() {

        std::vector<dUID_t> deviceDeleted;

        uint32_t now = pmg::util::time::millis();
        if ((now - _pairingCleanLastExecMs) < pairingDevices::execCleanPairingDevices) return deviceDeleted;
        _pairingCleanLastExecMs = now;

        LOG_APPLICATION(pmg::core::log::PAIRING, "Clean pairing devices");

        if (windowIsOpened()) return deviceDeleted;

        for (auto it = _pairingDevices.begin(); it != _pairingDevices.end();) {
            deviceDeleted.push_back(it->first);
            it = _pairingDevices.erase(it);
        }

        return deviceDeleted;

    }

    uint32_t pairingDevices::pairingDeviceCount() { return _pairingDevices.size(); }

    device* pairingDevices::findDevice(const dUID_t& uID) const {
        return _services ? _services->getDevices().get(uID) : nullptr;
    }

}