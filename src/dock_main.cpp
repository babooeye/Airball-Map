#include "airball/dock_state_machine.hpp"
#include "airball/status_lights.hpp"
#include <iostream>

int main() {
    airball::DockStateMachine controller;
    const auto initial = controller.state();
    const auto led = airball::status_light_for(initial);

    std::cout << "Airball-Map | Backpack Dock Computer\n"
              << "State: " << airball::to_string(initial) << "\n"
              << "LED: BLUE (standby)\n"
              << "Screen: READY / waiting for operator button\n"
              << "Hardware adapters are not connected in this development build.\n";
    (void)led;
    return 0;
}
