#pragma once

#include <memory>
#include <openxr/openxr.h>
#include <span>

namespace xr::openxr {

class GraphicsContext;

// Describes the chosen graphics API. It exists before the XrInstance and holds no graphics objects:
// it provides the extensions needed to create the XrInstance, and later creates the GraphicsContext
// from that instance.
class GraphicsApi {
public:
  virtual ~GraphicsApi() = default;

  virtual std::span<const char* const> getExtensions() const = 0;

  // The instance must have been created with the extensions returned by getExtensions().
  virtual std::unique_ptr<GraphicsContext> createContext(
      XrInstance instance, XrSystemId systemId) const = 0;
};

}  // namespace xr::openxr
