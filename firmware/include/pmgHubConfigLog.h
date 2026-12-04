#pragma once

#ifndef LOG_SYSTEM_ENABLED
    #define LOG_SYSTEM_ENABLED 1
#endif

#ifndef LOG_NETWORK_ENABLED
    #define LOG_NETWORK_ENABLED 1
#endif

#ifndef LOG_APPLICATION_ENABLED
    #define LOG_APPLICATION_ENABLED 1
#endif

namespace pmgHub::config::Log {

    #if LOG_SYSTEM_ENABLED
        inline constexpr const char* STARTUP   = "startup";
        inline constexpr const char* MEMORY    = "memory";
        inline constexpr const char* STORAGE   = "storage";
        inline constexpr const char* CONFIG    = "config";
    #endif

    #if LOG_NETWORK_ENABLED
        inline constexpr const char* WIFI         = "wifi";
        inline constexpr const char* HTTP         = "http";
        inline constexpr const char* WEBSOCKET    = "websocket";
    #endif

    #if LOG_APPLICATION_ENABLED
        inline constexpr const char* STDOUTPUT      = "STDOUT";
        inline constexpr const char* SENSORVALUES   = "SENSORVALUES";
    #endif

}