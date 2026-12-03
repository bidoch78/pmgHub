#include <pmgHubWebAuth.hpp>

namespace pmgHub {

    std::string webAuth::setSessionCookie(std::string& token, uint32_t maxAgeMs) {
        return "session=" + token + "; HttpOnly; SameSite=Strict; Path=/; Max-Age=" + std::to_string(maxAgeMs/1000);
    }

    std::string webAuth::clearSessionCookie() {
        return "session=; HttpOnly; SameSite=Strict; Path=/; Max-Age=0";
    }

    std::string webAuth::getSessionToken(httpd_req_t* req) { 
        return getCookieData(webAuth::getCookieFromReq(req), "session"); 
    }

    bool webAuth::isAuthenticated(httpd_req_t* req) {
        token_t token = getSessionToken(req);
        return _services.getSessions().validate(token);
    };

    sessionManager::sessionType webAuth::getSessionTypeAuthenticated(httpd_req_t* req) { 
        token_t token = getSessionToken(req);
        if (!_services.getSessions().validate(token)) return sessionManager::sessionType::unknown;
        return _services.getSessions().getType(token);
    };

    std::string webAuth::getCookieFromReq(httpd_req_t* req) {

        size_t len = httpd_req_get_hdr_value_len(req, "Cookie");

        if (len == 0) return "";

        std::string cookies(len + 1, '\0');

        if (httpd_req_get_hdr_value_str(req, "Cookie", cookies.data(), len + 1) != ESP_OK) { return ""; }

        cookies.resize(len);

        return cookies;

    }

    std::string webAuth::getCookieData(const std::string& cookieHeader, const std::string& cookieName) {

    size_t start = 0;

        while (start < cookieHeader.length()) {

            size_t end = cookieHeader.find(';', start);

            if (end == std::string::npos) end = cookieHeader.length();

            std::string part = cookieHeader.substr(start, end - start);

            // Trim
            auto trim = [](std::string& s) {
                auto notSpace = [](unsigned char c) { return !std::isspace(c); };
                s.erase(s.begin(), std::find_if(s.begin(), s.end(), notSpace));
                s.erase(std::find_if(s.rbegin(), s.rend(), notSpace).base(), s.end());
            };

            trim(part);

            size_t separator = part.find('=');

            if (separator != std::string::npos) {

                std::string name = part.substr(0, separator);
                trim(name);

                if (name == cookieName) {
                    std::string value = part.substr(separator + 1);
                    trim(value);
                    return value;
                }

            }

            start = end + 1;

        }

        return "";

    }

}