#pragma once

#include <cstdint>
#include <mutex>
#include <string>
#include <vector>

namespace airball {

struct PrototypeEntity {
    std::string id;
    std::string kind;
    std::string label;
    float x_m{0.0F};       // East is +X; North is +Y, relative to wearer.
    float y_m{0.0F};
    float vx_mps{0.0F};
    float vy_mps{0.0F};
    float confidence{1.0F};
    bool is_contact{false};
    bool consented_demo_contact{false};
};

struct PrototypeAlert {
    std::string id;
    std::string severity;
    std::string title;
    std::string instruction;
    float bearing_deg{0.0F};
    float range_m{0.0F};
    float confidence{0.0F};
};

struct PrototypeSnapshot {
    std::uint64_t sequence{0};
    std::uint64_t timestamp_ms{0};
    std::uint64_t feed_age_ms{0};
    std::string scenario{"calm"};
    float wearer_heading_deg{0.0F};
    float drone_x_m{12.0F};
    float drone_y_m{9.0F};
    float drone_altitude_m{10.0F};
    float drone_heading_deg{0.0F};
    float drone_speed_mps{0.0F};
    float drone_battery_pct{100.0F};
    bool drone_scanning{true};
    bool drone_source_connected{false};
    std::uint64_t drone_feed_age_ms{0};
    std::uint64_t drone_source_sequence{0};
    std::string drone_mission{"SIMULATED FIELD SWEEP"};
    bool feed_stale{false};
    std::string tracked_contact;
    bool tracking_active{false};
    bool tracking_authorized{false};
    std::vector<PrototypeEntity> entities;
    std::vector<PrototypeAlert> alerts;
};

// Deterministic synthetic data only. No live camera, GPS, flight controller,
// motor, or real-person tracking is connected to this class.
class PrototypeSimulation final {
public:
    explicit PrototypeSimulation(std::string scenario = "calm");

    void tick();
    bool ingest_drone_telemetry(float x_m, float y_m, float altitude_m,
                                float heading_deg, float speed_mps,
                                float battery_pct, bool scanning,
                                const std::string& mission,
                                const std::string& source_session,
                                std::uint64_t source_sequence,
                                std::uint64_t source_timestamp_ms);
    bool set_scenario(const std::string& scenario);
    bool track_contact(const std::string& name);
    void stop_tracking();
    PrototypeSnapshot snapshot() const;

private:
    void reset_entities_locked();
    void update_alerts_locked();
    void update_drone_link_locked();

    mutable std::mutex mutex_;
    PrototypeSnapshot state_;
    std::uint64_t drone_last_received_ms_{0};
    std::string drone_source_session_;
    std::uint64_t drone_source_sequence_{0};
    std::uint64_t drone_source_timestamp_ms_{0};
    bool external_drone_feed_seen_{false};
};

} // namespace airball
