#include "airball/prototype_simulation.hpp"

#include <iostream>

#define CHECK(condition) do { if (!(condition)) { std::cerr << "CHECK failed at line " << __LINE__ << ": " #condition << "\n"; return 1; } } while (false)

int main() {
    airball::PrototypeSimulation simulation;
    auto state = simulation.snapshot();
    CHECK(state.scenario == "calm");
    CHECK(state.entities.size() == 4);
    CHECK(state.drone_scanning);
    CHECK(!state.drone_source_connected);
    CHECK(!state.feed_stale);

    CHECK(simulation.ingest_drone_telemetry(
        14.0F, -8.0F, 11.5F, 90.0F, 4.5F, 97.0F,
        true, "FIELD GRID SWEEP", "sim-session-a", 1U, 1770000000000ULL));
    state = simulation.snapshot();
    CHECK(state.drone_source_connected);
    CHECK(state.drone_x_m == 14.0F);
    CHECK(state.drone_y_m == -8.0F);
    CHECK(state.drone_altitude_m == 11.5F);
    CHECK(state.drone_heading_deg == 90.0F);
    CHECK(state.drone_speed_mps == 4.5F);
    CHECK(state.drone_battery_pct == 97.0F);
    CHECK(state.drone_mission == "FIELD GRID SWEEP");
    CHECK(state.drone_source_sequence == 1U);
    CHECK(!simulation.ingest_drone_telemetry(
        14.1F, -8.0F, 11.5F, 90.0F, 4.5F, 97.0F,
        true, "FIELD GRID SWEEP", "sim-session-a", 1U, 1770000000001ULL));
    CHECK(!simulation.ingest_drone_telemetry(
        14.1F, -8.0F, 11.5F, 90.0F, 4.5F, 97.0F,
        true, "FIELD GRID SWEEP", "sim-session-a", 3U, 1770000000000ULL));
    CHECK(simulation.ingest_drone_telemetry(
        14.2F, -8.0F, 11.5F, 90.0F, 4.5F, 97.0F,
        true, "FIELD GRID SWEEP", "sim-session-a", 2U, 1770000000002ULL));
    CHECK(simulation.ingest_drone_telemetry(
        14.3F, -8.0F, 11.5F, 90.0F, 4.5F, 97.0F,
        true, "FIELD GRID SWEEP", "sim-session-b", 1U, 1770000000003ULL));
    state = simulation.snapshot();
    CHECK(state.drone_source_sequence == 1U);
    CHECK(!simulation.ingest_drone_telemetry(
        14.0F, -8.0F, 11.5F, 90.0F, 4.5F, 140.0F,
        true, "INVALID BATTERY", "sim-session-b", 2U, 1770000000004ULL));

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
