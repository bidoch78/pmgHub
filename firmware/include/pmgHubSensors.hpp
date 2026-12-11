#pragma once

#include <pmgUnits.hpp>
#include <pmgSensor.hpp>

namespace pmgHub {

    using namespace pmg::core;

    namespace sensorNames {
        inline constexpr const char* ENGINE_AIRPRESSURE     = "MAP";
        inline constexpr const char* ENGINE_COOLANTTEMP     = "Coolant Temperature";
        inline constexpr const char* ENGINE_WB_LEFT         = "WB Left";
        inline constexpr const char* ENGINE_WB_RIGHT        = "WB Right";
        inline constexpr const char* ENGINE_OIL_PRESSURE    = "Oil Pressure";
        inline constexpr const char* FUEL_PRESSURE          = "Fuel Pressure";
        inline constexpr const char* FUEL_LEVEL             = "Fuel Level";
        inline constexpr const char* TRANS_OIL_TEMP         = "T. Oil Temperature";
        inline constexpr const char* TRANS_SOL_A            = "T. SolA";
        inline constexpr const char* TRANS_SOL_B            = "T. SolB";
        inline constexpr const char* TRANS_SOL_LC           = "T. SolLC";
        inline constexpr const char* TRANS_GEARSEL_NA       = "T. Selector NA";
        inline constexpr const char* TRANS_GEARSEL_1        = "T. Selector 1";
        inline constexpr const char* TRANS_GEARSEL_2        = "T. Selector 2";
        inline constexpr const char* TRANS_GEARSEL_D        = "T. Selector D";
        inline constexpr const char* TRANS_GEARSEL_R        = "T. Selector R";
        inline constexpr const char* ENV_DAYNIGHT           = "Day/Night";
        inline constexpr const char* FUEL_LEVEL_LOW         = "Fuel Low Warning";
        inline constexpr const char* TRANS_GEARSEL          = "T. Gear";
        inline constexpr const char* TRANS_SELECTOR         = "T. Selector";
    }

    namespace categoryNames {
        inline constexpr const char* ENGINE          = "ENGINE";
        inline constexpr const char* FUEL            = "FUEL";
        inline constexpr const char* TRANSMISSION    = "TRANSMISSION";
        inline constexpr const char* ENV             = "ENVIRONMENT";
    }

    class sensors {

        private:

            uint32_t _lastUpdate = 0;

            units _units;
            std::map<sensorId, sensor> _sensors;
            
            void generateTransGearSel(sensor* const sensor);
            void generateTransSelector(sensor* const sensor);
            void generateFuelLowLevel(sensor* const sensor);

        public:

            sensors();
            virtual ~sensors() = default;

            sensor* find(sensorId sid);
            const sensor* find(sensorId sid) const;
            
            void update();
            virtual void retrieveSensors(const std::vector<sensor*>& sensors) = 0;
            
            const units& getUnits() const;

            //void unitToJson(JsonObject& obj, units::unitData& udata, bool isdefault = false);
            //void unitsToJson(JsonArray& sensorArray, const std::vector<uint32_t>& sensorIds = {}, bool withAllUnits = false);

            /////////////////////////////
            /////////////////////////////

            template<typename T>
            T getSensorValue(sensorId sId, T defaultValue) const {
                const sensor* s = find(sId);
                if (s == nullptr) return defaultValue;
                return units::getValue<T>(s->getValue(), defaultValue);
            }
            
            template<typename Func> 
            void forEach(Func&& func, const std::vector<sensorId>& sensorIds = {}) const {

                if (sensorIds.empty()) {
                    for (const auto& [id, s] : _sensors) func(id, s);
                }
                else {
                    for (const auto& id : sensorIds) {
                        auto it = _sensors.find(id);
                        if (it != _sensors.end()) func(it->first, it->second);
                    }
                }

            }
    
    };
}