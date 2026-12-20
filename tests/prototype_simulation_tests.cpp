#include "airball/prototype_simulation.hpp"

#include <iostream>

#define CHECK(condition) do { if (!(condition)) { std::cerr << "CHECK failed at line " << __LINE__ << ": " #condition << "\n"; return 1; } } while (false)

int main() {
    airball::PrototypeSimulation simulation;
    auto state = simulation.snapshot();
    CHECK(state.scenario == "calm");
    CHECK(state.entities.size() == 4);
    CHECK(state.drone_scanning);
    CHECK(!state.feed_stale);

    CHECK(simulation.track_contact("Dustin"));
    state = simulation.snapshot();
    CHECK(state.tracking_active);
    CHECK(state.tracking_authorized);
    CHECK(state.tracked_contact == "DUSTIN");
    CHECK(!simulation.track_contact("Unknown"));

    CHECK(simulation.set_scenario("approach"));
    state = simulation.snapshot();
    CHECK(state.alerts.size() == 1);
    CHECK(state.alerts.front().title == "DUSTIN APPROACHING");
    CHECK(state.alerts.front().instruction == "SEEK COVER");
    CHECK(state.alerts.front().range_m > 0.0F);

    const auto before = state.sequence;
    simulation.tick();
    state = simulation.snapshot();
    CHECK(state.sequence == before + 1);
    CHECK(state.entities.size() == 4);

    CHECK(simulation.set_scenario("stale"));
    state = simulation.snapshot();
    CHECK(state.feed_stale);
    CHECK(state.feed_age_ms >= 3000);
    CHECK(state.alerts.empty());
    const auto stale_dustin = state.entities.back().x_m;
    simulation.tick();
    state = simulation.snapshot();
    CHECK(state.entities.back().x_m == stale_dustin);
    CHECK(state.feed_stale);

    CHECK(simulation.set_scenario("clear"));
    state = simulation.snapshot();
    CHECK(state.alerts.empty());
    for (const auto& entity : state.entities) CHECK(entity.label != "DUSTIN");
    CHECK(!state.tracking_active);

    simulation.stop_tracking();
    state = simulation.snapshot();
    CHECK(!state.tracking_active);
    CHECK(!state.tracking_authorized);
    CHECK(!simulation.set_scenario("not-a-scenario"));

    std::cout << "All Airball-Map prototype simulation tests passed.\n";
    return 0;
}
