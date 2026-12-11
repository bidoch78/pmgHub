#pragma once

#include <ArduinoJson.h>

namespace pmgHub {

    class sensors;
    struct unitData;

    namespace json {

        void unitToJson(JsonObject obj, const unitData& unit, bool isdefault = false);
        void allUnitsByTypeToJson(JsonObject obj, const sensors& sensors);

        void sensorsToJson(JsonArray obj, const sensors& sensors, const std::vector<uint32_t>& sensorIds = {}, bool withAllUnits = false);

    }

}