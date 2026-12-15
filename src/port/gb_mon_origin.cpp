#include "gb_mon_origin.h"

#include <map>
#include <mutex>

namespace Port {
namespace {
std::mutex gMutex;
std::map<std::string, GbMonOrigin>& Origins() {
    static std::map<std::string, GbMonOrigin> origins;
    return origins;
}
} // namespace

void RecordGbMonOrigin(const std::string& key, GbScript script, const std::vector<uint8_t>& nick,
                       const std::vector<uint8_t>& ot) {
    std::lock_guard<std::mutex> lock(gMutex);
    Origins()[key] = GbMonOrigin{script, nick, ot};
}

GbMonOrigin FindGbMonOrigin(const std::string& key) {
    std::lock_guard<std::mutex> lock(gMutex);
    const auto it = Origins().find(key);
    return it == Origins().end() ? GbMonOrigin{} : it->second;
}

void ClearGbMonOrigins() {
    std::lock_guard<std::mutex> lock(gMutex);
    Origins().clear();
}

} // namespace Port
