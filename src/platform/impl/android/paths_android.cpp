#include <cstdlib>
#include <memory>
#include <string>

#include "platform/api/platform.h"

namespace nt::platform {
namespace {

class AndroidPaths final : public IPaths {
public:
    std::string configDir() const override {
        const char* h = std::getenv("HOME");
        return h ? h : "/data/local/tmp";
    }
    // Requires All-files access (MANAGE_EXTERNAL_STORAGE), requested by the Kotlin layer.
    std::string defaultDownloadDir() const override { return "/storage/emulated/0/Download/Nevara"; }
};

}  // namespace

std::unique_ptr<IPaths> createPaths() { return std::make_unique<AndroidPaths>(); }

}  // namespace nt::platform
