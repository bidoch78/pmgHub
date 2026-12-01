#pragma once

#include <pmgHubServicesBase.hpp>
#include <pmgHubDevice.hpp>
#include <map>

namespace pmgHub {

    class devices : public servicesBase {

        private:

            std::map<token_t, device> _devices;
            
        public:

            devices() = default;
            ~devices() = default;

            device& registerWebAdmin(const token_t token);
            device& registerDevice();

    };
    
}