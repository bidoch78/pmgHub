#pragma once

#include <pmgHubServices.hpp>
#include <ArduinoJson.h>

namespace pmgHub {

    class webCredentials {

        private:

            services& _services;
            JsonDocument readCredentials();

        public:

            webCredentials(services& svc) : _services(svc) {}
            ~webCredentials() = default;

            bool hasCredentials();
            bool isValidPassword(const std::string& password);
            bool initializeCredentials(const std::string& password);

    };

}