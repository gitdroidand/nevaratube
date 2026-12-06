#include <cstdlib>
#include <memory>
#include <string>

#include "platform/api/platform.h"

namespace nt::platform {
namespace {

class WindowsPaths final : public IPaths {
public:
    std::string configDir() const override {
        const char* appData = std::getenv("APPDATA");
        return std::string(appData ? appData : ".") + "/NevaraTube";
    }
    std::string defaultDownloadDir() const override {
        const char* profile = std::getenv("USERPROFILE");
        return std::string(profile ? profile : ".") + "/Downloads/Nevara";
    }
};

}  // namespace

std::unique_ptr<IPaths> createPaths() { return std::make_unique<WindowsPaths>(); }

}  // namespace nt::platform
