#include "airball/prototype_simulation.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <charconv>
#include <cctype>
#include <cerrno>
#include <csignal>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <memory>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
using NativeSocket = SOCKET;
static constexpr NativeSocket kInvalidSocket = INVALID_SOCKET;
static void close_socket(NativeSocket socket) { if (socket != kInvalidSocket) closesocket(socket); }
static int socket_error() { return WSAGetLastError(); }
#else
#include <arpa/inet.h>
#include <netdb.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
using NativeSocket = int;
static constexpr NativeSocket kInvalidSocket = -1;
static void close_socket(NativeSocket socket) { if (socket != kInvalidSocket) ::close(socket); }
static int socket_error() { return errno; }
#endif

namespace {
using airball::PrototypeSimulation;
using airball::PrototypeSnapshot;

std::atomic<bool> g_running{true};
std::mutex g_log_mutex;

void log_line(const std::string& text) {
    std::lock_guard lock(g_log_mutex);
    std::cout << text << std::endl;
}

std::string json_escape(const std::string& value) {
    std::ostringstream out;
    for (const unsigned char ch : value) {
        switch (ch) {
            case '"': out << "\\\""; break;
            case '\\': out << "\\\\"; break;
            case '\b': out << "\\b"; break;
            case '\f': out << "\\f"; break;
            case '\n': out << "\\n"; break;
            case '\r': out << "\\r"; break;
            case '\t': out << "\\t"; break;
            default:
                if (ch < 0x20) {
                    out << "\\u" << std::hex << std::setw(4) << std::setfill('0')
                        << static_cast<int>(ch) << std::dec;
                } else {
                    out << static_cast<char>(ch);
                }
        }
    }
    return out.str();
}

std::string json_number(float value) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(2) << value;
    return out.str();
}

std::string state_json(const PrototypeSnapshot& state) {
    std::ostringstream out;
    out << "{"
        << "\"ok\":true,"
        << "\"mode\":\"SIMULATION\","
        << "\"sequence\":" << state.sequence << ","
        << "\"timestamp_ms\":" << state.timestamp_ms << ","
        << "\"feed_age_ms\":" << state.feed_age_ms << ","
        << "\"feed_stale\":" << (state.feed_stale ? "true" : "false") << ","
        << "\"scenario\":\"" << json_escape(state.scenario) << "\","
        << "\"wearer\":{\"x_m\":0,\"y_m\":0,\"heading_deg\":"
        << json_number(state.wearer_heading_deg) << "},"
        << "\"drone\":{\"x_m\":" << json_number(state.drone_x_m)
        << ",\"y_m\":" << json_number(state.drone_y_m)
        << ",\"altitude_m\":" << json_number(state.drone_altitude_m)
        << ",\"heading_deg\":" << json_number(state.drone_heading_deg)
        << ",\"speed_mps\":" << json_number(state.drone_speed_mps)
        << ",\"battery_pct\":" << json_number(state.drone_battery_pct)
        << ",\"scanning\":" << (state.drone_scanning ? "true" : "false")
        << ",\"source_connected\":" << (state.drone_source_connected ? "true" : "false")
        << ",\"feed_age_ms\":" << state.drone_feed_age_ms
        << ",\"source_seq\":" << state.drone_source_sequence
        << ",\"mission\":\"" << json_escape(state.drone_mission) << "\"},"
        << "\"tracking\":{\"active\":" << (state.tracking_active ? "true" : "false")
        << ",\"authorized\":" << (state.tracking_authorized ? "true" : "false")
        << ",\"contact\":\"" << json_escape(state.tracked_contact) << "\"},"
        << "\"entities\":[";
    for (std::size_t i = 0; i < state.entities.size(); ++i) {
        const auto& entity = state.entities[i];
        if (i != 0) out << ",";
        out << "{"
            << "\"id\":\"" << json_escape(entity.id) << "\","
            << "\"kind\":\"" << json_escape(entity.kind) << "\","
            << "\"label\":\"" << json_escape(entity.label) << "\","
            << "\"x_m\":" << json_number(entity.x_m) << ","
            << "\"y_m\":" << json_number(entity.y_m) << ","
            << "\"vx_mps\":" << json_number(entity.vx_mps) << ","
            << "\"vy_mps\":" << json_number(entity.vy_mps) << ","
            << "\"confidence\":" << json_number(entity.confidence) << ","
            << "\"is_contact\":" << (entity.is_contact ? "true" : "false") << ","
            << "\"consented_demo_contact\":"
            << (entity.consented_demo_contact ? "true" : "false")
            << "}";
    }
    out << "],\"alerts\":[";
    for (std::size_t i = 0; i < state.alerts.size(); ++i) {
        const auto& alert = state.alerts[i];
        if (i != 0) out << ",";
        out << "{"
            << "\"id\":\"" << json_escape(alert.id) << "\","
            << "\"severity\":\"" << json_escape(alert.severity) << "\","
            << "\"title\":\"" << json_escape(alert.title) << "\","
            << "\"instruction\":\"" << json_escape(alert.instruction) << "\","
            << "\"bearing_deg\":" << json_number(alert.bearing_deg) << ","
            << "\"range_m\":" << json_number(alert.range_m) << ","
            << "\"confidence\":" << json_number(alert.confidence)
            << "}";
    }
    out << "],\"notice\":\"Synthetic demonstration data. No real people, sensors, or aircraft are connected.\"}";
    return out.str();
}

std::string extract_json_string(const std::string& body, const std::string& key) {
    const std::string needle = "\"" + key + "\"";
    const auto key_pos = body.find(needle);
    if (key_pos == std::string::npos) return {};
    const auto colon = body.find(':', key_pos + needle.size());
    if (colon == std::string::npos) return {};
    const auto quote = body.find('"', colon + 1);
    if (quote == std::string::npos) return {};
    std::string result;
    bool escaped = false;
    for (std::size_t i = quote + 1; i < body.size(); ++i) {
        const char ch = body[i];
        if (escaped) {
            result.push_back(ch);
            escaped = false;
        } else if (ch == '\\') {
            escaped = true;
        } else if (ch == '"') {
            return result;
        } else {
            result.push_back(ch);
        }
    }
    return {};
}


bool extract_json_number(const std::string& body, const std::string& key, double& value) {
    const std::string needle = "\"" + key + "\"";
    const auto key_pos = body.find(needle);
    if (key_pos == std::string::npos) return false;
    const auto colon = body.find(':', key_pos + needle.size());
    if (colon == std::string::npos) return false;
    const auto start = body.find_first_of("-0123456789", colon + 1);
    if (start == std::string::npos) return false;
    try {
        std::size_t consumed = 0;
        value = std::stod(body.substr(start), &consumed);
        return consumed > 0;
    } catch (...) {
        return false;
    }
}

bool extract_json_uint64(const std::string& body, const std::string& key, std::uint64_t& value) {
    const std::string needle = "\"" + key + "\"";
    const auto key_pos = body.find(needle);
    if (key_pos == std::string::npos) return false;
    const auto colon = body.find(':', key_pos + needle.size());
    if (colon == std::string::npos) return false;
    const auto start = body.find_first_not_of(" \t\r\n", colon + 1);
    if (start == std::string::npos || body[start] < '0' || body[start] > '9') return false;
    const char* first = body.data() + start;
    const char* last = body.data() + body.size();
    std::uint64_t parsed = 0;
    const auto result = std::from_chars(first, last, parsed);
    if (result.ec != std::errc{} || result.ptr == first) return false;
    const auto end = static_cast<std::size_t>(result.ptr - body.data());
    if (end < body.size() && body[end] != ' ' && body[end] != '\t' &&
        body[end] != '\r' && body[end] != '\n' && body[end] != ',' &&
        body[end] != '}' && body[end] != ']') return false;
    value = parsed;
    return true;
}

bool extract_json_bool(const std::string& body, const std::string& key, bool& value) {
    const std::string needle = "\"" + key + "\"";
    const auto key_pos = body.find(needle);
    if (key_pos == std::string::npos) return false;
    const auto colon = body.find(':', key_pos + needle.size());
    if (colon == std::string::npos) return false;
    const auto start = body.find_first_not_of(" \t\r\n", colon + 1);
    if (start == std::string::npos) return false;
    if (body.compare(start, 4, "true") == 0) { value = true; return true; }
    if (body.compare(start, 5, "false") == 0) { value = false; return true; }
    return false;
}

struct HttpRequest {
    std::string method;
    std::string path;
    std::string body;
};

bool receive_request(NativeSocket client, HttpRequest& request) {
    constexpr std::size_t kMaxHeaderBytes = 16U * 1024U;
    constexpr std::size_t kMaxBodyBytes = 32U * 1024U;
    std::string raw;
    char buffer[4096];
    std::size_t header_end = std::string::npos;

    // Bound header reads so incomplete requests cannot grow without limit.
    while (header_end == std::string::npos) {
        if (raw.size() >= kMaxHeaderBytes) return false;
#ifdef _WIN32
        const int count = recv(client, buffer, static_cast<int>(sizeof(buffer)), 0);
#else
        const auto count = recv(client, buffer, sizeof(buffer), 0);
#endif
        if (count <= 0) return false;
        raw.append(buffer, static_cast<std::size_t>(count));
        header_end = raw.find("\r\n\r\n");
        if (header_end != std::string::npos && header_end > kMaxHeaderBytes) return false;
    }

    const auto first_line_end = raw.find("\r\n");
    if (first_line_end == std::string::npos || first_line_end > header_end) return false;
    std::istringstream first(raw.substr(0, first_line_end));
    std::string target, version, extra;
    if (!(first >> request.method >> target >> version) || (first >> extra)) return false;
    if ((version != "HTTP/1.1" && version != "HTTP/1.0") ||
        target.empty() || target.front() != '/') return false;

    bool has_content_length = false;
    std::size_t content_length = 0;
    std::istringstream headers(raw.substr(first_line_end + 2,
                                          header_end - first_line_end - 2));
    std::string line;
    while (std::getline(headers, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        const auto colon = line.find(':');
        if (colon == std::string::npos || colon == 0) return false;
        std::string name = line.substr(0, colon);
        std::transform(name.begin(), name.end(), name.begin(),
            [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
        const auto value_start = line.find_first_not_of(" \t", colon + 1);
        const std::string value = value_start == std::string::npos
            ? std::string{} : line.substr(value_start);

        if (name == "content-length") {
            if (has_content_length || value.empty()) return false;
            const char* begin = value.data();
            const char* finish = value.data() + value.size();
            const auto parsed = std::from_chars(begin, finish, content_length);
            if (parsed.ec != std::errc{} || parsed.ptr != finish ||
                content_length > kMaxBodyBytes) return false;
            has_content_length = true;
        } else if (name == "transfer-encoding") {
            std::string encoding = value;
            std::transform(encoding.begin(), encoding.end(), encoding.begin(),
                [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
            if (encoding != "identity") return false; // Chunked requests are unsupported.
        }
    }

    if (request.method == "POST" && !has_content_length) return false;
    const std::size_t body_start = header_end + 4;
    const std::size_t expected_size = body_start + content_length;
    while (raw.size() < expected_size) {
#ifdef _WIN32
        const int count = recv(client, buffer, static_cast<int>(sizeof(buffer)), 0);
#else
        const auto count = recv(client, buffer, sizeof(buffer), 0);
#endif
        if (count <= 0) return false;
        raw.append(buffer, static_cast<std::size_t>(count));
    }

    const auto query = target.find('?');
    request.path = target.substr(0, query);
    request.body = raw.substr(body_start, content_length);
    return true;
}
bool send_all(NativeSocket client, const std::string& data) {
    std::size_t sent = 0;
    while (sent < data.size()) {
#ifdef _WIN32
        const int count = send(client, data.data() + sent,
                               static_cast<int>(data.size() - sent), 0);
#else
        const auto count = send(client, data.data() + sent, data.size() - sent, 0);
#endif
        if (count <= 0) return false;
        sent += static_cast<std::size_t>(count);
    }
    return true;
}

void send_response(NativeSocket client, int status, const std::string& content_type,
                   const std::string& body) {
    std::string status_text = status == 200 ? "OK" :
                              status == 400 ? "Bad Request" :
                              status == 404 ? "Not Found" :
                              status == 405 ? "Method Not Allowed" : "Internal Server Error";
    std::ostringstream response;
    response << "HTTP/1.1 " << status << " " << status_text << "\r\n"
             << "Content-Type: " << content_type << "\r\n"
             << "Content-Length: " << body.size() << "\r\n"
             << "Cache-Control: no-store\r\n"
             << "X-Content-Type-Options: nosniff\r\n"
             << "Connection: close\r\n\r\n" << body;
    (void)send_all(client, response.str());
}

std::string mime_type(const std::string& path) {
    if (path.ends_with(".html")) return "text/html; charset=utf-8";
    if (path.ends_with(".js")) return "text/javascript; charset=utf-8";
    if (path.ends_with(".css")) return "text/css; charset=utf-8";
    if (path.ends_with(".svg")) return "image/svg+xml";
    return "application/octet-stream";
}

bool serve_asset(NativeSocket client, const std::string& path, const std::string& web_root) {
    static const std::map<std::string, std::string> routes{
        {"/", "index.html"},
        {"/dock", "index.html"},
        {"/glasses", "glasses.html"},
        {"/app.js", "app.js"},
        {"/glasses.js", "glasses.js"},
        {"/radar.js", "radar.js"},
        {"/style.css", "style.css"}
    };
    const auto it = routes.find(path);
    if (it == routes.end()) return false;
    std::ifstream file(web_root + "/" + it->second, std::ios::binary);
    if (!file) {
        send_response(client, 500, "text/plain; charset=utf-8",
                      "Cannot find web asset: " + it->second +
                      ". Run from the repository root or pass --web-root.");
        return true;
    }
    std::ostringstream contents;
    contents << file.rdbuf();
    send_response(client, 200, mime_type(it->second), contents.str());
    return true;
}

void configure_client_socket(NativeSocket client) {
#ifdef _WIN32
    const DWORD timeout_ms = 3000;
    setsockopt(client, SOL_SOCKET, SO_RCVTIMEO,
               reinterpret_cast<const char*>(&timeout_ms), sizeof(timeout_ms));
    setsockopt(client, SOL_SOCKET, SO_SNDTIMEO,
               reinterpret_cast<const char*>(&timeout_ms), sizeof(timeout_ms));
#else
    const timeval timeout{3, 0};
    setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
    setsockopt(client, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));
#endif
}

void handle_request(NativeSocket client, const std::string& web_root,
                    PrototypeSimulation& simulation) {
    HttpRequest request;
    if (!receive_request(client, request)) {
        send_response(client, 400, "application/json", "{\"ok\":false,\"error\":\"invalid request\"}");
        return;
    }

    if (request.method == "GET" && request.path == "/api/health") {
        send_response(client, 200, "application/json",
                      "{\"ok\":true,\"mode\":\"SIMULATION\",\"service\":\"airball_hub\"}");
        return;
    }
    if (request.method == "GET" && request.path == "/api/state") {
        send_response(client, 200, "application/json", state_json(simulation.snapshot()));
        return;
    }
    if (request.path == "/api/drone/telemetry") {
        if (request.method != "POST") {
            send_response(client, 405, "application/json", "{\"ok\":false,\"error\":\"POST required\"}");
            return;
        }

        double x = 0, y = 0, altitude = 0, heading = 0, speed = 0, battery = 0;
        std::uint64_t source_sequence = 0, source_time = 0;
        bool scanning = false;
        const std::string mode = extract_json_string(request.body, "mode");
        const std::string mission = extract_json_string(request.body, "mission");
        const std::string source_session = extract_json_string(request.body, "source_session");
        const bool valid =
            mode == "SIMULATION" &&
            extract_json_number(request.body, "x_m", x) &&
            extract_json_number(request.body, "y_m", y) &&
            extract_json_number(request.body, "altitude_m", altitude) &&
            extract_json_number(request.body, "heading_deg", heading) &&
            extract_json_number(request.body, "speed_mps", speed) &&
            extract_json_number(request.body, "battery_pct", battery) &&
            extract_json_uint64(request.body, "source_seq", source_sequence) &&
            extract_json_uint64(request.body, "source_timestamp_ms", source_time) &&
            extract_json_bool(request.body, "scanning", scanning) &&
            source_sequence > 0 && source_time > 0;

        const bool accepted = valid && simulation.ingest_drone_telemetry(
            static_cast<float>(x), static_cast<float>(y),
            static_cast<float>(altitude), static_cast<float>(heading),
            static_cast<float>(speed), static_cast<float>(battery),
            scanning, mission, source_session, source_sequence, source_time);

        const std::string result = accepted
            ? "{\"ok\":true,\"message\":\"Simulated drone telemetry accepted.\"}"
            : "{\"ok\":false,\"message\":\"Rejected telemetry: SIMULATION mode and valid bounded fields are required.\"}";
        send_response(client, accepted ? 200 : 400, "application/json", result);
        return;
    }

    if (request.path == "/api/command") {
        if (request.method != "POST") {
            send_response(client, 405, "application/json", "{\"ok\":false,\"error\":\"POST required\"}");
            return;
        }
        const std::string command = extract_json_string(request.body, "command");
        bool ok = false;
        std::string message = "unknown command";
        if (command == "track") {
            const std::string contact = extract_json_string(request.body, "contact");
            ok = simulation.track_contact(contact);
            message = ok ? "Tracking authorized synthetic demo contact." :
                           "Contact is not in the authorized synthetic demo list.";
        } else if (command == "stop_tracking") {
            simulation.stop_tracking();
            ok = true;
            message = "Demo tracking stopped.";
        } else if (command == "scenario") {
            const std::string scenario = extract_json_string(request.body, "scenario");
            ok = simulation.set_scenario(scenario);
            message = ok ? "Simulation scenario updated." : "Unsupported scenario.";
        } else if (command == "reset") {
            simulation.stop_tracking();
            ok = simulation.set_scenario("calm");
            message = "Simulation reset to calm.";
        }
        const std::string result = std::string("{\"ok\":") + (ok ? "true" : "false") +
            ",\"message\":\"" + json_escape(message) + "\"}";
        send_response(client, ok ? 200 : 400, "application/json", result);
        return;
    }

    if (request.method == "GET" && serve_asset(client, request.path, web_root)) return;
    if (request.method != "GET") {
        send_response(client, 405, "application/json", "{\"ok\":false,\"error\":\"GET required\"}");
        return;
    }
    send_response(client, 404, "application/json", "{\"ok\":false,\"error\":\"not found\"}");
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

NativeSocket create_listener(const std::string& host, const std::string& port) {
    addrinfo hints{};
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;
    addrinfo* addresses = nullptr;
    const char* bind_host = host == "*" ? nullptr : host.c_str();
    const int lookup = getaddrinfo(bind_host, port.c_str(), &hints, &addresses);
    if (lookup != 0) return kInvalidSocket;

    NativeSocket listener = kInvalidSocket;
    for (auto* address = addresses; address != nullptr; address = address->ai_next) {
        NativeSocket candidate = socket(address->ai_family, address->ai_socktype, address->ai_protocol);
        if (candidate == kInvalidSocket) continue;
        int reuse = 1;
#ifdef _WIN32
        setsockopt(candidate, SOL_SOCKET, SO_REUSEADDR,
                   reinterpret_cast<const char*>(&reuse), sizeof(reuse));
#else
        setsockopt(candidate, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));
#endif
        if (bind(candidate, address->ai_addr, static_cast<int>(address->ai_addrlen)) == 0 &&
            listen(candidate, 16) == 0) {
            listener = candidate;
            break;
        }
        close_socket(candidate);
    }
    freeaddrinfo(addresses);
    return listener;
}

void print_help() {
    std::cout
        << "Airball-Map VM prototype hub (SIMULATION ONLY)\n\n"
        << "The separate airball_drone_sim process can publish a synthetic field flight\n"
        << "to POST /api/drone/telemetry. This hub does not control flight hardware.\n\n"
        << "Usage: airball_hub [--host 0.0.0.0] [--port 47821] "
        << "[--web-root web] [--scenario calm|approach|stale|clear]\n\n"
        << "Open http://<hub-vm-ip>:47821/ for the dock dashboard and\n"
        << "http://<hub-vm-ip>:47821/glasses for the glasses HUD.\n";
}
} // namespace

int main(int argc, char* argv[]) {
    std::string host = "0.0.0.0";
    std::string port = "47821";
    std::string web_root = "web";
    std::string scenario = "calm";

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--help" || arg == "-h") { print_help(); return 0; }
        if (i + 1 >= argc) { std::cerr << "Missing value for " << arg << "\n"; return 2; }
        const std::string value = argv[++i];
        if (arg == "--host") host = value;
        else if (arg == "--port") port = value;
        else if (arg == "--web-root") web_root = value;
        else if (arg == "--scenario") scenario = value;
        else { std::cerr << "Unknown option: " << arg << "\n"; return 2; }
    }

    PrototypeSimulation simulation;
    if (!simulation.set_scenario(scenario)) {
        std::cerr << "Unsupported scenario: " << scenario << "\n";
        return 2;
    }
    if (!initialize_sockets()) {
        std::cerr << "Unable to initialize network sockets.\n";
        return 1;
    }

    NativeSocket listener = create_listener(host, port);
    if (listener == kInvalidSocket) {
        std::cerr << "Could not listen on " << host << ":" << port
                  << " (socket error " << socket_error() << ").\n";
        cleanup_sockets();
        return 1;
    }

    std::thread simulator([&simulation] {
        while (g_running.load()) {
            simulation.tick();
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
    });

    log_line("Airball-Map VM prototype hub is running in SIMULATION mode.");
    log_line("Dock dashboard: http://<hub-vm-ip>:" + port + "/");
    log_line("Glasses HUD:     http://<hub-vm-ip>:" + port + "/glasses");
    log_line("Scenario: " + scenario + " | Ctrl+C to stop.");
    while (g_running.load()) {
        sockaddr_storage peer{};
#ifdef _WIN32
        int peer_size = sizeof(peer);
#else
        socklen_t peer_size = sizeof(peer);
#endif
        NativeSocket client = accept(listener, reinterpret_cast<sockaddr*>(&peer), &peer_size);
        if (client == kInvalidSocket) {
            if (!g_running.load()) break;
            continue;
        }
        configure_client_socket(client);
        std::thread([client, &simulation, web_root] {
            handle_request(client, web_root, simulation);
            close_socket(client);
        }).detach();
    }

    close_socket(listener);
    g_running.store(false);
    if (simulator.joinable()) simulator.join();
    cleanup_sockets();
    return 0;
}
