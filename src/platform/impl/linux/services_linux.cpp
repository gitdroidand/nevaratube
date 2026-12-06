#include <memory>
#include <string>

#include "platform/api/platform.h"

namespace nt::platform {
namespace {

class DesktopServices final : public IPlatformServices {
public:
    bool isMobile() const override { return false; }
    bool needsStoragePermission() const override { return false; }
    bool hasStoragePermission() const override { return true; }
    void requestStoragePermission() override {}
    void setBackgroundActive(bool, const std::string&) override {}
};

}  // namespace

std::unique_ptr<IPlatformServices> createServices() { return std::make_unique<DesktopServices>(); }

}  // namespace nt::platform
