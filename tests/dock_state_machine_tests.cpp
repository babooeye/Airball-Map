#include "airball/dock_state_machine.hpp"
#include "airball/status_lights.hpp"
#include <iostream>
using namespace airball;

#define CHECK(condition) do { if (!(condition)) { std::cerr << "CHECK failed at line " << __LINE__ << ": " #condition << "\\n"; return 1; } } while (false)

static DockInputs safe_ground() {
    DockInputs in;
    in.ground_contact = true;
    in.stationary = true;
    in.level_ok = true;
    in.launch_area_clear = true;
    in.battery_ok = true;
    in.temperature_ok = true;
    in.panels_closed = true;
    in.panels_locked_closed = true;
    in.flight_controller_healthy = true;
    in.flight_controller_preflight_ok = true;
    return in;
}

int main() {
    CHECK(backpack_light_for(BackpackLightState::SystemsOnline).color == LightColor::Green);
    CHECK(backpack_light_for(BackpackLightState::SystemsOnline).mode == LightMode::Solid);
    CHECK(backpack_light_for(BackpackLightState::LaunchPrimed).color == LightColor::Orange);
    CHECK(backpack_light_for(BackpackLightState::LaunchPrimed).mode == LightMode::Solid);
    CHECK(backpack_light_for(BackpackLightState::LandingPrimed).color == LightColor::Orange);
    CHECK(backpack_light_for(BackpackLightState::LandingPrimed).mode == LightMode::Solid);
    CHECK(backpack_light_for(BackpackLightState::Launching).mode == LightMode::Flashing);
    CHECK(backpack_light_for(BackpackLightState::Landing).mode == LightMode::Flashing);
    CHECK(backpack_light_for(BackpackLightState::WornStealth).color == LightColor::Off);
    CHECK(backpack_light_for(BackpackLightState::PoweredOff).color == LightColor::Off);
    CHECK(backpack_light_for(BackpackLightState::Fault).color == LightColor::Red);

    DockStateMachine airborne_guard;
    auto airborne_inputs = safe_ground();
    airborne_inputs.launch_button_pressed = true;
    airborne_inputs.aircraft_airborne = true;
    airborne_guard.update(airborne_inputs);
    auto guarded_actions = airborne_guard.update(airborne_inputs);
    CHECK(airborne_guard.state() == DockState::GroundVerification);
    CHECK(guarded_actions.panel_command == PanelCommand::None);
    CHECK(guarded_actions.flight_command == FlightCommand::None);

    DockStateMachine dock;
    CHECK(dock.state() == DockState::Packed);
    CHECK(status_light_for(dock.state()).color == LightColor::Blue);

    auto in = safe_ground();
    in.launch_button_pressed = true;
    dock.update(in);
    CHECK(dock.state() == DockState::GroundVerification);

    in.launch_button_pressed = false;
    in.level_ok = false;
    auto actions = dock.update(in);
    CHECK(dock.state() == DockState::GroundVerification);
    CHECK(actions.panel_command == PanelCommand::None);

    in.level_ok = true;
    actions = dock.update(in);
    CHECK(dock.state() == DockState::PanelDeployment);
    CHECK(actions.panel_command == PanelCommand::Open);

    in.panels_open = true;
    in.panels_locked_open = true;
    dock.update(in);
    CHECK(dock.state() == DockState::AwaitingLaunchReady);
    CHECK(status_light_for(dock.state()).color == LightColor::Orange);
    CHECK(status_light_for(dock.state()).mode == LightMode::Flashing);

    in.flight_controller_preflight_ok = false;
    actions = dock.update(in);
    CHECK(dock.state() == DockState::AwaitingLaunchReady);
    CHECK(actions.flight_command == FlightCommand::None);

    in.flight_controller_preflight_ok = true;
    actions = dock.update(in);
    CHECK(dock.state() == DockState::Launching);
    CHECK(actions.launch_request_issued);

    in.aircraft_airborne = true;
    dock.update(in);
    CHECK(dock.state() == DockState::ConfirmingClearance);

    in.aircraft_clear_of_dock = true;
    actions = dock.update(in);
    CHECK(dock.state() == DockState::FoldingPanels);
    CHECK(actions.panel_command == PanelCommand::Close);

    in.panels_closed = true;
    in.panels_locked_closed = true;
    dock.update(in);
    CHECK(dock.state() == DockState::WearableValidation);

    in.mapper_healthy = true;
    in.glasses_connected = true;
    in.minimap_streaming = true;
    dock.update(in);
    CHECK(dock.state() == DockState::WearableReady);
    CHECK(status_light_for(dock.state()).color == LightColor::Green);
    CHECK(status_light_for(dock.state()).mode == LightMode::Solid);

    in.minimap_streaming = false;
    actions = dock.update(in);
    CHECK(dock.state() == DockState::Fault);
    CHECK(status_light_for(dock.state()).color == LightColor::Red);

    in.aircraft_airborne = false;
    in.reset_button_pressed = true;
    dock.update(in);
    CHECK(dock.state() == DockState::Packed);

    in.reset_button_pressed = false;
    in.launch_button_pressed = true;
    dock.update(in);
    in.launch_button_pressed = false;
    in.emergency_stop = true;
    actions = dock.update(in);
    CHECK(dock.state() == DockState::Fault);
    CHECK(actions.panel_command == PanelCommand::None);
    CHECK(actions.flight_command == FlightCommand::None);
    CHECK(actions.stop_panel_motion);

    std::cout << "All Airball-Map tests passed.\\n";
    return 0;
}
