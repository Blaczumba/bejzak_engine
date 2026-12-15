#pragma once

#include <array>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>

#include "common/abstractions/graphics_context.h"
#include "openxr_wrapper/action/action.h"
#include "openxr_wrapper/action/action_set.h"
#include "openxr_wrapper/core/core.h"
#include "openxr_wrapper/graphics_plugin/graphics_plugin.h"
#include "openxr_wrapper/instance/instance.h"
#include "openxr_wrapper/platform/events_manager.h"
#include "openxr_wrapper/session/session.h"
#include "openxr_wrapper/space/space.h"
#include "openxr_wrapper/swapchain/swapchain.h"
#include "platform/system.h"
#include "presentation/presentation.h"
#include "presentation/layer_composer_xr.h"
#include "presentation_graphics_communication/input_manager.h"
#include "presentation_graphics_communication/presentation_graphics_communication.h"

namespace xrw {

enum class ViewConfigurationType : uint8_t {
  NONE = 0,
  MONO = 1,
  STEREO = 2,
  STEREO_WITH_FOVEATED_INSET = 4,
  MAX_VIEWS = STEREO_WITH_FOVEATED_INSET
};

class PresentationAction {
public:
  struct Context {
    XrSession session = XR_NULL_HANDLE;
    XrSpace space = XR_NULL_HANDLE;
    XrTime predictedDisplayTime;
    bool sessionFocused = false;
  };

  virtual ~PresentationAction() = default;

  virtual void update(const Context& context) = 0;

  virtual const void* getData() const noexcept = 0;
};

class EyeProjection {
  static constexpr uint32_t MAX_VIEWS = static_cast<uint32_t>(ViewConfigurationType::MAX_VIEWS);

public:
  struct View {
    XrPosef pose;
    XrFovf fov;
  };

  struct Data {
    // TODO: Change to std::inplace_vector.
    std::array<View, MAX_VIEWS> views;
    uint32_t viewCount;

    std::span<const View> getViews() const noexcept;
  };

  explicit EyeProjection(XrViewConfigurationType viewConfigType);

  void update(XrSession session, XrSpace space, XrTime predictedDisplayTime);

  const std::optional<Data>& getData() const noexcept;

private:
  const XrViewConfigurationType _viewConfigType;
  const uint32_t _viewCount;
  std::optional<Data> _data;
};

class Presentation final : public presentation::Presentation, public presentation::LayerComposerXr {
  Presentation(const platform::System& system, const Core& core, const Session& session,
               const EventsManager& sessionEventManager,
               std::shared_ptr<engine::PresentationGraphicsCommunication>& communicationLayer,
               std::vector<Swapchain>&& swapchains);

public:
  static std::unique_ptr<Presentation> create(
      const platform::System& system, const Core& core, const Session& session,
      const EventsManager& sessionManager, GraphicsPlugin& graphicsPlugin);

  ~Presentation() = default;

  engine::PresentationGraphicsCommunication& getPresentationGraphicsCommunicationLayer() override;

  bool pollActionsAndEvents() override;

  void beginFrame(presentation::FrameInfo* frameInfo) override;

  void endFrame() override;

  void renderProjectionLayer(std::function<void()> renderingLogic) override;

private:
  // TODO should not be compile time constant.
  static constexpr size_t VIEWS_NUM = 2;

  const void* registerActionImpl(std::type_index index) override;

  using PresentationActionFactory = std::function<std::unique_ptr<PresentationAction>()>;

  template <typename T>
  void addFactory(PresentationActionFactory factory, std::string_view extensionName) {
    assert(!_factories.contains(typeid(T))
           && "The factor has already been added to the xrw::Presentation.");
    assert(!extensionName.empty());
    if (_core.isExtensionEnabled(std::string(extensionName))) {
      _factories.emplace(typeid(T), std::move(factory));
    }
  }

  template <typename T>
  void addFactory(PresentationActionFactory factory) {
    assert(!_factories.contains(typeid(T))
           && "The factor has already been added to the xrw::Presentation.");
    _factories.emplace(typeid(T), std::move(factory));
  }

  void pollActions();

  bool renderProjectionLayer(std::span<XrCompositionLayerProjectionView> projectionLayerViews,
                             XrCompositionLayerProjection& layer);

  std::vector<std::unique_ptr<PresentationAction>> _presentationActions;
  std::unordered_map<std::type_index, PresentationActionFactory> _factories;
  std::unordered_map<std::type_index, const void*> _actionInfos;

  const std::optional<engine::EyeTrackingInfo>* _eyeTrackingInfo = nullptr;

  const platform::System& _system;

  const Core& _core;
  const Session& _session;
  const EventsManager& _sessionEventManager;

  std::shared_ptr<engine::PresentationGraphicsCommunication> _communicationLayer;
  EyeProjection _eyeProjection;
  std::vector<Swapchain> _swapchains;
  std::unique_ptr<Space> _space;
  ActionSet _actionSet;

  struct InputState {
    XrAction quitAction = XR_NULL_HANDLE;
  };

  InputState _input;

  // Transition to new presentation loop.
  struct LayerInfo {
    XrCompositionLayerProjection projectionLayer{XR_TYPE_COMPOSITION_LAYER_PROJECTION};
    // TODO: Change to std::inplace_vector.
    std::array<XrCompositionLayerProjectionView, VIEWS_NUM> layerViews = {
      XrCompositionLayerProjectionView{XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW},
      XrCompositionLayerProjectionView{XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW},
    };
  };
  LayerInfo _layerInfo;
  std::vector<LayerInfo> _layerInfos;
  std::vector<XrCompositionLayerBaseHeader*> _layers;
  XrCompositionLayerBaseHeader* _layer;
  XrTime _predictedDisplayTime;

  bool _graphicsContextCreated = false;
};

}  // namespace xrw
