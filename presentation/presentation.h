#pragma once

#include <memory>
#include <optional>
#include <typeindex>

#include "common/abstractions/graphics_context.h"
#include "presentation_graphics_communication/presentation_graphics_communication.h"

namespace presentation {

class Presentation {
public:
  virtual ~Presentation() = default;

  virtual engine::PresentationGraphicsCommunication&
  getPresentationGraphicsCommunicationLayer() = 0;

  template <typename T>
  const std::optional<T>* registerAction() {
    return reinterpret_cast<const std::optional<T>*>(registerActionImpl(typeid(T)));
  }

  virtual bool pollActionsAndEvents() = 0;

  virtual bool beginFrame() = 0;

  virtual void endFrame() = 0;

protected:
  virtual const void* registerActionImpl(std::type_index index) = 0;
};

}  // namespace presentation
