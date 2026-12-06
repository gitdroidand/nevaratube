#pragma once
#include <string>

namespace nt {

// OS-level integration that is not process or path handling.
class IPlatformServices {
public:
    virtual ~IPlatformServices() = default;
    virtual bool isMobile() const = 0;
    virtual bool needsStoragePermission() const = 0;
    virtual bool hasStoragePermission() const = 0;
    virtual void requestStoragePermission() = 0;
    // Keeps the app alive in the background while downloads run (Android foreground service).
    virtual void setBackgroundActive(bool active, const std::string& text) = 0;
};

}  // namespace nt
