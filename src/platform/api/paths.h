#pragma once
#include <string>

namespace nt {

class IPaths {
public:
    virtual ~IPaths() = default;
    virtual std::string configDir() const = 0;
    virtual std::string defaultDownloadDir() const = 0;
};

}  // namespace nt
