#include <pmgHubDevices.hpp>
#include <pmgHubDevice.hpp>
#include <pmgUtils.hpp>

#include <pmgLog.hpp>
#include <pmgHubConfigLog.h>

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

}