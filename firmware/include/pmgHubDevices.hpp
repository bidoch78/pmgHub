#pragma once

#include <pmgHubServicesBase.hpp>
#include <pmgHubDevice.hpp>
#include <map>

namespace pmgHub {

    class devices : public servicesBase {

        private:

            inline static char* filename = "/paired-devices.json";

            std::map<dUID_t, device> _devices;
            
        public:

            devices() = default;
            ~devices() = default;

            device& registerWebAdmin(const token_t token);
            device& registerDevice();

            void unregister(device& d);
            void unregisterByUID(const dUID_t& uID);
            void disconnectDevice(device& d);
            void cleanMACDevices(const device& d);

            void swapDevice(device& from, device& to);
            void save();
            void load();

            template<typename Func> 
            void forEachRegisteredDevices(Func&& func) const {

                for (const auto& [id, dev] : _devices) { 
                    if (!(dev.isWebAdmin() || dev.isPersistent())) continue;
                    func(id, dev);
                }

            }

            device* get(const dUID_t& uID);
            device* getByMAC(const std::string& mac);

    };
    
}