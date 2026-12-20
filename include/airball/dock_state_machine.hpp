#pragma once
#include "airball/types.hpp"
#include <string>

namespace airball {

class DockStateMachine {
public:
    DockActions update(const DockInputs& inputs);
    DockState state() const noexcept { return state_; }
    const std::string& fault_reason() const noexcept { return fault_reason_; }

private:
    void enter_fault(const std::string& reason);
    bool ground_preconditions_met(const DockInputs& inputs) const noexcept;
    bool launch_preconditions_met(const DockInputs& inputs) const noexcept;

    DockState state_{DockState::Packed};
    std::string fault_reason_;
};

const char* to_string(DockState state) noexcept;

} // namespace airball
