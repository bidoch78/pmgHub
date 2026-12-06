#include <pmgHubSessionManager.hpp>
#include <pmgUtils.hpp>
#include <pmgHubConfig.h>

namespace pmgHub {

    sessionManager::sessionManager(uint32_t timeoutMs, const std::string& storePath) : _timeoutMs(timeoutMs), _storePath(storePath) {
        //Load last sessions stored    
        loadSession();
        _timeoutTicketMs = pmgHub::config::webSocketTicketTimeoutMs;
        _maxTickets = pmgHub::config::webSocketMaxTickets;
    }

    void sessionManager::loadSession() {

    }

    void sessionManager::saveSessions() {

    }

    void sessionManager::cleanup(bool save) {
        
        uint32_t now = pmg::util::time::millis();
        uint32_t removedCount = 0;

        for (auto it = _sessions.begin(); it != _sessions.end(); ) {
            if (now - it->second.lastActivity > _timeoutMs) {
                it = _sessions.erase(it);
                removedCount++;
            } else {
                ++it;
            }
        }

        if (removedCount > 0 && save) saveSessions();

        cleanupWsTicket();

    }

    token_t sessionManager::create(sessionType session_type) {
        
        cleanup();

        //If number of sessions is greater than maxSessions, remove the oldest session based on the lastActivity timestamp
        if (_sessions.size() >= pmgHub::config::maxSessions) {
            
            const token_t* oldToken = nullptr;
            uint32_t oldActivity;
            for (auto& [token, sessionData] : _sessions) {
                if (oldToken == nullptr || oldActivity > sessionData.lastActivity) {
                    oldToken = &token;
                    oldActivity = sessionData.lastActivity;
                }
            }

            if (oldToken != nullptr) remove(*oldToken);

        }

        //Create a new session token and ensure it's unique
        token_t token;
        do {
            token = CryptoManager::generateToken();
        } while (!_sessions.emplace(token, sessionData(pmg::util::time::millis(), session_type)).second);

        return token;

    }

    bool sessionManager::isType(const token_t& token, sessionManager::sessionType session_type) {
        return getType(token) == session_type;
    }

    sessionManager::sessionType sessionManager::getType(const token_t& token) {
        auto it = _sessions.find(token);
        return it != _sessions.end() ? it->second.type : sessionManager::sessionType::unknown;
    }

    bool sessionManager::validate(const token_t& token) {
        auto it = _sessions.find(token);
        if (it != _sessions.end()) {

            uint32_t now = pmg::util::time::millis();

            if (now - it->second.lastActivity > _timeoutMs) {
                remove(token);
                return false;
            }

            it->second.lastActivity = now;
            return true;

        }
        return false;
    }

    bool sessionManager::remove(const token_t& token) {
        bool removed = _sessions.erase(token) > 0;
        saveSessions();
        return removed;
    }

    uint32_t sessionManager::countActiveSessions() { return _sessions.size(); }

    /** WebSocket Tickets */

    void sessionManager::cleanupWsTicket() {

        uint32_t now = pmg::util::time::millis();

        for (auto it = _wsTickets.begin(); it != _wsTickets.end();) {

            if (now - it->second > _timeoutTicketMs) {
                it = _wsTickets.erase(it);
            }
            else {
                ++it;
            }

        }

    }

    token_t sessionManager::generateWsTicket() {

        cleanupWsTicket();        

        if (_wsTickets.size() > _maxTickets) return {};

        token_t ticket = CryptoManager::generateToken();
        _wsTickets.emplace(ticket, pmg::util::time::millis());

        return ticket;

    }

    bool sessionManager::validateWsTicket(const token_t& ticket) {

        cleanupWsTicket();

        auto it = _wsTickets.find(ticket);
        bool isOk = false;

        //find
        if (it != _wsTickets.end()) {
            uint32_t now = pmg::util::time::millis();
            isOk = (now - it->second) <= _timeoutTicketMs;
            _wsTickets.erase(it);
        }

        return isOk;        

    }

    uint32_t sessionManager::countActiveTickets() { return _wsTickets.size(); }

}