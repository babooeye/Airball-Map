#pragma once
#include "airball/types.hpp"
#include <optional>
#include <string>

namespace airball {

// Real flight must remain under an independently configured autopilot.
// Airball-Map sends high-level requests only; it never drives motors or ESCs.
struct FlightStatus {
    bool healthy{false};
    bool preflight_ready{false};
    bool airborne{false};
    bool clear_of_dock{false};
    std::string detail;
};

class IFlightController {
public:
    virtual ~IFlightController() = default;
    virtual FlightStatus status() const = 0;
    virtual bool request_takeoff() = 0;
    virtual bool request_return_to_launch() = 0;
};

struct PanelStatus {
    bool all_open{false};
    bool all_open_locked{false};
    bool all_closed{false};
    bool all_closed_locked{false};
    bool fault{false};
};

class IPanelController {
public:
    virtual ~IPanelController() = default;
    virtual PanelStatus status() const = 0;
    virtual bool request_open() = 0;
    virtual bool request_close() = 0;
    virtual void stop_motion() = 0;
};

struct MapperStatus {
    bool healthy{false};
    bool lidar_available{false};
    bool thermal_available{false};
    std::string detail;
};

class IMapper {
public:
    virtual ~IMapper() = default;
    virtual MapperStatus status() const = 0;
    virtual std::optional<MinimapFrame> latest_frame() const = 0;
};

struct GlassesLinkStatus {
    bool connected{false};
    bool authenticated{false};
    std::string detail;
};

class IGlassesLink {
public:
    virtual ~IGlassesLink() = default;
    virtual GlassesLinkStatus status() const = 0;
    virtual bool send_minimap(const MinimapFrame& frame) = 0;
};

class IStatusLights {
public:
    virtual ~IStatusLights() = default;
    virtual void apply(const LightPattern& pattern) = 0;
};

class IFrontDisplay {
public:
    virtual ~IFrontDisplay() = default;
    virtual void show_status(const std::string& headline,
                             const std::string& detail) = 0;
};

} // namespace airball
