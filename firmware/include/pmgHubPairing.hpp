#pragma once

#include <pmgHubServicesBase.hpp>
#include <pmgHubDevice.hpp>
#include <map>

namespace pmgHub {

    class pairingDevices: public servicesBase  {

        public:

            inline static uint32_t execCleanPairingDevices = 10 * 1000;
            inline static uint32_t maxAttempts = 3;

            struct checkReturnPairingCode {
                const bool validate;
                const int32_t remainingAttempts;
                checkReturnPairingCode(bool v, uint32_t r): validate(v), remainingAttempts(r) {}
            };

            struct checkReturnPairingConn {
                const bool validate;
                const std::string msg;
                checkReturnPairingConn(bool v, const std::string& m = ""): validate(v), msg(m) {}
            };

        private:

            struct pairingData {
                std::string pairingCode;
                uint32_t attempts;
            };

            uint32_t _pairingWindowMs;

            uint32_t _pairingWindowStartAtMs;
            uint32_t _pairingWindowRemainingSentMs;
            uint32_t _pairingCleanLastExecMs;

            std::map<dUID_t, pairingData> _pairingDevices;
            
        public:

            pairingDevices(uint32_t pWindowMs): _pairingWindowMs(pWindowMs) {}
            ~pairingDevices() = default;

            void openWindow();
            void closeWindow();
            bool windowIsOpened();

            int32_t getNextRemainingTimeMs();
            checkReturnPairingConn checkDevicePairingConnect(std::string &mac, std::string &pairingcode);

            void addPairingDevice(device& d, std::string &pairingCode);
            void removePairindDevice(device& d);
            checkReturnPairingCode checkPairingCode(dUID_t uID, std::string& code);

            std::vector<dUID_t> cleanPairingDevices();
            uint32_t pairingDeviceCount();
            device* findDevice(const dUID_t& uID) const;

            template<typename Func> 
            void forEach(Func&& func) const {

                auto invoke = [&](const dUID_t& id, const pairingData& data, const device* dev) {
                    if constexpr (std::is_invocable_v<Func, const dUID_t&>) {
                        func(id);
                    }
                    else if constexpr (std::is_invocable_v<Func, const dUID_t&, const pairingData&>) {
                        func(id, data);
                    }
                    else if constexpr (std::is_invocable_v<Func, const dUID_t&, const pairingData&, const device*>) {
                        func(id, data, dev);
                    }
                    else if constexpr (std::is_invocable_v<Func, const device*>) {
                        func(dev);
                    }
                    else {
                        static_assert(sizeof(Func) == 0, "pairingDevices.forEach - Unsupported callback signature");
                    }
                };
                
                for(const auto& [uID, sData]: _pairingDevices) {
                    device* dev = findDevice(uID);
                    invoke(uID, sData, dev);
                }

            }

    };

}