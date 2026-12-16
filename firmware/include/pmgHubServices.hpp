#pragma once

#include <pmgHubClientSessionManager.hpp>
#include <pmgHubSessionManager.hpp>
#include <pmgHubStorage.hpp>
#include <pmgHubSensors.hpp>
#include <pmgHubDevices.hpp>
#include <pmgHubPairing.hpp>

namespace pmgHub {

    class services {

        private:

            sessionManager& _sessions;
            storage& _storage;
            sensors& _sensors;
            wsClientSessionManager& _csManager;
            devices& _devices;
            pairingDevices& _pairing;

            uint32_t _lastProcessExecMs;

        public:

            inline static uint32_t execProcessEveryMs = 250;

            services(sessionManager& ssessions, storage& sstorage, sensors& ssensors, wsClientSessionManager& wsclientsm, devices& sdevices, pairingDevices& spairing)
                : _sessions(ssessions), _storage(sstorage), _sensors(ssensors), _csManager(wsclientsm), _devices(sdevices), _pairing(spairing) {
                ssessions.setServices(*this);
                wsclientsm.setServices(*this);
                sdevices.setServices(*this);
                spairing.setServices(*this);
            }
            ~services() = default;

            sessionManager& getSessions() { return _sessions; }
            storage& getStorage() { return _storage; }
            sensors& getSensors() { return _sensors; }
            wsClientSessionManager& getCSManager() { return _csManager; }
            devices& getDevices() { return _devices; }
            pairingDevices& getPairing() { return _pairing; }

            void deviceCloseConnection(dUID_t uID, bool send = true);
            void removeAllPairingDevices();
            void process();

    };

}