#pragma once

#include <pmgHubConfig.h>
#include <stdint.h>
#include <stddef.h>

namespace pmgHub {

    using token_t = std::string;
    inline bool isTokenEmpty(const token_t& token) { return token.empty(); }
    inline token_t emptyToken() { return {}; }

    class CryptoManager {
        
        public:

            static constexpr size_t UID_SIZE   = 8;
            static constexpr size_t SALT_SIZE  = 16;
            static constexpr size_t HASH_SIZE  = 32;
            static constexpr size_t TOKEN_SIZE = 32;
            static constexpr size_t NONCE_SIZE = 16;

            static bool initializeCrypto();
            static std::string generateSalt();
            static token_t generateToken();
            static std::string generateNonce();
            static std::string generateUID();

            // PBKDF2-HMAC-SHA256
            static bool hashPassword(const std::string& password, const std::string& saltHex, std::string& hashHex, uint32_t iterations = pmgHub::config::PBKDF2_HMAC_SHA256_iterations);
            static bool verifyPassword(const std::string& password, const std::string& saltHex, const std::string& expectedHashHex, uint32_t iterations = pmgHub::config::PBKDF2_HMAC_SHA256_iterations);

            // HMAC-SHA256
            static bool computeHMAC(const std::string& secretHex, const std::string& message, std::string& hmacHex);
            static bool verifyHMAC(const std::string& secretHex, const std::string& message, const std::string& expectedHmacHex);

        private:

            static std::string randomHex(size_t byteCount);
            static std::string toHex(const uint8_t* data, size_t length);
            static bool fromHex(const std::string& hex, uint8_t* output, size_t outputLength);
            static bool constantTimeEqual(const uint8_t* a, const uint8_t* b, size_t length);

    };

}