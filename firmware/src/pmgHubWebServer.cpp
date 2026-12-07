#include <pmgHubWebServer.hpp>
#include <pmgUtils.hpp>
#include <pmgWebSocketTx.hpp>
#include <pmgHubConfigLog.h>
#include <pmgLog.hpp>

using namespace pmgHub;

webServer* webServer::_instance = nullptr;

void webServer::onWiFiEvent(WiFiEvent_t event, WiFiEventInfo_t info) {

    switch (event) {
        case ARDUINO_EVENT_WIFI_STA_CONNECTED:
            LOG_NETWORK(pmg::core::Log::WIFI, "Connected to WiFi");
            break;

        case ARDUINO_EVENT_WIFI_STA_GOT_IP:
            _firstConnection = false;
            LOG_NETWORK(pmg::core::Log::WIFI, "IP: %s", WiFi.localIP().toString().c_str());
            LOG_NETWORK(pmg::core::Log::WIFI, "MAC: %s", WiFi.macAddress().c_str());
            LOG_APPLICATION(pmg::core::Log::STDOUTPUT, "Emergency Password: %s", _webCredentials.getEmergencyPassword().c_str());
            //Start the http server
            startHttpServer();
            break;

        case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
            LOG_NETWORK(pmg::core::Log::WIFI, "Disconnected from WiFi");
            break;

        default:
            break;
    }

}

bool webServer::returnFile(httpd_req_t* req, const std::string& uri) {

    if (!_services.getStorage().isWebReady()) return false;

    fs::LittleFSFS& web = _services.getStorage().getWebFS();

    if (web.exists(uri.c_str())) {

        File file = web.open(uri.c_str(), "r");

        // define MIME
        httpd_resp_set_type(req, getContentType(uri));

        char buffer[1024];
        while (file.available()) {
            size_t len = file.readBytes(buffer, sizeof(buffer));
            if (httpd_resp_send_chunk(req, buffer, len) != ESP_OK) {
                file.close();
                return false;
            }
        }

        file.close();

        // end of chunked
        httpd_resp_send_chunk(req, nullptr, 0);

        return true;
    }
    
    return false;

}

const char* webServer::getContentType(const std::string& path) {

    size_t extensionStart = path.rfind('.');

    if (extensionStart == std::string::npos) return "application/octet-stream";

    std::string extension = path.substr(extensionStart + 1);

    std::transform(extension.begin(), extension.end(), extension.begin(), [](unsigned char c) {
            return static_cast<char>(std::tolower(c));
        }
    );

    if (extension == "html") return "text/html";
    if (extension == "css") return "text/css";
    if (extension == "js") return "application/javascript";
    if (extension == "json") return "application/json";
    if (extension == "svg") return "image/svg+xml";
    if (extension == "png") return "image/png";
    if (extension == "jpg" || extension == "jpeg") return "image/jpeg";
    if (extension == "ico") return "image/x-icon";

    return "application/octet-stream";

}

bool webServer::isWebFile(const std::string& uri) {

    if (!_services.getStorage().isWebReady()) return false;

    // Exclude API and WebSocket routes
    if (uri.compare(0, 5, "/api/") == 0) return false;
    if (uri == "/api") return false;
    if (uri == "/login") return false;
    if (uri == "/logout") return false;
    if (uri.compare(0, 4, "/ws/") == 0) return false;
    if (uri == "/ws") return false;

    fs::LittleFSFS& webFS = _services.getStorage().getWebFS();

    if (!webFS.exists(uri.c_str())) return false;

    File file = webFS.open(uri.c_str(), "r");
    if (!file) return false;

    bool isFile = !file.isDirectory();

    file.close();

    return isFile;

}

void webServer::initialize() {

    //WIFI
    WiFi.onEvent([this](WiFiEvent_t event, WiFiEventInfo_t info) { this->onWiFiEvent(event, info); });
    WiFi.mode(pmgHub::config::WIFI_MODE);

    if (pmgHub::config::WIFI_MODE == WIFI_STA) {
        WiFi.begin(pmgHub::config::WIFI_STA_SSID, pmgHub::config::WIFI_STA_PASSWORD);
    }
    else {
        WiFi.softAP(pmgHub::config::WIFI_AP_SSID, pmgHub::config::WIFI_AP_PASSWORD);
    }

}

bool webServer::getPostData(httpd_req_t* req, std::string& data) {

    data.clear();

    if (req == nullptr) return false;

    const size_t contentLen = req->content_len;

    if (contentLen == 0) return false;

    if (contentLen > pmgHub::config::webServerMaxBodySize) {
        httpd_resp_set_status(req, "413 Payload Too Large");
        httpd_resp_set_type(req, "application/json");
        httpd_resp_sendstr(req, R"({"error":"PAYLOAD_TOO_LARGE"})");
        return false;
    }

    // Allocate the required buffer
    try {
        data.resize(contentLen);
    } catch (const std::bad_alloc&) {
        httpd_resp_set_status(req, "500 Internal Server Error");
        httpd_resp_set_type(req, "application/json");
        httpd_resp_sendstr(req, R"({"error":"OUT_OF_MEMORY"})");
        return false;
    }

    size_t totalReceived = 0;
    uint32_t timeoutCount = 0;

    while (totalReceived < contentLen) {

        const size_t remaining = contentLen - totalReceived;

        const int received = httpd_req_recv(req, data.data() + totalReceived, remaining);

        if (received == HTTPD_SOCK_ERR_TIMEOUT) {

            if (++timeoutCount >= 5) {
                data.clear();
                httpd_resp_set_status(req, "408 Request Timeout");
                httpd_resp_set_type(req, "application/json");
                httpd_resp_sendstr(req, R"({"error":"REQUEST_TIMEOUT"})");
                return false;
            }
            continue;

        }

        if (received <= 0) {
            data.clear();
            return false;
        }

        timeoutCount = 0;
        totalReceived += static_cast<size_t>(received);

    } 

    return true;
    
}

void webServer::process() {

    uint32_t now = pmg::util::time::millis();

    //Check wifi connection
    if (now - _lastWifiCheckStatus >= CHECK_WIFI_EVERY) {

        _lastWifiCheckStatus = now;
        if (!_firstConnection) {
            if (WiFi.status() != WL_CONNECTED) {
                LOG_NETWORK(pmg::core::Log::WIFI, "WIFI disconneted, try to reconnect");
                WiFi.reconnect();
            }
        }

    }

}

void webServer::startHttpServer() {

    if (_server != nullptr) return;

    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.stack_size = 8192;
    config.server_port = 80;
    config.max_open_sockets = pmgHub::config::maxWebSocket;
    config.uri_match_fn = httpd_uri_match_wildcard;
    config.close_fn = closeCallback;

    static_assert(pmgHub::config::maxWebSocket <= CONFIG_LWIP_MAX_SOCKETS - 3, "maxWebSocket is too large for CONFIG_LWIP_MAX_SOCKETS");

    LOG_NETWORK(pmg::core::Log::HTTP, "LWIP max sockets: %d", CONFIG_LWIP_MAX_SOCKETS);
    LOG_NETWORK(pmg::core::Log::HTTP, "HTTP config: max_open_sockets=%u lru_purge=%d", static_cast<unsigned int>(config.max_open_sockets), config.lru_purge_enable);

    if (httpd_start(&_server, &config) != ESP_OK) {
        _server = nullptr;
        LOG_NETWORK(pmg::core::Log::HTTP, "Unable to start HTTP server");
        return;
    }

    httpd_uri_t wsAdmin = {
        .uri      = "/ws/admin",
        .method   = HTTP_GET,
        .handler  = webSocketAdminHandler,
        .user_ctx = this,
        .is_websocket = true,
        //.ws_pre_handshake_cb = webSocketHandshakeHandler
    };

    if (httpd_register_uri_handler(_server, &wsAdmin) != ESP_OK) {
        LOG_NETWORK(pmg::core::Log::WEBSOCKET, "Unable to register WebSocket admin handler");
    }

    httpd_uri_t wsDevice = {
        .uri      = "/ws/device",
        .method   = HTTP_GET,
        .handler  = webSocketDeviceHandler,
        .user_ctx = this,
        .is_websocket = true,
        //.ws_pre_handshake_cb = webSocketHandshakeHandler
    };

    if (httpd_register_uri_handler(_server, &wsDevice) != ESP_OK) {
        LOG_NETWORK(pmg::core::Log::WEBSOCKET, "Unable to register WebSocket device handler");
    }

    httpd_uri_t httpGetUri = {
        .uri      = "/*",
        .method   = HTTP_GET,
        .handler  = httpUriHandler,
        .user_ctx = this
    };

    if (httpd_register_uri_handler(_server, &httpGetUri) != ESP_OK) {
        LOG_NETWORK(pmg::core::Log::HTTP, "Unable to register HTTP handler (1)");
    }

    httpd_uri_t httpPOSTUri = {
        .uri      = "/*",
        .method   = HTTP_POST,
        .handler  = httpUriHandler,
        .user_ctx = this
    };

    if (httpd_register_uri_handler(_server, &httpPOSTUri) != ESP_OK) {
        LOG_NETWORK(pmg::core::Log::HTTP, "Unable to register HTTP handler (2)");
    }

    // Create Websocket buffer manager
    // _webSocketTx = std::make_unique<pmg::core::webSocketTx>(_server);
    // if (!_webSocketTx->isInitialized()) {
    //     LOG_NETWORK(config::Log::WEBSOCKET, "Unable to initialise Websocket TX");
    // }

}

esp_err_t webServer::httpUriHandler(httpd_req_t* req) {
    
    //Becasue it's static function we get the context and execute webHandler to retrieve context
    webServer* self = static_cast<webServer*>(req->user_ctx);
    return self->webHandler(req);

}

esp_err_t webServer::webHandler(httpd_req_t *req) {

const int fd = httpd_req_to_sockfd(req);

LOG_NETWORK(
    pmg::core::Log::HTTP,
    "HTTP ENTER: fd=%d method=%d uri=%s",
    fd,
    static_cast<int>(req->method),
    req->uri
);

    std::string path = req->uri;

    // -------------------------------
    // ---- WEB
    // ----

    // ---------- STATIC ASSETS ----------

    LOG_NETWORK(pmg::core::Log::HTTP, "Request: %s", path.c_str());

    const std::string& webFile = path;

    if (isWebFile(webFile)) {
        returnFile(req, webFile); 
        return ESP_OK;
    }

    const bool isAuth = _webAuth.isAuthenticated(req);

    // ----------  API PUBLIC ROUTES ----------
    if (path.find("/api/") != std::string::npos) {

        // ---------- API CREDENTIALS IS CREATED ?----------
        if (path == "/api/auth/status" && req->method == HTTP_GET) {
            const char* status = _webCredentials.hasCredentials() ? "true" : "false";
            std::string json = std::string(R"({"initialized":)") + status + "}";
            httpd_resp_set_type(req, "application/json; charset=utf-8");
            return httpd_resp_send(req, json.data(), json.size());
        }

        // ---------- API LOGOUT  ----------
        if (path == "/api/logout" && req->method == HTTP_POST) {
            const token_t token = _webAuth.getSessionToken(req);
            if (!token.empty()) _services.getSessions().remove(token);
            std::string cookie = _webAuth.clearSessionCookie();
            httpd_resp_set_hdr(req, "Set-Cookie", cookie.c_str());
            std::string json = R"({"ok":true})";
            httpd_resp_set_type(req, "application/json; charset=utf-8");
            return httpd_resp_send(req, json.data(), json.size());
        }                    

    }

    // ----------  LOGIN REDIRECTION ----------                
    if (!isAuth) {

        if (path.find("/api/") != std::string::npos) {

            if (path == "/api/auth/initialize" && req->method == HTTP_POST) {

                std::string body;
                if (!getPostData(req, body)) return ESP_FAIL;

                JsonDocument doc;
                DeserializationError error = deserializeJson(doc, body);
                if (error) {
                    httpd_resp_set_status(req, "400 Bad Request");
                    httpd_resp_set_type(req, "application/json");
                    return httpd_resp_sendstr(req, R"({"error":"Invalid JSON"})");
                }

                JsonVariantConst password = doc["password"];
                if (!password.is<const char*>() || password.as<const char*>()[0] == '\0') {
                    httpd_resp_set_status(req, "400 Bad Request");
                    httpd_resp_set_type(req, "application/json");
                    return httpd_resp_sendstr(req, R"({"error":"INVALID_CREDENTIALS"})");
                }

                std::string passwordString = password.as<std::string>();

                // Save credentials
                if (!_webCredentials.initializeCredentials(passwordString)) {
                    httpd_resp_set_status(req, "400 Bad Request");
                    httpd_resp_set_type(req, "application/json");
                    return httpd_resp_sendstr(req, R"({"error":"FAILED_TO_SAVE_CREDENTIAL"})");
                }

                httpd_resp_set_type(req, "application/json");
                return httpd_resp_sendstr(req, R"({"ok":true"})");

            }
            
            // ---------- API AUTHENTICATION - LOGIN  ----------
            if (path == "/api/login" && req->method == HTTP_POST) {

                std::string body;
                if (!getPostData(req, body)) return ESP_FAIL;

                JsonDocument doc;
                DeserializationError error = deserializeJson(doc, body);
                if (error) {
                    httpd_resp_set_status(req, "400 Bad Request");
                    httpd_resp_set_type(req, "application/json");
                    return httpd_resp_sendstr(req, R"({"error":"Invalid JSON"})");
                }  

                JsonVariantConst password = doc["password"];
                if (!password.is<const char*>() || password.as<const char*>()[0] == '\0') {
                    httpd_resp_set_status(req, "400 Bad Request");
                    httpd_resp_set_type(req, "application/json");
                    return httpd_resp_sendstr(req, R"({"error":"INVALID_CREDENTIALS"})");
                }

                if (!_webCredentials.isValidPassword(password.as<std::string>())) {
                    httpd_resp_set_status(req, "400 Bad Request");
                    httpd_resp_set_type(req, "application/json");
                    return httpd_resp_sendstr(req, R"({"error":"INVALID_CREDENTIALS"})");
                }

                LOG_NETWORK(pmg::core::Log::HTTP, "Login successful");

                token_t token = _services.getSessions().create(sessionManager::sessionType::webAdmin);
                std::string cookie = _webAuth.setSessionCookie(token, pmgHub::config::sessionTimeoutMs);
                httpd_resp_set_hdr(req, "Set-Cookie", cookie.c_str());

                httpd_resp_set_type(req, "application/json");
                return httpd_resp_sendstr(req, R"({"ok":true"})");
                
            }

            // ---------- ERROR ----------
            httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Internal Server Error (2)");
            return ESP_OK;                    

        }
        else {
                    
            if (path != "/login") {
                httpd_resp_set_status(req, "302 Found");
                httpd_resp_set_hdr(req, "Location", "/login");
                httpd_resp_send(req, nullptr, 0);
                return ESP_OK;
            }

        }

    }
    else {

        if (path == "/api/websocket/ticket" &&
            req->method == HTTP_GET) {

            const int fd = httpd_req_to_sockfd(req);

            LOG_NETWORK(pmg::core::Log::HTTP, "TICKET ENTER: fd=%d", fd);

            token_t ticket = _services.getSessions().generateWsTicket();

            if (ticket.empty()) {
                httpd_resp_set_status(req, "429 Too Many Requests");
                httpd_resp_set_type(req, "application/json");
                httpd_resp_set_hdr(req, "Retry-After", "5");
                esp_err_t ret = httpd_resp_sendstr(req, R"({"error":"Too many requests"})");

                LOG_NETWORK(pmg::core::Log::HTTP, "TICKET RESPONSE: fd=%d status=429 ret=%s", fd, esp_err_to_name(ret));

                return ret;
            }

            std::string response = R"({"ticket":")" + ticket + R"("})";
            httpd_resp_set_type(req, "application/json");
            esp_err_t ret = httpd_resp_sendstr(req, response.c_str());

            LOG_NETWORK(pmg::core::Log::HTTP, "TICKET RESPONSE: fd=%d status=200 ret=%s", fd, esp_err_to_name(ret));

            return ret;
        }    

    }

    // ---------- DEFAULT PAGE ----------
    if (path == "/" && req->method == HTTP_GET) {
        returnFile(req, "/index.html");
        return ESP_OK;
    }

    // ---------- LOGIN PAGE ----------
    if (path == "/login" && req->method == HTTP_GET) {
        if (isAuth) {
            // redirect to /
            httpd_resp_set_status(req, "302 Found");
            httpd_resp_set_hdr(req, "Location", "/");
            httpd_resp_send(req, nullptr, 0);
            return ESP_OK;
        }
        returnFile(req, "/login.html");
        return ESP_OK;
    }

    return httpd_resp_send_err(req, HTTPD_404_NOT_FOUND, ("Not found: " + path).c_str());

}

esp_err_t webServer::webSocketAdminHandler(httpd_req_t* req) {
    
    webServer* self = static_cast<webServer*>(req->user_ctx);
    return self->wsHandler(req, true);

}

esp_err_t webServer::webSocketDeviceHandler(httpd_req_t* req) {

    webServer* self = static_cast<webServer*>(req->user_ctx);
    return self->wsHandler(req, false);

}

webSocket* webServer::getWebSocket(int fd) {
    auto it = _webSockets.find(fd);
    if (it == _webSockets.end()) return nullptr;
    return &it->second;    
}

esp_err_t webServer::wsHandler(httpd_req_t *req, bool isAdminRoute) {

    const int fd = httpd_req_to_sockfd(req);

    webSocket* ws = getWebSocket(fd);

    if (ws == nullptr) {
    
        auto [it, inserted] = _webSockets.try_emplace(fd, _server, fd);
        webSocket& newSocket = it->second;   

        if (!inserted) {
            LOG_NETWORK(pmg::core::Log::WEBSOCKET, "WebSocket already exists: fd=%d", fd);
            return ESP_ERR_INVALID_STATE;
        }

        if (isAdminRoute) {
            LOG_NETWORK(pmg::core::Log::WEBSOCKET, "Hello Admin");            

            token_t token = _webAuth.getSessionToken(req);
            device& device = _services.getDevices().registerWebAdmin(token);
            device.setMAC(WiFi.macAddress().c_str());
            _services.getCSManager().add(newSocket, device);
            
        }
        else {
            LOG_NETWORK(pmg::core::Log::WEBSOCKET, "Hello Device");
            
            device& device = _services.getDevices().registerDevice();
            _services.getCSManager().add(newSocket, device);

        }

        ws = &newSocket;

    }

    httpd_ws_frame_t frame{};

    // 1. Récupérer la taille et le type de la frame
    esp_err_t ret = httpd_ws_recv_frame(req, &frame, 0);

    if (ret != ESP_OK) {
        LOG_NETWORK(
            pmg::core::Log::WEBSOCKET,
            "WS header error: fd=%d ret=%s",
            fd,
            esp_err_to_name(ret)
        );

        return ret;
    }

    // Vérifier la taille avant allocation/utilisation
    if (frame.len > pmgHub::config::webServerMaxBodySize) {
        LOG_NETWORK(
            pmg::core::Log::WEBSOCKET,
            "WS frame too large: fd=%d len=%u max=%u",
            fd,
            static_cast<unsigned>(frame.len),
            static_cast<unsigned>(pmgHub::config::webServerMaxBodySize)
        );

        return ESP_FAIL;
    }

    // +1 pour pouvoir terminer un payload texte par '\0'
    std::vector<uint8_t> payload(frame.len + 1);

    frame.payload = payload.data();

    // 2. Consommer réellement le payload
    if (frame.len > 0) {

        ret = httpd_ws_recv_frame(req, &frame, frame.len);

        if (ret != ESP_OK) {
            LOG_NETWORK(
                pmg::core::Log::WEBSOCKET,
                "WS payload error: fd=%d ret=%s",
                fd,
                esp_err_to_name(ret)
            );

            return ret;
        }
    }

    payload[frame.len] = '\0';

    LOG_NETWORK(
        pmg::core::Log::WEBSOCKET,
        "WS received: fd=%d type=%d len=%u data=%s",
        fd,
        static_cast<int>(frame.type),
        static_cast<unsigned>(frame.len),
        reinterpret_cast<char*>(payload.data())
    );

    return ESP_OK;

    // const int fd = httpd_req_to_sockfd(req);

    // webSocket* ws = getWebSocket(fd);

    // if (ws == nullptr) {
    //     return wsConnection(req, fd, isAdminRoute);
    // }

    // std::vector<uint8_t> payload(
    //     pmgHub::config::webServerMaxBodySize + 1
    // );

    // httpd_ws_frame_t frame{};
    // frame.payload = payload.data();

    // const esp_err_t ret = httpd_ws_recv_frame(
    //     req,
    //     &frame,
    //     pmgHub::config::webServerMaxBodySize
    // );

    // if (ret != ESP_OK) {
    //     LOG_NETWORK(
    //         config::Log::WEBSOCKET,
    //         "WS RECEIVE ERROR: fd=%d ret=%s",
    //         fd,
    //         esp_err_to_name(ret)
    //     );

    //     return ret;
    // }

    // LOG_NETWORK(
    //     config::Log::WEBSOCKET,
    //     "WS FRAME: fd=%d type=%d len=%u",
    //     fd,
    //     static_cast<int>(frame.type),
    //     static_cast<unsigned>(frame.len)
    // );

    // if (frame.type == HTTPD_WS_TYPE_TEXT) {
    //     payload[frame.len] = '\0';

    //     ws->dispatchMessage(std::string(
    //         reinterpret_cast<const char*>(payload.data()),
    //         frame.len
    //     ));
    // } else if (frame.type == HTTPD_WS_TYPE_CLOSE) {
    //     LOG_NETWORK(
    //         config::Log::WEBSOCKET,
    //         "WS CLOSE received: fd=%d",
    //         fd
    //     );
    // }

    // return ESP_OK;

//     int fd = httpd_req_to_sockfd(req);

//     //Send message to WebSocket
//     webSocket* ws = getWebSocket(fd);

//     //If doesn't exist => Simulate Connection event
//     if (ws == nullptr) return wsConnection(req, fd, isAdminRoute);

//     LOG_NETWORK(config::Log::WEBSOCKET, "WebSocket is validated");

// httpd_ws_frame_t frame{};

// esp_err_t ret = httpd_ws_recv_frame(req, &frame, 0);

// if (ret != ESP_OK) {
//     return ret;
// }

// std::vector<uint8_t> payload(frame.len);

// if (frame.len > 0) {
//     frame.payload = payload.data();

//     ret = httpd_ws_recv_frame(req, &frame, frame.len);

// LOG_NETWORK(
//     config::Log::WEBSOCKET,
//     "WS HEADER: fd=%d ret=%s type=%d len=%u",
//     fd,
//     esp_err_to_name(ret),
//     static_cast<int>(frame.type),
//     static_cast<unsigned int>(frame.len)
// );

//     if (ret != ESP_OK) {
//         return ret;
//     }
// }

// LOG_NETWORK(
//     config::Log::WEBSOCKET,
//     "WS frame consumed: fd=%d type=%d len=%u",
//     fd,
//     static_cast<int>(frame.type),
//     static_cast<unsigned int>(frame.len)
// );


//     httpd_ws_frame_t frame = {};
//     esp_err_t ret = httpd_ws_recv_frame(req, &frame, 0);    

//     if (frame.type != HTTPD_WS_TYPE_TEXT) {
//         Serial.printf("Ignoring non-text WebSocket frame (type=%d)\n", frame.type);
//         return ESP_OK;
//     }

//     if (frame.len == 0) return ESP_OK;

//     if (frame.len > pmgHub::config::webServerMaxBodySize) {
//         Serial.printf("WebSocket frame too large: %u bytes\n", static_cast<unsigned int>(frame.len));
//         return ESP_FAIL;
//     }

//     uint8_t* payload = static_cast<uint8_t*>(malloc(frame.len + 1));
//     if (payload == nullptr) returAutn ESP_ERR_NO_MEM;

//     frame.payload = payload;
//     ret = httpd_ws_recv_frame(req, &frame, frame.len);
//     if (ret != ESP_OK) {
//         free(payload);
//         Serial.printf("httpd_ws_recv_frame payload error: %s\n", esp_err_to_name(ret));
//         return ret;
//     }

//     payload[frame.len] = '\0';
//     String message(reinterpret_cast<char*>(payload));
//     free(payload);

//     //Serial.printf("Message: %s\n", message.c_str());

//     ws->dispatchMessage(message);
//     return ESP_OK;

//     // int fd = httpd_req_to_sockfd(req);

//     // // Handshake WebSocket
//     // if (req->method == HTTP_GET) {

//     //     Serial.printf(
//     //         "WebSocket connected: path=%s fd=%d\n",
//     //         req->uri,
//     //         fd
//     //     );

//     //     return ESP_OK;
//     // }

//     // httpd_ws_frame_t frame = {};
//     // esp_err_t ret = httpd_ws_recv_frame(req, &frame, 0);

//     // if (ret != ESP_OK) {
//     //     Serial.printf(
//     //         "httpd_ws_recv_frame error: %s\n",
//     //         esp_err_to_name(ret)
//     //     );
//     //     return ret;
//     // }

//     // if (frame.type != HTTPD_WS_TYPE_TEXT) {
//     //     Serial.printf("Ignoring non-text WebSocket frame (type=%d)\n", frame.type);
//     //     return ESP_OK;
//     // }

//     // if (frame.len == 0) return ESP_OK;

//     // if (frame.len > pmgHub::config::webServerMaxBodySize) {
//     //     Serial.printf("WebSocket frame too large: %u bytes\n", static_cast<unsigned int>(frame.len));
//     //     return ESP_FAIL;
//     // }

//     // uint8_t* payload = static_cast<uint8_t*>(malloc(frame.len + 1));
//     // if (payload == nullptr) return ESP_ERR_NO_MEM;

//     // frame.payload = payload;
//     // ret = httpd_ws_recv_frame(req, &frame, frame.len);
//     // if (ret != ESP_OK) {
//     //     free(payload);
//     //     Serial.printf("httpd_ws_recv_frame payload error: %s\n", esp_err_to_name(ret));
//     //     return ret;
//     // }

//     // payload[frame.len] = '\0';

//     // JsonDocument doc;
//     // DeserializationError error = deserializeJson(doc, reinterpret_cast<const char*>(payload), frame.len);
//     // free(payload);

//     // if (error || !doc.is<JsonObject>() || !doc["type"].is<const char*>()) {
//     //     Serial.println("Invalid WebSocket JSON command");
//     //     return ESP_OK;
//     // }

//     // const char* type = doc["type"].as<const char*>();
//     // if (strcmp(type, "webadmin.init") == 0) {
//     //     Serial.println("WebSocket command received: webadmin.init");

//     //     uint8_t response[] = "{\"type\":\"hello\",\"data\":[]}";
//     //     httpd_ws_frame_t responseFrame = {};
//     //     responseFrame.type = HTTPD_WS_TYPE_TEXT;
//     //     responseFrame.payload = response;
//     //     responseFrame.len = sizeof(response) - 1;

//     //     ret = httpd_ws_send_frame(req, &responseFrame);
//     //     if (ret != ESP_OK) {
//     //         Serial.printf("httpd_ws_send_frame error: %s\n", esp_err_to_name(ret));
//     //     }

//     //     Serial.printf("[webSocket] Sent response: ret=%s fd=%d len=%u", esp_err_to_name(ret), httpd_req_to_sockfd(req), static_cast<unsigned int>(responseFrame.len));

//     //     return ret;
//     // }

//     // Serial.printf("Unknown WebSocket command: %s\n", type);

//    return ESP_OK;

};

esp_err_t webServer::wsConnection(httpd_req_t *req, int fd, bool isAdminRoute) {

   LOG_NETWORK(
        pmg::core::Log::WEBSOCKET,
        "wsConnection %d",
        fd
    );

    auto [it, inserted] =
        _webSockets.try_emplace(fd, _server, fd);

    if (!inserted) {
        return ESP_ERR_INVALID_STATE;
    }

    // LOG_NETWORK(config::Log::WEBSOCKET, "wsConnection %i (Size %zu, Max %lu)", fd, _webSockets.size(), pmgHub::config::maxWebSocket);

    // if (_webSockets.size() >= pmgHub::config::maxWebSocket) return ESP_FAIL;
    
    // if (isAdminRoute) {

    //     LOG_NETWORK(config::Log::WEBSOCKET, "Hello Admin");
    //     auto [it, inserted] = _webSockets.try_emplace(fd, _server, fd);
    //     webSocket& newSocket = it->second;               

    //     token_t token = _webAuth.getSessionToken(req);
    //     device& device = _services.getDevices().registerWebAdmin(token);
    //     device.setMAC(WiFi.macAddress().c_str());
    //     _services.getCSManager().add(newSocket, device);

    // }
    // else {

    //     LOG_NETWORK(config::Log::WEBSOCKET, "Hello Device");

    //     //instanciate and add directly object on the map
    //     auto [it, inserted] = _webSockets.try_emplace(fd, _server, fd);
    //     webSocket& newSocket = it->second;        

    //     device& device = _services.getDevices().registerDevice();
    //     _services.getCSManager().add(newSocket, device);

    // }

    return ESP_OK;

}

void webServer::closeCallback(httpd_handle_t hd, int sockfd) {

    LOG_NETWORK(pmg::core::Log::HTTP, "close callback: sockfd=%d", sockfd);

    if (webServer::_instance != nullptr) {

        webSocket* ws = webServer::_instance->getWebSocket(sockfd);
        if (ws != nullptr) {

            LOG_NETWORK(pmg::core::Log::WEBSOCKET, "close websocket callback: sockfd=%d", sockfd);
            ws->dispatchClose(1006, "socket is closed");
            webServer::_instance->_webSockets.erase(sockfd);

        }

    }

    close(sockfd); // Close the socket to free resources

}