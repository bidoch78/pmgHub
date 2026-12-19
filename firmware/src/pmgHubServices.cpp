#include <pmgHubServices.hpp>
#include <pmgHubConfigLog.h>
#include <pmgLog.hpp>
#include <pmgHubJson.hpp>

namespace pmgHub {

    void services::removeAllPairingDevices() {

        LOG_APPLICATION(pmg::core::log::PAIRING, "Remove all pairing devices");
        
        uint32_t countRemoved = 0;

        _pairing.forEach([&](const dUID_t uID) {
            if (_csManager.remove(uID)) { 
                countRemoved++; 
                deviceCloseConnection(uID, false); 
            }
        });

        if (countRemoved) pmgHub::json::sendRegisteredAndPairingReqDevicesToAdmin(*this);

    }

    void services::deviceCloseConnection(dUID_t uID, bool send) {

        //Remove all dependencies of this device
        //And device itself if not a persistent device        
        LOG_SYSTEM(Log::CONSTRnDESTR, "Clean all dependencies attached to device %s", uID.c_str());

        device* currDevice = _devices.get(uID);
        if (currDevice == nullptr) return;

        _devices.disconnectDevice(*currDevice);

        _pairing.removePairindDevice(*currDevice);

        if (!currDevice->isPersistent()) _devices.unregister(*currDevice);

        if (send) {
            pmgHub::json::sendRegisteredAndPairingReqDevicesToAdmin(*this);
        }

    }

    void services::process() {
        
        static bool pairingOpen = false;

        const uint32_t now = pmg::util::time::millis();

        if ((now - _lastProcessExecMs) < services::execProcessEveryMs) return;
        _lastProcessExecMs = now;

        if (_pairing.windowIsOpened()) {

            pairingOpen = true;
            const int32_t remainingTimeMs = _pairing.getNextRemainingTimeMs();
            if (remainingTimeMs >= 0) {
                pmgHub::json::sendPairingRemainingTimeToAdmin(*this, remainingTimeMs);
            }

        }
        else {

            if (pairingOpen) {
                pairingOpen = false;
                //remove all pairing devices
                removeAllPairingDevices();
                pmgHub::json::sendPairingRemainingTimeToAdmin(*this, 0);
            }

            //Remove zombies
            const std::vector<dUID_t> devicesDeleted = _pairing.cleanPairingDevices();
            if (devicesDeleted.size()) {
                for(auto& id: devicesDeleted) {
                    _devices.unregisterByUID(id);
                    _csManager.close(id);
                }
            }

        }

    }

}