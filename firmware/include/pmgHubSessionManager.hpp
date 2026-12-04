#pragma once

#include <map>
#include <pmgHubServicesBase.hpp>
#include <pmgHubCryptoManager.hpp>

namespace pmgHub {

    class services;

    class sessionManager : public servicesBase {

        public:

            enum class sessionType : uint32_t {
                unknown = 0,
                device = 1,
                webAdmin = 2
            };

        private:

            struct sessionData {
                uint32_t lastActivity;
                sessionType type;
                sessionData(uint32_t lActivity, sessionType sType): lastActivity(lActivity), type(sType) {};
            };

            uint32_t _timeoutMs;
            std::string _storePath;
            std::map<token_t, sessionData> _sessions;

            uint32_t _timeoutTicketMs;
            uint32_t _maxTickets;
            std::map<token_t, uint32_t> _wsTickets;

            void loadSession();
            void saveSessions();
            void cleanup(bool save = true);
            void cleanupWsTicket();

        public:

            sessionManager(uint32_t timeoutMs = 60*60*1000, const std::string& storePath = "/sessions.json");
            ~sessionManager() = default;

            token_t create(sessionType session_type);

            bool isType(const token_t& token, sessionType session_type);
            sessionType getType(const token_t& token);

            bool validate(const token_t& token);

            bool remove(const token_t& token);

            uint32_t countActiveSessions();

            token_t generateWsTicket();
            bool validateWsTicket(const token_t& ticket);

            uint32_t countActiveTickets();

    };

}