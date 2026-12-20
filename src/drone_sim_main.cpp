#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
using NativeSocket = SOCKET;
static constexpr NativeSocket kInvalidSocket = INVALID_SOCKET;
static void close_socket(NativeSocket socket) { if (socket != kInvalidSocket) closesocket(socket); }
#else
#include <netdb.h>
#include <sys/socket.h>
#include <unistd.h>
using NativeSocket = int;
static constexpr NativeSocket kInvalidSocket = -1;
static void close_socket(NativeSocket socket) { if (socket != kInvalidSocket) ::close(socket); }
#endif

namespace {
constexpr float kPi = 3.14159265358979323846F;
constexpr float kSpeedMps = 4.5F;
constexpr std::uint64_t kIntervalMs = 100;

struct Point { float x; float y; };

const std::array<Point, 8> kFieldSweep{{
    {-24.0F, -15.0F}, {24.0F, -15.0F},
    {24.0F, -5.0F}, {-24.0F, -5.0F},
    {-24.0F, 5.0F}, {24.0F, 5.0F},
    {24.0F, 15.0F}, {-24.0F, 15.0F}
}};

std::uint64_t now_ms() {
    using namespace std::chrono;
    return static_cast<std::uint64_t>(
        duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count());
}

std::string number(float value) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(3) << value;
    return out.str();
}

bool initialize_sockets() {
#ifdef _WIN32
    WSADATA data{};
    return WSAStartup(MAKEWORD(2, 2), &data) == 0;
#else
    return true;
#endif
}

void cleanup_sockets() {
#ifdef _WIN32
    WSACleanup();
#endif
}

bool send_all(NativeSocket socket, const std::string& data) {
    std::size_t offset = 0;
    while (offset < data.size()) {
#ifdef _WIN32
        const int count = send(socket, data.data() + offset,
                               static_cast<int>(data.size() - offset), 0);
#else
        const auto count = send(socket, data.data() + offset, data.size() - offset, 0);
#endif
        if (count <= 0) return false;
        offset += static_cast<std::size_t>(count);
    }
    return true;
}

bool post_telemetry(const std::string& host, const std::string& port,
                    const std::string& json) {
    addrinfo hints{};
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    addrinfo* addresses = nullptr;
    if (getaddrinfo(host.c_str(), port.c_str(), &hints, &addresses) != 0) return false;

    NativeSocket connected = kInvalidSocket;
    for (auto* address = addresses; address != nullptr; address = address->ai_next) {
        NativeSocket candidate = socket(address->ai_family, address->ai_socktype, address->ai_protocol);
        if (candidate == kInvalidSocket) continue;
#ifdef _WIN32
        const int result = connect(candidate, address->ai_addr,
                                   static_cast<int>(address->ai_addrlen));
#else
        const int result = connect(candidate, address->ai_addr,
                                   static_cast<socklen_t>(address->ai_addrlen));
#endif
        if (result == 0) { connected = candidate; break; }
        close_socket(candidate);
    }
    freeaddrinfo(addresses);
    if (connected == kInvalidSocket) return false;

    std::ostringstream request;
    request << "POST /api/drone/telemetry HTTP/1.1\r\n"
            << "Host: " << host << "\r\n"
            << "Content-Type: application/json\r\n"
            << "Content-Length: " << json.size() << "\r\n"
            << "Connection: close\r\n\r\n"
            << json;
    const bool sent = send_all(connected, request.str());

    char response[128]{};
#ifdef _WIN32
    const int received = recv(connected, response, static_cast<int>(sizeof(response) - 1), 0);
#else
    const auto received = recv(connected, response, sizeof(response) - 1, 0);
#endif
    close_socket(connected);
    if (!sent || received <= 0) return false;
    return std::string(response, static_cast<std::size_t>(received)).find("200 OK") != std::string::npos;
}

float normalize_heading(float x_velocity, float y_velocity) {
    float degrees = std::atan2(x_velocity, y_velocity) * (180.0F / kPi);
    if (degrees < 0.0F) degrees += 360.0F;
    if (degrees >= 360.0F) degrees -= 360.0F;
    return degrees;
}

void print_help() {
    std::cout
        << "Airball-Map simulated drone (no hardware control)\\n\\n"
        << "Usage: airball_drone_sim --hub <hub-vm-ip> [--port 47821]\\n"
        << "Simulates one aircraft flying a grid sweep above a virtual field and\\n"
        << "publishes telemetry to the dock hub over the isolated VM network.\\n";
}
} // namespace

int main(int argc, char* argv[]) {
    std::string hub = "127.0.0.1";
    std::string port = "47821";
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--help" || arg == "-h") { print_help(); return 0; }
        if (i + 1 >= argc) { std::cerr << "Missing value for " << arg << "\n"; return 2; }
        const std::string value = argv[++i];
        if (arg == "--hub") hub = value;
        else if (arg == "--port") port = value;
        else { std::cerr << "Unknown option: " << arg << "\n"; return 2; }
    }

    if (!initialize_sockets()) {
        std::cerr << "Unable to initialize network sockets.\n";
        return 1;
    }

    std::cout << "Airball-Map drone simulator is running.\n"
              << "Mode: SIMULATION ONLY · no autopilot, motors, or real aircraft.\n"
              << "Mission: FIELD GRID SWEEP · altitude 9.5–12.5 m · speed 4.5 m/s\n"
              << "Dock hub: " << hub << ":" << port << "\n";

    float x = kFieldSweep.front().x;
    float y = kFieldSweep.front().y;
    std::size_t target_index = 1;
    float battery = 100.0F;
    std::uint64_t sequence = 0;
    const std::string source_session = std::to_string(now_ms()) + "-" +
        std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    std::uint64_t last_warning_ms = 0;
    const auto start = std::chrono::steady_clock::now();

    while (true) {
        const auto frame_start = std::chrono::steady_clock::now();
        constexpr float dt = static_cast<float>(kIntervalMs) / 1000.0F;
        float distance_left = kSpeedMps * dt;
        float vx = 0.0F, vy = 0.0F;

        while (distance_left > 0.0001F) {
            const Point target = kFieldSweep[target_index];
            const float dx = target.x - x;
            const float dy = target.y - y;
            const float distance = std::sqrt(dx * dx + dy * dy);
            if (distance < 0.0001F) {
                target_index = (target_index + 1) % kFieldSweep.size();
                continue;
            }
            const float travel = std::min(distance, distance_left);
            const float direction_x = dx / distance;
            const float direction_y = dy / distance;
            vx = direction_x * kSpeedMps;
            vy = direction_y * kSpeedMps;
            x += direction_x * travel;
            y += direction_y * travel;
            distance_left -= travel;
            if (travel >= distance - 0.0001F)
                target_index = (target_index + 1) % kFieldSweep.size();
            else
                break;
        }

        const auto elapsed = std::chrono::duration<float>(
            std::chrono::steady_clock::now() - start).count();
        const float altitude = 11.0F + std::sin(elapsed * 0.22F) * 1.5F;
        const float heading = normalize_heading(vx, vy);
        battery = std::max(0.0F, 100.0F - elapsed * 0.015F);
        const float speed = std::sqrt(vx * vx + vy * vy);
        const std::uint64_t source_time = now_ms();
        ++sequence;

        const std::string json =
            "{\"mode\":\"SIMULATION\",\"source_session\":\"" + source_session +
            "\",\"source_seq\":" + std::to_string(sequence) +
            ",\"source_timestamp_ms\":" + std::to_string(source_time) +
            ",\"x_m\":" + number(x) +
            ",\"y_m\":" + number(y) +
            ",\"altitude_m\":" + number(altitude) +
            ",\"heading_deg\":" + number(heading) +
            ",\"speed_mps\":" + number(speed) +
            ",\"battery_pct\":" + number(battery) +
            ",\"scanning\":true,\"mission\":\"FIELD GRID SWEEP\"}";

        const bool delivered = post_telemetry(hub, port, json);
        if (!delivered && (source_time - last_warning_ms >= 3000U)) {
            std::cerr << "Dock feed unavailable; retrying telemetry connection...\n";
            last_warning_ms = source_time;
        }

        const auto elapsed_frame = std::chrono::steady_clock::now() - frame_start;
        const auto target_duration = std::chrono::milliseconds(kIntervalMs);
        if (elapsed_frame < target_duration)
            std::this_thread::sleep_for(target_duration - elapsed_frame);
    }

    cleanup_sockets();
    return 0;
}
