#include "airball/status_lights.hpp"

namespace airball {

LightPattern status_light_for(DockState state) noexcept {
    switch (state) {
    case DockState::Packed:
    case DockState::GroundVerification:
        return {LightColor::Blue, LightMode::Solid};

    case DockState::PanelDeployment:
    case DockState::AwaitingLaunchReady:
    case DockState::Launching:
    case DockState::ConfirmingClearance:
    case DockState::FoldingPanels:
    case DockState::WearableValidation:
        return {LightColor::Orange, LightMode::Flashing};

    case DockState::WearableReady:
        return {LightColor::Green, LightMode::Solid};

    case DockState::Fault:
        return {LightColor::Red, LightMode::Flashing};
    }
    return {LightColor::Red, LightMode::Flashing};
}

} // namespace airball
