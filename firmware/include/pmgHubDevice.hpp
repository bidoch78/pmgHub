#pragma once

#include <pmgHubServicesBase.hpp>
#include <pmgHubCryptoManager.hpp>
#include <ArduinoJson.h>

namespace pmgHub {

    using dUID_t = std::string;

    class device : public servicesBase {

        private:

            dUID_t _uid;
            token_t _token;
            bool _isWebAdmin = false;
            bool _listenSensors = false;
            bool _connected = false;
            bool _pairing = false;
            bool _persistent = false;
            std::string _name;
            std::string _mac;
//             //std::map<> _sensors
//             // std::map<> _typeUnits
            std::string _nonce;
            
        public:

            device();
            device(token_t token);

            ~device() = default;

            const dUID_t& getUID() const;
            const std::string& getMAC() const; 
            bool isWebAdmin();
            bool isConnected();

            void setMAC(const std::string mac);
            void setWebAdmin(bool admin);
            void setConnected(bool conn);

            ////////
            ////////

            void sensorsToJson(JsonArray& sensorArray, const std::vector<uint32_t>& sensorIds = {}, bool withAllUnits = false);

    };

}