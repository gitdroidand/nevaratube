#include <cstdlib>
#include <memory>
#include <string>

#include "platform/api/platform.h"

namespace nt::platform {
namespace {

class LinuxPaths final : public IPaths {
public:
    std::string configDir() const override {
        if (const char* x = std::getenv("XDG_CONFIG_HOME"); x && *x)
            return std::string(x) + "/nevaratube";
        return home() + "/.config/nevaratube";
    }
    std::string defaultDownloadDir() const override {
        if (const char* x = std::getenv("XDG_DOWNLOAD_DIR"); x && *x)
            return std::string(x) + "/Nevara";
        return home() + "/Downloads/Nevara";
    }

private:
    static std::string home() {
        const char* h = std::getenv("HOME");
        return h ? h : ".";
    }
};

}  // namespace

std::unique_ptr<IPaths> createPaths() { return std::make_unique<LinuxPaths>(); }

}  // namespace nt::platform
