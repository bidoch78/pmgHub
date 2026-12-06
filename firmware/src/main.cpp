#include <pmgHubConfig.h>
#include <pmgHubConfigLog.h>

#include <pmgHubStorage.hpp>
#include <pmgHubServices.hpp>
#include <pmgHubWebServer.hpp>
#include <pmgHubSensorsSimulator.hpp>
#include <pmgHubSessionManager.hpp>
#include <pmgHubClientSessionManager.hpp>
#include <pmgHubDevices.hpp>
#include <pmgLog.hpp>

pmgHub::devices myDevices;
pmgHub::sessionManager mySessions(pmgHub::config::sessionTimeoutMs); 
pmgHub::storage myStorage;
pmgHub::sensorsSimulator mySensors;
pmgHub::wsClientSessionManager myCSManager(pmgHub::config::csManager_pingInterval, pmgHub::config::csManager_pongTimeout, 
                                            pmgHub::config::csManager_checkInterval, pmgHub::config::csManager_authenticationTimeout);
pmgHub::services myServices(mySessions, myStorage, mySensors, myCSManager, myDevices);
pmgHub::webServer myWebServer(myServices);

void setup()
{

    pmg::core::webSocketRx::maxPayloadSize = pmgHub::config::webServerMaxBodySize;

    //Initialize log
    Log* cLog = pmg::core::Log::get();
    cLog->enableSubCategory(pmg::core::Log::category::System, pmgHub::config::Log::CONFIG);
    cLog->enableSubCategory(pmg::core::Log::category::System, pmgHub::config::Log::MEMORY);
    cLog->enableSubCategory(pmg::core::Log::category::System, pmgHub::config::Log::STARTUP);
    cLog->enableSubCategory(pmg::core::Log::category::System, pmgHub::config::Log::STORAGE);

    cLog->enableSubCategory(pmg::core::Log::category::Network, pmgHub::config::Log::HTTP);
    cLog->enableSubCategory(pmg::core::Log::category::Network, pmgHub::config::Log::WEBSOCKET);
    cLog->enableSubCategory(pmg::core::Log::category::Network, pmgHub::config::Log::WIFI);
    
    cLog->enableSubCategory(pmg::core::Log::category::Application, pmgHub::config::Log::STDOUTPUT);
    //cLog->enableSubCategory(pmg::core::Log::category::Application, pmgHub::config::Log::SENSORVALUES);

    ////////////////////

    LOG_SYSTEM(pmgHub::config::Log::STARTUP, "WebServer init");
    myWebServer.initialize();

    // Serial.println("pmgHub started");
    // Serial.printf("PSRAM total: %lu", ESP.getPsramSize());
    // Serial.printf("PSRAM free: %lu", ESP.getFreePsram());

    #ifdef CONFIG_HTTPD_WS_SUPPORT
        LOG_SYSTEM(pmgHub::config::Log::STARTUP, "WebSocket support enabled");
    #else 
        LOG_SYSTEM(pmgHub::config::Log::STARTUP, "WebSocket support disabled");
    #endif

}

void loop()
{

    //server routines
    myWebServer.process();

    //read sensors
    mySensors.update();

}