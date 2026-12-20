#include "airball/prototype_simulation.hpp"

#include <algorithm>
#include <chrono>
#include <cctype>
#include <cmath>
#include <limits>
#include <utility>

namespace airball {
namespace {
std::uint64_t now_ms() {
    using namespace std::chrono;
    return static_cast<std::uint64_t>(
        duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count());
}

float distance_m(float x, float y) {
    return std::sqrt(x * x + y * y);
}

float bearing_deg(float x, float y) {
    constexpr float rad_to_deg = 57.29577951308232F;
    float bearing = std::atan2(x, y) * rad_to_deg; // 0=N, 90=E.
    if (bearing < 0.0F) bearing += 360.0F;
    return bearing;
}
} // namespace

PrototypeSimulation::PrototypeSimulation(std::string scenario) {
    state_.timestamp_ms = now_ms();
    reset_entities_locked();
    if (scenario != "calm") {
        (void)set_scenario(scenario);
    }
}

void PrototypeSimulation::reset_entities_locked() {
    state_.entities.clear();
    state_.entities.push_back({
        "car-01", "vehicle", "CAR", -8.0F, 10.0F, 0.0F, 0.0F, 0.96F, false, false
    });
    state_.entities.push_back({
        "duck-01", "animal", "DUCK", -9.0F, -3.0F, 0.05F, 0.02F, 0.91F, false, false
    });
    state_.entities.push_back({
        "jerry-demo", "person", "JERRY", 3.0F, -9.0F, 0.0F, 0.0F, 0.98F, true, true
    });
    state_.entities.push_back({
        "dustin-demo", "person", "DUSTIN", 17.0F, -4.0F, 0.0F, 0.0F, 0.97F, true, true
    });
}

void PrototypeSimulation::update_alerts_locked() {
    state_.alerts.clear();
    if (state_.feed_stale || state_.scenario != "approach") return;

    const auto it = std::find_if(state_.entities.begin(), state_.entities.end(),
        [](const PrototypeEntity& entity) {
            return entity.id == "dustin-demo" && entity.consented_demo_contact;
        });
    if (it == state_.entities.end()) return;

    const float range = distance_m(it->x_m, it->y_m);
    if (range <= 0.01F) return;
    const float radial_speed = (it->x_m * it->vx_mps + it->y_m * it->vy_mps) / range;
    if (range < 30.0F && radial_speed < -0.05F) {
        state_.alerts.push_back({
            "demo-approach-01", "warning", "DUSTIN APPROACHING",
            "SEEK COVER", bearing_deg(it->x_m, it->y_m), range, it->confidence
        });
    }
}

void PrototypeSimulation::update_drone_link_locked() {
    if (!external_drone_feed_seen_) {
        state_.drone_source_connected = false;
        state_.drone_feed_age_ms = 0;
        return;
    }
    const auto now = now_ms();
    state_.drone_feed_age_ms = now >= drone_last_received_ms_
        ? now - drone_last_received_ms_ : 0;
    state_.drone_source_connected = state_.drone_feed_age_ms <= 1500U;
    if (!state_.drone_source_connected) state_.drone_scanning = false;
}

bool PrototypeSimulation::ingest_drone_telemetry(
    float x_m, float y_m, float altitude_m, float heading_deg,
    float speed_mps, float battery_pct, bool scanning,
    const std::string& mission, const std::string& source_session,
    std::uint64_t source_sequence, std::uint64_t source_timestamp_ms) {
    const auto finite = [](float value) { return std::isfinite(value); };
    if (!finite(x_m) || !finite(y_m) || !finite(altitude_m) ||
        !finite(heading_deg) || !finite(speed_mps) || !finite(battery_pct) ||
        std::fabs(x_m) > 100.0F || std::fabs(y_m) > 100.0F ||
        altitude_m < 0.0F || altitude_m > 120.0F ||
        heading_deg < 0.0F || heading_deg >= 360.0F ||
        speed_mps < 0.0F || speed_mps > 25.0F ||
        battery_pct < 0.0F || battery_pct > 100.0F ||
        mission.empty() || mission.size() > 48 || source_session.empty() ||
        source_session.size() > 64 || source_sequence == 0 || source_timestamp_ms == 0 ||
        !std::all_of(source_session.begin(), source_session.end(), [](unsigned char ch) {
            return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
                   (ch >= '0' && ch <= '9') || ch == '-' || ch == '_';
        })) {
        return false;
    }

    std::lock_guard lock(mutex_);
    // A new simulator process gets a new session ID and may start its sequence at 1.
    // Within a session, duplicate and out-of-order packets are rejected.
    if (source_timestamp_ms <= drone_source_timestamp_ms_) return false;
    if (source_session == drone_source_session_ &&
        source_sequence <= drone_source_sequence_) return false;
    if (source_session != drone_source_session_) {
        drone_source_session_ = source_session;
        drone_source_sequence_ = 0;
    }
    drone_source_sequence_ = source_sequence;
    drone_source_timestamp_ms_ = source_timestamp_ms;
    state_.drone_source_sequence = source_sequence;
    state_.drone_x_m = x_m;
    state_.drone_y_m = y_m;
    state_.drone_altitude_m = altitude_m;
    state_.drone_heading_deg = heading_deg;
    state_.drone_speed_mps = speed_mps;
    state_.drone_battery_pct = battery_pct;
    state_.drone_scanning = scanning;
    state_.drone_mission = mission;
    drone_last_received_ms_ = now_ms();
    external_drone_feed_seen_ = true;
    update_drone_link_locked();
    return true;
}

void PrototypeSimulation::tick() {
    std::lock_guard lock(mutex_);
    constexpr float dt = 0.10F; // 10 Hz demo update.
    ++state_.sequence;
    update_drone_link_locked();
    if (state_.scenario == "stale") {
        // Freeze the last known positions and keep their source timestamp old.
        state_.feed_age_ms = 3200U;
        state_.feed_stale = true;
        update_alerts_locked();
        return;
    }

    for (auto& entity : state_.entities) {
        entity.x_m += entity.vx_mps * dt;
        entity.y_m += entity.vy_mps * dt;
    }

    // Fallback animation keeps the dock preview useful when the separate
    // drone-simulator process is not connected.
    if (!external_drone_feed_seen_) {
        const float angle = static_cast<float>(state_.sequence) * 0.012F;
        state_.drone_x_m = 12.0F + std::sin(angle) * 1.8F;
        state_.drone_y_m = 9.0F + std::cos(angle) * 1.3F;
        state_.drone_altitude_m = 10.0F + std::sin(angle * 0.3F) * 1.5F;
        state_.drone_heading_deg = std::fmod(angle * 57.29578F + 360.0F, 360.0F);
        state_.drone_speed_mps = 3.5F;
        state_.drone_battery_pct = 98.0F;
        state_.drone_mission = "HUB FALLBACK PATH";
        state_.drone_scanning = true;
    }
    state_.timestamp_ms = now_ms();
    state_.feed_age_ms = 0U;
    state_.feed_stale = false;
    update_alerts_locked();
}

bool PrototypeSimulation::set_scenario(const std::string& scenario) {
    if (scenario != "calm" && scenario != "approach" &&
        scenario != "stale" && scenario != "clear") {
        return false;
    }

    std::lock_guard lock(mutex_);
    state_.scenario = scenario;
    state_.feed_stale = scenario == "stale";
    state_.feed_age_ms = state_.feed_stale ? 3200U : 0U;

    reset_entities_locked();
    auto dustin = std::find_if(state_.entities.begin(), state_.entities.end(),
        [](const PrototypeEntity& entity) { return entity.id == "dustin-demo"; });

    if (scenario == "approach") {
        dustin->vx_mps = -0.48F;
        dustin->vy_mps = 0.11F;
    } else if (scenario == "calm") {
        dustin->vx_mps = 0.16F;
        dustin->vy_mps = -0.02F;
    } else if (scenario == "stale") {
        dustin->vx_mps = -0.48F;
        dustin->vy_mps = 0.11F;
    } else if (scenario == "clear") {
        state_.entities.erase(dustin);
    }

    if (state_.tracking_active) {
        const bool still_present = std::any_of(state_.entities.begin(), state_.entities.end(),
            [this](const PrototypeEntity& entity) {
                return entity.label == state_.tracked_contact && entity.consented_demo_contact;
            });
        if (!still_present) {
            state_.tracked_contact.clear();
            state_.tracking_active = false;
            state_.tracking_authorized = false;
        }
    }

    update_alerts_locked();
    return true;
}

bool PrototypeSimulation::track_contact(const std::string& name) {
    std::string normalized = name;
    std::transform(normalized.begin(), normalized.end(), normalized.begin(),
        [](unsigned char ch) { return static_cast<char>(std::toupper(ch)); });

    std::lock_guard lock(mutex_);
    const auto it = std::find_if(state_.entities.begin(), state_.entities.end(),
        [&normalized](const PrototypeEntity& entity) {
            return entity.is_contact && entity.label == normalized &&
                   entity.consented_demo_contact;
        });
    if (it == state_.entities.end()) return false;
    state_.tracked_contact = it->label;
    state_.tracking_active = true;
    state_.tracking_authorized = true;
    return true;
}

void PrototypeSimulation::stop_tracking() {
    std::lock_guard lock(mutex_);
    state_.tracked_contact.clear();
    state_.tracking_active = false;
    state_.tracking_authorized = false;
}

PrototypeSnapshot PrototypeSimulation::snapshot() const {
    std::lock_guard lock(mutex_);
    PrototypeSnapshot copy = state_;
    if (external_drone_feed_seen_) {
        const auto now = now_ms();
        copy.drone_feed_age_ms = now >= drone_last_received_ms_
            ? now - drone_last_received_ms_ : 0;
        copy.drone_source_connected = copy.drone_feed_age_ms <= 1500U;
        if (!copy.drone_source_connected) copy.drone_scanning = false;
    }
    if (copy.scenario == "stale") {
        copy.timestamp_ms = copy.timestamp_ms > copy.feed_age_ms
            ? copy.timestamp_ms - copy.feed_age_ms : 0U;
    }
    return copy;
}

} // namespace airball
