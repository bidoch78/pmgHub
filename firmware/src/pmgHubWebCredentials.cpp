#include <pmgHubWebCredentials.hpp>
#include <pmgHubStorage.hpp>
#include <ArduinoJson.h>
#include <pmgLog.hpp>

namespace pmgHub {

    JsonDocument webCredentials::readCredentials() {

        if (!_services.getStorage().isDataReady()) return JsonDocument();

        fs::LittleFSFS& fs = _services.getStorage().getDataFS();
        constexpr const char* credentialsPath = "/credentials.json";

        if (!fs.exists(credentialsPath)) {
            //Serial.println("Credentials file not found.");
            return JsonDocument();
        }

        File file = fs.open(credentialsPath, "r");
        if (!file) {
            //Serial.println("Failed to open credentials file for reading.");
            return JsonDocument();
        }

        JsonDocument doc;
        DeserializationError error = deserializeJson(doc, file);
        file.close();

        if (error) {
            //Serial.println("Failed to parse credentials JSON.");
            doc.clear();
        }

        return doc;

    }

    std::string& webCredentials::getEmergencyPassword() { return _emergencyPassword; }

    bool webCredentials::hasCredentials() {
        JsonDocument doc = readCredentials();
        return (doc.is<JsonObject>() && doc.size() > 0);
    }

    void webCredentials::resetCredentials() {
        if (!_services.getStorage().isDataReady()) return;
        _services.getStorage().getDataFS().remove("/credentials.json");
    }

    bool webCredentials::isValidPassword(const std::string& password) {

        Serial.printf("Verifying password: %s\n", password.c_str());

        if (password.empty()) return false;

        if (password == _emergencyPassword) {
            resetCredentials();
            return true;
        }

        Serial.printf("Reading credentials from storage...\n");

        const JsonDocument credentials = readCredentials();

        if (!credentials.is<JsonObjectConst>() || credentials.size() == 0) return false;

        const std::string algorithm = credentials["algorithm"].as<std::string>();

        if (algorithm == "pbkdf2-sha256") {

            const std::string salt = credentials["salt"].as<std::string>();
            const std::string expectedHash = credentials["hash"].as<std::string>();
            const uint32_t iterations = credentials["iterations"].as<uint32_t>();

            std::string computedHash;

            if (salt.empty() || expectedHash.empty() || iterations == 0) return false;

            if (!pmgHub::CryptoManager::hashPassword(password, salt, computedHash, iterations)) return false;

            return (computedHash == expectedHash);

        }
        
        return false;

    }

    bool webCredentials::initializeCredentials(const std::string& password) {
                
        if (password.empty()) return false;
        
        //Test if a file already exists
        constexpr const char* finalPath = "/credentials.json";

        if (!_services.getStorage().isDataReady()) return false;

        if (_services.getStorage().getDataFS().exists(finalPath)) {
            LOG_SYSTEM(pmg::core::Log::STORAGE, "Credentials file already exists.");
            return false;
        }

        if (hasCredentials()) return false;

        std::string salt = pmgHub::CryptoManager::generateSalt();
        if (salt.empty()) return false;

        std::string hash;
        if (!pmgHub::CryptoManager::hashPassword(password, salt, hash, pmgHub::config::PBKDF2_HMAC_SHA256_iterations)) {
            return false;        
        }

        if (hash.empty()) return false;

        storageWriteFile cFile = _services.getStorage().getDataFile(finalPath);    
        
        JsonDocument doc;

        doc["algorithm"] = "pbkdf2-sha256";
        doc["iterations"] = pmgHub::config::PBKDF2_HMAC_SHA256_iterations;
        doc["salt"] = salt;
        doc["hash"] = hash;

        if (!cFile.open()) {
            LOG_SYSTEM(pmg::core::Log::STORAGE, cFile.getError().c_str());
            return false;
        }

        size_t expectedSize = measureJson(doc);
        size_t bytesWritten = serializeJson(doc, cFile.get());
       
        if (bytesWritten != expectedSize) {
            LOG_SYSTEM(pmg::core::Log::STORAGE, "Failed to write credentials.");
            cFile.abort();
            return false;
        }

        if (!cFile.close()) {
            LOG_SYSTEM(pmg::core::Log::STORAGE, cFile.getError().c_str());
            return false;
        }

       return true;

    }

}