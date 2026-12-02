#pragma once

#include <pmgHubServices.hpp>
#include <pmgHubCryptoManager.hpp>
#include <ArduinoJson.h>

namespace pmgHub {

    class webCredentials {

        private:

            services& _services;
            JsonDocument readCredentials();
            std::string _emergencyPassword;

        public:

            webCredentials(services& svc) : _services(svc) { _emergencyPassword = CryptoManager::generateNonce(); }
            ~webCredentials() = default;

            bool hasCredentials();
            bool isValidPassword(const std::string& password);
            bool initializeCredentials(const std::string& password);
            void resetCredentials();

            std::string& getEmergencyPassword();

    };

}