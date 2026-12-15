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

namespace pmg::core::log {

    #if LOG_SYSTEM_ENABLED
        //
    #endif

    #if LOG_NETWORK_ENABLED
        //
    #endif

    #if LOG_APPLICATION_ENABLED
        static inline constexpr const char* PAIRING      = "PAIRING";
    #endif

}