#include "airball/dock_state_machine.hpp"

namespace airball {

void DockStateMachine::enter_fault(const std::string& reason) {
    state_ = DockState::Fault;
    fault_reason_ = reason;
}

bool DockStateMachine::ground_preconditions_met(const DockInputs& in) const noexcept {
    return in.ground_contact && in.stationary && in.level_ok && !in.aircraft_airborne &&
           in.launch_area_clear && in.battery_ok && in.temperature_ok &&
           in.flight_controller_healthy;
}

bool DockStateMachine::launch_preconditions_met(const DockInputs& in) const noexcept {
    return ground_preconditions_met(in) && in.panels_open &&
           in.panels_locked_open && in.flight_controller_preflight_ok;
}

DockActions DockStateMachine::update(const DockInputs& in) {
    DockActions out{};

    if (state_ != DockState::Fault && (in.emergency_stop || in.hardware_fault)) {
        enter_fault(in.emergency_stop ? "Emergency stop asserted" : "Dock hardware fault");
    }

    switch (state_) {
    case DockState::Packed:
        out.status_message = "Packed - waiting for launch button";
        if (in.launch_button_pressed) {
            state_ = DockState::GroundVerification;
            out.status_message = "Verifying ground placement and launch area";
        }
        break;

    case DockState::GroundVerification:
        out.status_message = "Ground verification in progress";
        if (!in.panels_closed || !in.panels_locked_closed) {
            out.status_message = "Launch blocked: panels must be closed and locked";
        } else if (ground_preconditions_met(in)) {
            state_ = DockState::PanelDeployment;
            out.panel_command = PanelCommand::Open;
            out.status_message = "Ground checks passed; opening panels";
        } else {
            out.status_message = "Launch blocked: verify ground, stability, level, clear area, battery, temperature, and flight controller";
        }
        break;

    case DockState::PanelDeployment:
        out.panel_command = PanelCommand::Open;
        out.status_message = "Opening landing panels";
        if (!ground_preconditions_met(in)) {
            enter_fault("Ground safety conditions changed during panel deployment");
        } else if (in.panels_open && in.panels_locked_open) {
            state_ = DockState::AwaitingLaunchReady;
            out.status_message = "Panels open and locked; waiting for autopilot preflight";
        }
        break;

    case DockState::AwaitingLaunchReady:
        out.status_message = in.flight_controller_status;
        if (!ground_preconditions_met(in) || !in.panels_open || !in.panels_locked_open) {
            enter_fault("Launch interlock lost before takeoff request");
        } else if (launch_preconditions_met(in)) {
            state_ = DockState::Launching;
            out.flight_command = FlightCommand::RequestTakeoff;
            out.launch_request_issued = true;
            out.status_message = "Preflight accepted; takeoff request sent to autopilot";
        }
        break;

    case DockState::Launching:
        out.status_message = "Waiting for autopilot-confirmed airborne state";
        if (!in.flight_controller_healthy) {
            enter_fault("Flight controller became unhealthy during launch");
        } else if (in.aircraft_airborne) {
            state_ = DockState::ConfirmingClearance;
            out.status_message = "Aircraft airborne; verifying clearance from dock";
        }
        break;

    case DockState::ConfirmingClearance:
        out.status_message = "Confirming aircraft is clear before closing panels";
        if (!in.aircraft_airborne) {
            enter_fault("Aircraft is not confirmed airborne; panel closure inhibited");
        } else if (in.aircraft_clear_of_dock) {
            state_ = DockState::FoldingPanels;
            out.panel_command = PanelCommand::Close;
            out.status_message = "Aircraft clear; closing and locking panels";
        }
        break;

    case DockState::FoldingPanels:
        out.panel_command = PanelCommand::Close;
        out.status_message = "Closing panels after aircraft clearance";
        if (!in.aircraft_airborne || !in.aircraft_clear_of_dock) {
            enter_fault("Aircraft clearance lost; panel closure stopped");
        } else if (in.panels_closed && in.panels_locked_closed) {
            state_ = DockState::WearableValidation;
            out.status_message = "Panels secured; validating mapper and glasses link";
        }
        break;

    case DockState::WearableValidation:
        out.status_message = "Checking mapping pipeline and AR glasses connection";
        if (!in.aircraft_airborne || !in.aircraft_clear_of_dock ||
            !in.panels_closed || !in.panels_locked_closed ||
            !in.flight_controller_healthy) {
            enter_fault("Wearable safety interlock lost");
        } else if (in.mapper_healthy && in.glasses_connected && in.minimap_streaming) {
            state_ = DockState::WearableReady;
            out.status_message = "Ready to wear: mapper healthy and minimap streaming to glasses";
        } else if (!in.mapper_healthy) {
            out.status_message = "Waiting for mapper and sensor pipeline";
        } else if (!in.glasses_connected) {
            out.status_message = "Waiting for AR glasses connection";
        } else {
            out.status_message = "Waiting for first successful minimap frame";
        }
        break;

    case DockState::WearableReady:
        out.status_message = "Ready to wear and use AR minimap";
        if (!in.aircraft_airborne || !in.aircraft_clear_of_dock ||
            !in.panels_closed || !in.panels_locked_closed ||
            !in.flight_controller_healthy || !in.mapper_healthy ||
            !in.glasses_connected || !in.minimap_streaming) {
            enter_fault("A required wearable-mode subsystem became unavailable");
        }
        break;

    case DockState::Fault:
        out.status_message = fault_reason_;
        if (in.reset_button_pressed && in.ground_contact && in.stationary &&
            !in.aircraft_airborne && in.panels_closed && in.panels_locked_closed &&
            !in.emergency_stop && !in.hardware_fault) {
            fault_reason_.clear();
            state_ = DockState::Packed;
            out.status_message = "Fault reset; dock returned to packed state";
        }
        break;
    }

    if (state_ == DockState::Fault) {
        out.panel_command = PanelCommand::None;
        out.flight_command = FlightCommand::None;
        out.launch_request_issued = false;
        out.stop_panel_motion = true;
        out.status_message = fault_reason_;
    }
    return out;
}

const char* to_string(DockState state) noexcept {
    switch (state) {
    case DockState::Packed: return "PACKED";
    case DockState::GroundVerification: return "GROUND_VERIFICATION";
    case DockState::PanelDeployment: return "PANEL_DEPLOYMENT";
    case DockState::AwaitingLaunchReady: return "AWAITING_LAUNCH_READY";
    case DockState::Launching: return "LAUNCHING";
    case DockState::ConfirmingClearance: return "CONFIRMING_CLEARANCE";
    case DockState::FoldingPanels: return "FOLDING_PANELS";
    case DockState::WearableValidation: return "WEARABLE_VALIDATION";
    case DockState::WearableReady: return "WEARABLE_READY";
    case DockState::Fault: return "FAULT";
    }
    return "UNKNOWN";
}

} // namespace airball
