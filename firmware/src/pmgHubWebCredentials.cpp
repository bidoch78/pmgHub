// #include <pmgHubConfig.h>
#include <pmgHubWebCredentials.hpp>
// #include <LittleFS.h>
// #include <pmgHubServices.h>
#include <ArduinoJson.h>
// #include <pmgHubCryptoManager.h>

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

        //Serial.printf("Credentials read: %s\n", credentials.as<std::string>().c_str());

        if (!credentials.is<JsonObjectConst>() || credentials.size() == 0) return false;

        const std::string algorithm = credentials["algorithm"].as<std::string>();

        //Serial.printf("Verifying password using algorithm: %s\n", algorithm.c_str());

        if (algorithm == "pbkdf2-sha256") {
                        
            //Serial.println("Verifying password using PBKDF2-HMAC-SHA256...");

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
        if (hasCredentials()) return false;
        if (!_services.getStorage().isDataReady()) return false;

        fs::LittleFSFS& fs = _services.getStorage().getDataFS();

        constexpr const char* tempPath = "/credentials.tmp";
        constexpr const char* finalPath = "/credentials.json";    

        // Prevent overwriting existing credentials
        if (fs.exists(finalPath)) {
            fs.remove(tempPath);
            return false;
        }

        // Save credentials
        std::string salt = pmgHub::CryptoManager::generateSalt();
        if (salt.empty()) return false;

        std::string hash;
        if (!pmgHub::CryptoManager::hashPassword(password, salt, hash, pmgHub::config::PBKDF2_HMAC_SHA256_iterations)) {
            Serial.println("Failed to hash password.");
            return false;        
        }

        if (hash.empty()) return false;

        JsonDocument doc;

        doc["algorithm"] = "pbkdf2-sha256";
        doc["iterations"] = pmgHub::config::PBKDF2_HMAC_SHA256_iterations;
        doc["salt"] = salt;
        doc["hash"] = hash;

        File file = fs.open(tempPath, "w");
        if (!file) {
            Serial.println("Failed to open credentials file for writing.");
            return false;
        }

        size_t expectedSize = measureJson(doc);
        size_t bytesWritten = serializeJson(doc, file);
        file.flush();
        file.close();

        if (bytesWritten != expectedSize) {
            Serial.println("Failed to write credentials.");
            fs.remove(tempPath);
            return false;
        }

        if (!fs.rename(tempPath, finalPath)) {
            Serial.println("Failed to rename credentials file.");
            fs.remove(tempPath);
            return false;
        }

        Serial.println("Credentials initialized successfully.");
        return true;

    }

}