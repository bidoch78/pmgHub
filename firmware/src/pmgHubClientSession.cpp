#include <pmgHubClientSession.hpp>

namespace pmgHub {

    device& wsClientSession::getDevice() { return _device; }
    webSocket& wsClientSession::getWebSocket() { return _ws; }

}