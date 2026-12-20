#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace airball {

enum class DockState {
    Packed, GroundVerification, PanelDeployment, AwaitingLaunchReady,
    Launching, ConfirmingClearance, FoldingPanels, WearableValidation,
    WearableReady, Fault
};

enum class PanelCommand { None, Open, Close };
enum class FlightCommand { None, RequestTakeoff };
enum class LightColor { Blue, Orange, Green, Red, Off };
enum class LightMode { Solid, Flashing };

// Backpack underglow is an external status indicator, not a safety interlock.
enum class BackpackLightState {
    SystemsOnline,
    LaunchPrimed,
    LandingPrimed,
    Launching,
    Landing,
    WornStealth,
    PoweredOff,
    Fault
};

struct DockInputs {
    bool launch_button_pressed{false};
    bool reset_button_pressed{false};
    bool emergency_stop{false};
    bool hardware_fault{false};

    bool ground_contact{false};
    bool stationary{false};
    bool level_ok{false};
    bool launch_area_clear{false};
    bool battery_ok{false};
    bool temperature_ok{false};

    bool panels_closed{false};
    bool panels_locked_closed{false};
    bool panels_open{false};
    bool panels_locked_open{false};

    bool flight_controller_healthy{false};
    bool flight_controller_preflight_ok{false};
    bool aircraft_airborne{false};
    bool aircraft_clear_of_dock{false};

    bool mapper_healthy{false};
    bool glasses_connected{false};
    bool minimap_streaming{false};

    std::string flight_controller_status{"Flight controller not ready"};
};

struct DockActions {
    PanelCommand panel_command{PanelCommand::None};
    FlightCommand flight_command{FlightCommand::None};
    bool launch_request_issued{false};
    bool stop_panel_motion{false};
    std::string status_message;
};

struct LightPattern {
    LightColor color{LightColor::Blue};
    LightMode mode{LightMode::Solid};
};

struct MapPoint {
    std::uint64_t track_id{0};
    float x_m{0.0F};
    float y_m{0.0F};
    float z_m{0.0F};
    float confidence{0.0F};
    std::string label;
};

struct MinimapFrame {
    std::uint64_t sequence{0};
    std::uint64_t timestamp_ms{0};
    std::string coordinate_frame{"local"};
    std::vector<MapPoint> points;
};

} // namespace airball
