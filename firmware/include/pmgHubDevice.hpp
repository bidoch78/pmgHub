#pragma once

#include <pmgHubServicesBase.hpp>
#include <pmgHubCryptoManager.hpp>
#include <ArduinoJson.h>
#include <pmgUnits.hpp>
#include <pmgSensor.hpp>
#include <map>

namespace pmgHub {

    using dUID_t = std::string;

    class device : public servicesBase {
        friend class devices;

        private:

            struct deviceSensorData {
                pmg::core::unitValue lastValue;
                std::vector<pmg::core::unitId> unitToSent;
                deviceSensorData(const pmg::core::unitValue& val, pmg::core::unitId uId): lastValue(val) {
                    unitToSent.emplace_back(uId);
                }
            };

            dUID_t _uid;
            token_t _token;
            bool _isWebAdmin = false;
            bool _listenSensors = false;
            bool _connected = false;
            bool _pairing = false;
            bool _persistent = false;
            std::string _name;
            std::string _mac;
            std::map<pmg::core::sensorId, deviceSensorData> _sensors;
//             // std::map<> _typeUnits
            std::string _nonce;
            
        public:

            device();
            explicit device(token_t token);
           
            ~device();

            const dUID_t& getUID() const;
            const std::string& getMAC() const; 
            const token_t& getToken() const;
            const std::string& getNonce() const;
            const std::string& getName() const;

            bool isWebAdmin() const;
            bool isConnected() const;
            bool isPersistent() const;
            bool isPairing() const;

            void setMAC(const std::string mac);
            void setWebAdmin(bool admin);
            void setConnected(bool conn);
            void setPersistent(bool p);
            void setPairing(bool p);
            void setToken(const token_t token);
            void setNounce(const std::string nonce);
            void setName(const std::string name);

            void startListenAllSensors();
            //void startListenSensors(const std::vector<sensorId>& sensors);
            void stopListenSensors();

            std::vector<pmg::core::sensor::sensorData> sensorsValueToSend();

            static bool isValidMAC(std::string &mac);
            static std::string generateVirtualMac();

    };

}