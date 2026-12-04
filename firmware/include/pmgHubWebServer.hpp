#pragma once

#include <WiFi.h>
#include <pmgHubWebAuth.hpp>
#include <pmgHubWebCredentials.hpp>
#include <pmgHubServices.hpp>
#include <esp_http_server.h>
#include <pmgWebSocket.hpp>
#include <pmgWebSocketTx.hpp>

namespace pmgHub {

    class webServer {

        private:

            static constexpr uint32_t CHECK_WIFI_EVERY = 5000;

            uint32_t _lastWifiCheckStatus = 0;
            bool _firstConnection = true;
            
            static webServer* _instance;

            services& _services;
            httpd_handle_t _server = nullptr;
            webAuth _webAuth;
            webCredentials _webCredentials;

            void onWiFiEvent(WiFiEvent_t event, WiFiEventInfo_t info);

            const char* getContentType(const std::string& path);
            bool isWebFile(const std::string& uri);
            bool returnFile(httpd_req_t* req, const std::string& uri);
            void startHttpServer();

            bool getPostData(httpd_req_t* req, std::string& data);
            esp_err_t webHandler(httpd_req_t *req);
            esp_err_t wsHandler(httpd_req_t *req, bool isAdminRoute);
            esp_err_t wsConnection(httpd_req_t *req, int fd, bool isAdminRoute);

            static esp_err_t httpUriHandler(httpd_req_t* req);
            static esp_err_t webSocketAdminHandler(httpd_req_t* req);
            static esp_err_t webSocketDeviceHandler(httpd_req_t* req);
            static void closeCallback(httpd_handle_t hd, int sockfd);

            webSocket* getWebSocket(int fd);
            std::map<int, webSocket> _webSockets; 

            std::unique_ptr<pmg::core::webSocketTx> _webSocketTx;

        public:

            webServer(services& svc) : _services(svc), _webAuth(svc), _webCredentials(svc) {
                _instance = this;
            };
            
            ~webServer() = default;

            void initialize();
            void process();

    };

}