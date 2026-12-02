// #include <pmgHubConfig.h>
#include <pmgHubWebCredentials.hpp>
// #include <LittleFS.h>
// #include <pmgHubServices.h>
#include <ArduinoJson.h>
// #include <pmgHubCryptoManager.h>

using namespace pmgHub;

JsonDocument webCredentials::readCredentials() {

    if (!_services.getStorage().isDataReady()) return JsonDocument();

    File file = _services.getStorage().getDataFS().open("/credentials.json", "r");
    if (!file) {
        Serial.println("Failed to open credentials file for reading.");
        return JsonDocument();
    }

    JsonDocument doc;
    DeserializationError error = deserializeJson(doc, file);
    file.close();

    if (error) {
        Serial.println("Failed to parse credentials JSON.");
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

    if (password.empty()) return false;

    if (password == _emergencyPassword) {
        resetCredentials();
        return true;
    }

    const JsonDocument credentials = readCredentials();

    if (!credentials.is<JsonObject>() || credentials.size() == 0) return false;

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
