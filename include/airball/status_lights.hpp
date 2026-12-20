#pragma once
#include "airball/types.hpp"

namespace airball {

// Legacy dock-state preview mapping. Physical backpack firmware should use
// backpack_light_for() with explicitly derived, validated subsystem state.
LightPattern status_light_for(DockState state) noexcept;

// Airball backpack underglow specification:
// green = systems online; solid orange = launch/landing primed;
// flashing orange = launch/landing in progress; off = worn stealth/power off.
// Fault details are reported in the HUD/diagnostics, not by inventing another light color.
LightPattern backpack_light_for(BackpackLightState state) noexcept;

} // namespace airball
