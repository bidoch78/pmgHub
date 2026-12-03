
#include <pmgHubCryptoManager.hpp>

#include <esp_random.h>
#include <mbedtls/md.h>
#include <mbedtls/pkcs5.h>
#include <mbedtls/platform_util.h>

namespace pmgHub {

    // =====================================================
    // Convert binary -> hexal
    // =====================================================

    std::string CryptoManager::toHex(const uint8_t* data, size_t length) {
        
        static constexpr char HEX_DIGITS[] = "0123456789abcdef";

        std::string result(length * 2, '\0');

        for (size_t i = 0; i < length; ++i) {
            result[i * 2]     = HEX_DIGITS[data[i] >> 4];
            result[i * 2 + 1] = HEX_DIGITS[data[i] & 0x0F];
        }

        return result;

    }

    // =====================================================
    // Convert hexa -> binary
    // =====================================================

    bool CryptoManager::fromHex(const std::string& hex, uint8_t* output, size_t outputLength) {

        if (hex.length() != outputLength * 2) return false;
        if (outputLength > 0 && output == nullptr) return false;

        auto hexValue = [](char c) -> int {
            if (c >= '0' && c <= '9')
                return c - '0';

            if (c >= 'a' && c <= 'f')
                return c - 'a' + 10;

            if (c >= 'A' && c <= 'F')
                return c - 'A' + 10;

            return -1;
        };

        for (size_t i = 0; i < outputLength; ++i) {

            int high = hexValue(hex[i * 2]);
            int low  = hexValue(hex[i * 2 + 1]);

            if (high < 0 || low < 0) {
                return false;
            }

            output[i] = static_cast<uint8_t>(
                (high << 4) | low
            );

        }

        return true;

    }

    // =====================================================
    // Comparaison en temps constant
    // =====================================================

    bool CryptoManager::constantTimeEqual(const uint8_t* a, const uint8_t* b, size_t length) {
        
        uint8_t difference = 0;

        for (size_t i = 0; i < length; ++i) {
            difference |= a[i] ^ b[i];
        }

        return difference == 0;

    }

    // =====================================================
    // Generate Random Hexadecimal Values
    // =====================================================

    std::string CryptoManager::randomHex(size_t byteCount) {

        if (byteCount == 0 || byteCount > TOKEN_SIZE) return {};

        uint8_t buffer[TOKEN_SIZE] = {};

        esp_fill_random(buffer, byteCount);

        std::string result = toHex(buffer, byteCount);

        mbedtls_platform_zeroize(buffer, sizeof(buffer));

        return result;

    }

    std::string CryptoManager::generateSalt() { return randomHex(SALT_SIZE); }

    token_t CryptoManager::generateToken() { return randomHex(TOKEN_SIZE); }

    std::string CryptoManager::generateNonce() { return randomHex(NONCE_SIZE); }

    std::string CryptoManager::generateUID() { return randomHex(UID_SIZE); }

    // =====================================================
    // Hash Password with PBKDF2-HMAC-SHA256
    // =====================================================

    bool CryptoManager::hashPassword(const std::string& password, const std::string& saltHex, std::string& hashHex, uint32_t iterations) {

        hashHex.clear();

        if (password.empty() || iterations == 0) return false;

        uint8_t salt[SALT_SIZE] = {};
        uint8_t hash[HASH_SIZE] = {};

        if (!fromHex(saltHex, salt, sizeof(salt))) {
            mbedtls_platform_zeroize(salt, sizeof(salt));
            return false;
        }

        const int result = mbedtls_pkcs5_pbkdf2_hmac_ext(
            MBEDTLS_MD_SHA256,
            reinterpret_cast<const unsigned char*>(password.data()),
            password.size(),
            salt,
            sizeof(salt),
            iterations,
            sizeof(hash),
            hash
        );

        mbedtls_platform_zeroize(salt, sizeof(salt));

        if (result != 0) {
            mbedtls_platform_zeroize(hash, sizeof(hash));
            return false;
        }

        hashHex = toHex(hash, sizeof(hash));

        mbedtls_platform_zeroize(hash, sizeof(hash));

        if (hashHex.size() != HASH_SIZE * 2) {
            hashHex.clear();
            return false;
        }

        return true;

    }

    // =====================================================
    // Verify Password with PBKDF2-HMAC-SHA256
    // =====================================================

    bool CryptoManager::verifyPassword(const std::string& password, const std::string& saltHex, const std::string& expectedHashHex, uint32_t iterations) {
        
        uint8_t expected[HASH_SIZE] = {};

        if (!fromHex(expectedHashHex, expected, sizeof(expected))) return false;

        std::string calculatedHex;

        if (!hashPassword(password, saltHex, calculatedHex, iterations)) {
            mbedtls_platform_zeroize(expected, sizeof(expected));
            return false;
        }

        uint8_t calculated[HASH_SIZE] = {};

        if (!fromHex(calculatedHex, calculated, sizeof(calculated))) {
            mbedtls_platform_zeroize(expected, sizeof(expected));
            return false;
        }

        bool valid = constantTimeEqual(expected, calculated, HASH_SIZE);

        mbedtls_platform_zeroize(expected, sizeof(expected));

        mbedtls_platform_zeroize(calculated, sizeof(calculated));

        return valid;

    }

    // =====================================================
    // HMAC-SHA256
    // =====================================================

    bool CryptoManager::computeHMAC(const std::string& secretHex, const std::string& message, std::string& hmacHex) {
        
        hmacHex.clear();

        uint8_t secret[TOKEN_SIZE] = {};
        uint8_t digest[HASH_SIZE] = {};

        if (!fromHex(secretHex, secret, sizeof(secret))) {
            mbedtls_platform_zeroize(secret, sizeof(secret));
            return false;
        }

        const mbedtls_md_info_t* md = mbedtls_md_info_from_type(MBEDTLS_MD_SHA256);

        if (md == nullptr) {
            mbedtls_platform_zeroize(secret, sizeof(secret));
            return false;
        }

        const int result = mbedtls_md_hmac(md, secret, sizeof(secret), reinterpret_cast<const unsigned char*>(message.data()), message.size(), digest);

        mbedtls_platform_zeroize(secret, sizeof(secret));

        if (result != 0) {
            mbedtls_platform_zeroize(digest, sizeof(digest));
            return false;
        }

        hmacHex = toHex(digest, sizeof(digest));

        mbedtls_platform_zeroize(digest, sizeof(digest));

        return hmacHex.size() == HASH_SIZE * 2;

    }

    // =====================================================
    // VERIFY HMAC-SHA256
    // =====================================================

    bool CryptoManager::verifyHMAC(const std::string& secretHex, const std::string& message, const std::string& expectedHmacHex) {
        
        uint8_t expected[HASH_SIZE] = {};

        if (!fromHex(expectedHmacHex, expected, sizeof(expected))) {
            mbedtls_platform_zeroize(expected, sizeof(expected));
            return false;
        }

        std::string calculatedHex;

        if (!computeHMAC(secretHex, message, calculatedHex)) {
            mbedtls_platform_zeroize(expected, sizeof(expected));
            return false;
        }

        uint8_t calculated[HASH_SIZE] = {};

        if (!fromHex(calculatedHex, calculated, sizeof(calculated))) {
            mbedtls_platform_zeroize(expected, sizeof(expected));
            mbedtls_platform_zeroize(calculated, sizeof(calculated));

            if (!calculatedHex.empty())
                mbedtls_platform_zeroize(
                    calculatedHex.data(),
                    calculatedHex.size()
                );

            return false;
        }

        const bool valid = constantTimeEqual(expected, calculated, HASH_SIZE);

        mbedtls_platform_zeroize(expected, sizeof(expected));
        mbedtls_platform_zeroize(calculated, sizeof(calculated));

        if (!calculatedHex.empty()) mbedtls_platform_zeroize(calculatedHex.data(), calculatedHex.size());

        return valid;

    }

}