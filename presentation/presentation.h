#pragma once

#include <cstdint>
#include <memory>
#include <optional>
#include <typeindex>

#include "common/abstractions/graphics_context.h"
#include "presentation_graphics_communication/presentation_graphics_communication.h"

namespace presentation {

class Presentation {
public:
  enum State : uint32_t {
    NONE = 0u,
    IDLE = 1u << 0,
    READY = 1u << 1,
    STOPPING = 1u << 2,
    FOCUSED = 1u << 3
  };

  virtual ~Presentation() = default;

  virtual std::unique_ptr<common::GraphicsContext> createGraphicsContext() = 0;

  virtual engine::PresentationGraphicsCommunication&
  getPresentationGraphicsCommunicationLayer() = 0;

  template <typename T>
  const std::optional<T>* registerAction() {
    return reinterpret_cast<const std::optional<T>*>(registerActionImpl(typeid(T)));
  }

  virtual bool pollActionsAndEvents() = 0;

  virtual bool beginFrame() = 0;

  virtual void endFrame() = 0;

  virtual State getState() const noexcept = 0;

protected:
  virtual const void* registerActionImpl(std::type_index index) = 0;
};

}  // namespace presentation
