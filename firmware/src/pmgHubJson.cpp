#include <pmgHubJson.hpp>

namespace pmgHub::json {

    void unitToJson(JsonObject obj, const units::unitData& unit, bool isdefault) {

        obj["type"] = unit.type;
        obj["typename"] = unit.typeName;
        obj["id"] = unit.id;
        obj["name"] = unit.unitName;
        obj["decimal"] = unit.decimals;
        obj["default"] = isdefault;
                
    }

    void allUnitsByTypeToJson(JsonObject obj, const sensors& sensors) {

        sensors.getUnits().forEach([&](unitId id, const units::unitData& unitD) {

            std::string typeStr = std::to_string(unitD.type);
            JsonArray array = obj[typeStr].is<JsonArray>() ? obj[typeStr].as<JsonArray>() : obj[typeStr].to<JsonArray>();

            unitToJson(array.add<JsonObject>(), unitD, false);

        });

    }

    void sensorToJson(JsonObject obj, const pmg::core::sensor& s, bool withAllUnits) {

        const units::unitData sensorUnit = s.getUnit();

        JsonObject JSensor = obj["sensor"].to<JsonObject>();
        JSensor["id"] = s.getId();
        JSensor["category"] = s.getCategory();
        JSensor["name"] = s.getName();
        JSensor["type"] = sensorUnit.type;
        JSensor["rate"] = s.getSampleRate();
    
        if (!withAllUnits) {
            unitToJson(obj["unit"].to<JsonObject>(), sensorUnit, true);
        }

    }

    void sensorsToJson(JsonArray sensorArray, const sensors& sensors, const std::vector<uint32_t>& sensorIds, bool withAllUnits) {

        sensors.forEach([&](sensorId id, const sensor& s) {
            sensorToJson(sensorArray.add<JsonObject>(), s, withAllUnits);
        });

    }

    void deviceToJson(JsonObject obj, const device& d) {

        obj["connected"] = d.isConnected();
        obj["mac"] = d.getMAC();
        obj["name"] = nullptr;
        obj["type"] = d.isWebAdmin() ? "admin": "device";
        obj["uID"] = d.getUID();        

    }

    void deviceRegisteredToJson(JsonArray deviceArray, const devices& devices) {

        devices.forEachRegisteredDevices([&](dUID_t id, const device& d) {
            deviceToJson(deviceArray.add<JsonObject>(), d);
        });

    }

    void sensorsDataToJson(JsonObject data, const std::vector<pmg::core::sensor::sensorData>& sdata) {

        for(auto& sValue : sdata ) {

            JsonObject obj = data[std::to_string(sValue.id)].to<JsonObject>();
            obj["voltage"] = units::roundValue(sValue.voltage, 2);
            obj["srate"] = sValue.rate;

            JsonObject objValue = obj["value"].to<JsonObject>();
            for(const auto& [unitId, unitValue] : sValue.values ) {
                
                std::visit([&](const auto& value) {
                    using T = std::decay_t<decltype(value)>;
                    if constexpr (std::is_same_v<T, std::monostate>) {
                        objValue[std::to_string(unitId)] = nullptr;
                    } else {
                        objValue[std::to_string(unitId)] = value;
                    }
                }, unitValue);

            }

        }

    }

    void chunkedJsonData::add(JsonObject toJ, chunkedJsonData::ItemBuilder builder) {

        if (_finish || !builder) return;

        if (!_start) {
            toJ["start"] = true;
            toJ["items"].to<JsonArray>();
            _start = true;
        }

        JsonArray jItems = toJ["items"].as<JsonArray>();
       
        JsonObject jItem = toJ["items"].add<JsonObject>();
        builder(jItem);

        if (measureJson(_refToJDoc) > _maxSize) {
            //Remove it and send
            jItems.remove(jItems.size() - 1);
            if (jItems.size() > 0) {
                //Sent
                _callback();    
                //Clean JsonObject that receives data
                toJ.clear();
                //Recreate node items
                toJ["items"].to<JsonArray>();
            }

            JsonObject jItem = toJ["items"].add<JsonObject>();
            builder(jItem);

            // Single item too large !!
            if (measureJson(_refToJDoc) > _maxSize) {
                jItems.remove(jItems.size() - 1);
                return; // Ideally report an error
            }

        }
        
    }

    void chunkedJsonData::finish(JsonObject toJ) {

        if (_finish) return;

        _finish = true;

        if (!_start) {
            toJ["start"] = true;
            toJ["items"].to<JsonArray>();
            _start = true;
        }

        toJ["end"] = true;
        _callback();

    }

}