#include "airball/prototype_simulation.hpp"

#include <algorithm>
#include <chrono>
#include <cctype>
#include <cmath>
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

void PrototypeSimulation::tick() {
    std::lock_guard lock(mutex_);
    constexpr float dt = 0.10F; // 10 Hz demo update.
    ++state_.sequence;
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

    // Rotate the single drone marker slowly so its changing relative position
    // is obvious during a multi-screen test. This is a map-only simulation.
    const float angle = static_cast<float>(state_.sequence) * 0.012F;
    state_.drone_x_m = 12.0F + std::sin(angle) * 1.8F;
    state_.drone_y_m = 9.0F + std::cos(angle) * 1.3F;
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
    if (copy.scenario == "stale") {
        copy.timestamp_ms = copy.timestamp_ms > copy.feed_age_ms
            ? copy.timestamp_ms - copy.feed_age_ms : 0U;
    }
    return copy;
}

} // namespace airball
