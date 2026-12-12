#pragma once

#include <ArduinoJson.h>
#include <pmgSensor.hpp>

namespace pmgHub {

    class sensors;
    class devices;

    struct unitData;

    namespace json {

        void unitToJson(JsonObject obj, const unitData& unit, bool isdefault = false);
        void allUnitsByTypeToJson(JsonObject obj, const sensors& sensors);

        void sensorsToJson(JsonArray sensorArray, const sensors& sensors, const std::vector<uint32_t>& sensorIds = {}, bool withAllUnits = false);
        void deviceRegisteredToJson(JsonArray deviceArray, const devices& devices);

        void sensorsDataToJson(JsonObject data, const std::vector<pmg::core::sensor::sensorData>& sdata);

    }

}