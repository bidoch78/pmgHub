#pragma once

#include <pmgHubConfig.h>
#include <pmgHubServices.hpp>
#include <esp_http_server.h>

namespace pmgHub {

    class webAuth {

        private:

            services& _services;

        public:

            webAuth(services& svc): _services(svc) {}
            ~webAuth() = default;

            static std::string getCookieData(const std::string& cookieHeader, const std::string& cookieName);
            static std::string getCookieFromReq(httpd_req_t* req);

            std::string setSessionCookie(std::string& token, uint32_t maxAgeMs = pmgHub::config::sessionTimeoutMs);
            std::string clearSessionCookie();
        
            std::string getSessionToken(httpd_req_t* req);
            bool isAuthenticated(httpd_req_t* req);
            sessionManager::sessionType getSessionTypeAuthenticated(httpd_req_t* req);

    };

}