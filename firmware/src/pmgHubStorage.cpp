#include <pmgHubStorage.hpp>
#include <LittleFS.h>

namespace pmgHub {

    storage::storage() {
        
        _webReady = _webFS.begin(false, "/web", 10, "web");
        if (!_webReady) {
            Serial.println("Failed to mount web filesystem");
        }

        _dataReady = _dataFS.begin(true, "/storage", 10, "storage");
        if (!_dataReady) {
            Serial.println("Failed to mount storage filesystem");
        }

    }

    fs::LittleFSFS& storage::getWebFS() { return _webFS; }
    fs::LittleFSFS& storage::getDataFS() { return _dataFS; } 

    bool storage::isWebReady() const { return _webReady; }
    bool storage::isDataReady() const { return _dataReady; }

}