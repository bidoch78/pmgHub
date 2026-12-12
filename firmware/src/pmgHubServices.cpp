#include <pmgHubServices.hpp>
#include <pmgLog.hpp>

namespace pmgHub {

    void services::deviceCloseConnection(dUID_t uID) {

        LOG_SYSTEM(Log::CONSTRnDESTR, "Clean all dependencies attached to device %s", uID.c_str());



    }

    void services::removeAllPairingDevices() {

        LOG_SYSTEM(Log::CONSTRnDESTR, "Remove all pairing devices");
        

    }

}