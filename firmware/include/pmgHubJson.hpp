#pragma once

#include <pmgUnits.hpp>
#include <pmgSensor.hpp>
#include <pmgHubSensors.hpp>
#include <pmgHubDevices.hpp>
#include <pmgHubServices.hpp>
#include <ArduinoJson.h>

namespace pmgHub {

    namespace json {

        void unitToJson(JsonObject obj, const pmg::core::units::unitData& unit, bool isdefault = false);
        void allUnitsByTypeToJson(JsonObject obj, const sensors& sensors);

        void sensorToJson(JsonObject obj, const sensor& s, bool addUnit);
        void sensorsToJson(JsonArray sensorArray, const sensors& sensors, const std::vector<uint32_t>& sensorIds = {}, bool addUnit = false);
        
        void deviceToJson(JsonObject obj, const device& d);
        void deviceRegisteredToJson(JsonArray deviceArray, const devices& devices);

        void sensorsDataToJson(JsonObject data, const std::vector<pmg::core::sensor::sensorData>& sdata);
        //void sendDevicesListToAdmin(pmgHub::services& serv);
        //void sendPairingListToAdmin(pmgHub::services& serv);
        void sendPairingRemainingTimeToAdmin(pmgHub::services& serv, uint32_t ms);
        void sendRegisteredAndPairingReqDevicesToAdmin(pmgHub::services& serv);
        void sendAuthentificationData(pmg::core::webSocket& ws, const token_t& token, const std::string& nonce, const std::string&signature);
        void sendPairingWrongCode(pmg::core::webSocket& ws, const dUID_t& duid, uint32_t remainingAttempts);

        class chunkedJsonData {

            public:

                using Callback = std::function<void()>;
                using ItemBuilder = std::function<void(JsonObject)>;

            private:

                JsonDocument& _refToJDoc;
                Callback _callback;
                std::size_t _maxSize;

                bool _start = false;
                bool _finish = false;

            public:

                chunkedJsonData(JsonDocument& jdoc, Callback callback, std::size_t maxSize) : _refToJDoc(jdoc), _callback(std::move(callback)), _maxSize(maxSize) {};
                ~chunkedJsonData() = default;

                void add(JsonObject toJ, ItemBuilder builder);
                void finish(JsonObject toJ);
                void reset();

        };

    }

}