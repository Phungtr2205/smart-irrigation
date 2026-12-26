#pragma once
#include <cstdlib>
#include <string>

const char* const SERVER_HOST = "127.0.0.1";  // this PC only, not reachable from the network
const int SERVER_PORT = 8080;

// The device proves who it is with this key. Set IRRIGATION_KEY before opening the server to a network.
inline std::string deviceKey() {
    const char* key = std::getenv("IRRIGATION_KEY");
    return key && *key ? key : "dev-key";
}
