#include <pmgHubServices.hpp>
#include <pmgHubConfigLog.h>
#include <pmgLog.hpp>
#include <pmgHubJson.hpp>

namespace pmgHub {

    void services::removeAllPairingDevices() {

        LOG_APPLICATION(pmg::core::log::PAIRING, "Remove all pairing devices");
        
        _pairing.forEach([&](const dUID_t uID) {
            if (!_csManager.remove(uID)) deviceCloseConnection(uID);
        });

    }

    void services::deviceCloseConnection(dUID_t uID) {

        //Remove all dependencies of this device
        //And device itself if not a persistent device        
        LOG_SYSTEM(Log::CONSTRnDESTR, "Clean all dependencies attached to device %s", uID.c_str());

        device* currDevice = _devices.get(uID);
        if (currDevice != nullptr) return;

        _devices.disconnectDevice(*currDevice);

        _pairing.removePairindDevice(*currDevice);

        if (!currDevice->isPersistent()) _devices.unregister(*currDevice);

        pmgHub::json::sendPairingListToAdmin(*this);
        pmgHub::json::sendDevicesListToAdmin(*this);

    }

}