#include <pmgHubConfig.h>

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

    Serial.begin(115200);

    myWebServer.initialize();

    pmg::core::Log::get()->enableSubCategory(pmg::core::Log::log_category::Application, "test");
    LOG_APPLICATION("test", "pmgHub started");

    // Serial.println("pmgHub started");
    // Serial.printf("PSRAM total: %lu", ESP.getPsramSize());
    // Serial.printf("PSRAM free: %lu", ESP.getFreePsram());
    
}

void loop()
{

    //server routines
    myWebServer.process();

    //read sensors
    mySensors.update();

}