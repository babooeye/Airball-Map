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
    // An aircraft already reported airborne must block ground deployment.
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
    assert(status_light_for(dock.state()).color == LightColor::Blue);

    auto in = safe_ground();
    in.launch_button_pressed = true;
    dock.update(in);
    assert(dock.state() == DockState::GroundVerification);

    in.launch_button_pressed = false;
    in.level_ok = false;
    auto actions = dock.update(in);
    assert(dock.state() == DockState::GroundVerification);
    assert(actions.panel_command == PanelCommand::None);

    in.level_ok = true;
    actions = dock.update(in);
    assert(dock.state() == DockState::PanelDeployment);
    assert(actions.panel_command == PanelCommand::Open);

    in.panels_open = true;
    in.panels_locked_open = true;
    dock.update(in);
    assert(dock.state() == DockState::AwaitingLaunchReady);
    assert(status_light_for(dock.state()).color == LightColor::Orange);
    assert(status_light_for(dock.state()).mode == LightMode::Flashing);

    in.flight_controller_preflight_ok = false;
    actions = dock.update(in);
    assert(dock.state() == DockState::AwaitingLaunchReady);
    assert(actions.flight_command == FlightCommand::None);

    in.flight_controller_preflight_ok = true;
    actions = dock.update(in);
    assert(dock.state() == DockState::Launching);
    assert(actions.launch_request_issued);

    in.aircraft_airborne = true;
    dock.update(in);
    assert(dock.state() == DockState::ConfirmingClearance);

    in.aircraft_clear_of_dock = true;
    actions = dock.update(in);
    assert(dock.state() == DockState::FoldingPanels);
    assert(actions.panel_command == PanelCommand::Close);

    in.panels_closed = true;
    in.panels_locked_closed = true;
    dock.update(in);
    assert(dock.state() == DockState::WearableValidation);

    in.mapper_healthy = true;
    in.glasses_connected = true;
    in.minimap_streaming = true;
    dock.update(in);
    assert(dock.state() == DockState::WearableReady);
    assert(status_light_for(dock.state()).color == LightColor::Green);
    assert(status_light_for(dock.state()).mode == LightMode::Solid);

    in.minimap_streaming = false;
    actions = dock.update(in);
    assert(dock.state() == DockState::Fault);
    assert(status_light_for(dock.state()).color == LightColor::Red);

    in.aircraft_airborne = false;
    in.reset_button_pressed = true;
    dock.update(in);
    assert(dock.state() == DockState::Packed);

    in.reset_button_pressed = false;
    in.launch_button_pressed = true;
    dock.update(in);
    in.launch_button_pressed = false;
    in.emergency_stop = true;
    actions = dock.update(in);
    assert(dock.state() == DockState::Fault);
    assert(actions.panel_command == PanelCommand::None);
    assert(actions.flight_command == FlightCommand::None);
    assert(actions.stop_panel_motion);

    std::cout << "All Airball-Map tests passed.\n";
    return 0;
}
