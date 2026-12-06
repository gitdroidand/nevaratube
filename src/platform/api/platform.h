#pragma once
#include <memory>

#include "platform/api/paths.h"
#include "platform/api/process.h"
#include "platform/api/services.h"

namespace nt::platform {

// Implemented per OS in platform/impl/<os>/. Only this header is visible to core and app.
std::unique_ptr<IProcess> createProcess();
std::unique_ptr<IPaths> createPaths();
std::unique_ptr<IPlatformServices> createServices();

}  // namespace nt::platform
