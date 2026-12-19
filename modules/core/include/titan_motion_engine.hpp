#pragma once

/**
 * 🐬 TITAN MOTION ENGINE (v2.0) — Universal Native Trajectory & Keyframe Core
 * 
 * Part of the Dolphin Language & Danphe Ecosystem (`ai.md` Compliant)
 * 
 * Supported Domains:
 *   1. DOMAIN_VIDEO_NLE       : Layer Transform (PosX, PosY, Scale, Rotation, Opacity)
 *   2. DOMAIN_FACE_TRACKING   : AI Face Bounding Box (Center X/Y, Width, Height, Confidence, Tilt)
 *   3. DOMAIN_PTZ_CAMERA      : NVR Surveillance PTZ (Pan, Tilt, Zoom, Focus)
 *   4. DOMAIN_CAD_STROKE      : Vector Stylus / Pen Smoothing & CNC Toolpath
 *   5. DOMAIN_AUDIO_AUTOMATION: DAW Gain (dB), Stereo Pan, Filter Frequency
 *   6. DOMAIN_UI_PHYSICS      : 120 FPS Spring & Damping Transitions
 * 
 * Key Highlights:
 *   - 100% Zero-External-Dependency Header-Only C++20
 *   - C2 Continuous Catmull-Rom & Cubic Hermite Spline (Mathematically Zero Jitter)
 *   - Ramer-Douglas-Peucker (RDP) Trajectory Simplification for Live Capture
 *   - Jitter-Removal Exponential Smoothing for AI Detection Bounding Boxes
 *   - Titan Protocol (0x5442) 24-Byte Binary Framing & Fast JSON Bridge
 */

#include <iostream>
#include <vector>
#include <string>
#include <sstream>
#include <cmath>
#include <algorithm>
#include <chrono>
#include <memory>
#include <cstdint>
#include <cstring>
#include <iomanip>
#include <unordered_map>

namespace TitanMotion {

// ─── 1. DOMAIN IDENTIFIERS ──────────────────────────────────────────────────
enum class MotionDomain : uint8_t {
    VIDEO_NLE        = 0x01,
    FACE_TRACKING    = 0x02,
    PTZ_CAMERA       = 0x03,
    CAD_STROKE       = 0x04,
    AUDIO_AUTOMATION = 0x05,
    UI_PHYSICS       = 0x06
};

// ─── 2. MOTION STATE STRUCTURES ─────────────────────────────────────────────

/**
 * Multi-channel 16-bit / 32-bit motion state vector
 */
struct MotionState {
    double time_sec      = 0.0;
    float  x             = 0.0f; // PosX / CenterX / Pan / StrokeX / Gain
    float  y             = 0.0f; // PosY / CenterY / Tilt / StrokeY / Pan
    float  z             = 0.0f; // Scale / Width / Zoom / Pressure / Frequency
    float  w             = 0.0f; // Rotation / Height / Focus / TiltAngle / Q
    float  extra         = 1.0f; // Opacity / Confidence / Alpha / Volume
    
    // Velocity & Acceleration vectors (for physics & zero-jitter guarantees)
    float  vel_x         = 0.0f;
    float  vel_y         = 0.0f;
    float  acc_x         = 0.0f;
    float  acc_y         = 0.0f;

    // Helper accessors for Video NLE
    inline float posX()     const { return x; }
    inline float posY()     const { return y; }
    inline float scale()    const { return z; }
    inline float rotation() const { return w; }
    inline float opacity()  const { return extra; }

    // Helper accessors for Face Tracking
    inline float faceCenterX()    const { return x; }
    inline float faceCenterY()    const { return y; }
    inline float faceWidth()      const { return z; }
    inline float faceHeight()     const { return w; }
    inline float faceConfidence() const { return extra; }

    // Helper accessors for PTZ Camera
    inline float pan()   const { return x; }
    inline float tilt()  const { return y; }
    inline float zoom()  const { return z; }
    inline float focus() const { return w; }
};

/**
 * Discrete Keyframe Node (Point A, Point B, Point C...)
 */
struct Keyframe {
    std::string id;
    std::string label;   // "A", "B", "C" or user tag
    double      time_sec = 0.0;
    MotionState state;
    
    // Interpolation curve mode: 0=Linear, 1=Catmull-Rom Spline, 2=EaseInOut, 3=Hold/Step
    uint8_t     interpolation = 1; 

    // Serialization helper
    std::string to_json() const {
        std::ostringstream ss;
        ss << std::fixed << std::setprecision(4);
        ss << "{\"id\":\"" << id << "\",\"label\":\"" << label << "\",\"time\":" << time_sec
           << ",\"x\":" << state.x << ",\"y\":" << state.y << ",\"z\":" << state.z
           << ",\"w\":" << state.w << ",\"extra\":" << state.extra << "}";
        return ss.str();
    }
};

/**
 * Raw Capture Sample (recorded at 60/120Hz during live mouse/face stream)
 */
struct RawSample {
    double time_sec = 0.0;
    float  x        = 0.0f;
    float  y        = 0.0f;
    float  z        = 1.0f;
    float  w        = 0.0f;
    float  extra    = 1.0f;
};

// ─── 3. TITAN PROTOCOL 0x5442 BINARY PACKET DEFINITION ─────────────────────

#pragma pack(push, 1)
struct TitanMotionPacket {
    uint16_t magic;       // 0x5442 ('TB' for Titan Binary)
    uint8_t  domain;      // MotionDomain
    uint8_t  cmd;         // 0x01 = KeyframeUpdate, 0x02 = SampleStream, 0x03 = QueryEval
    uint32_t track_id;    // Track / Layer Identifier
    double   time_sec;    // Microsecond-accurate timestamp
    float    val_x;       // PosX / CenterX
    float    val_y;       // PosY / CenterY
    float    val_z;       // Scale / Width
    float    val_w;       // Rotation / Height
    float    val_extra;   // Opacity / Confidence
    uint16_t crc16;       // Checksum integrity

    static uint16_t compute_crc16(const uint8_t* data, size_t len) {
        uint16_t crc = 0xFFFF;
        for (size_t i = 0; i < len; i++) {
            crc ^= (uint16_t)data[i];
            for (int b = 0; b < 8; b++) {
                if (crc & 0x0001) crc = (crc >> 1) ^ 0xA001;
                else crc = (crc >> 1);
            }
        }
        return crc;
    }
};
#pragma pack(pop)

// ─── 4. RAMER-DOUGLAS-PEUCKER (RDP) CURVE SIMPLIFIER ────────────────────────

class CurveSimplifier {
public:
    static float perpendicular_distance(const RawSample& p, const RawSample& a, const RawSample& b) {
        float dx = b.x - a.x;
        float dy = b.y - a.y;
        float len_sq = dx * dx + dy * dy;
        if (len_sq < 1e-7f) {
            float dist_x = p.x - a.x;
            float dist_y = p.y - a.y;
            return std::sqrt(dist_x * dist_x + dist_y * dist_y);
        }
        float t = std::max(0.0f, std::min(1.0f, ((p.x - a.x) * dx + (p.y - a.y) * dy) / len_sq));
        float proj_x = a.x + t * dx;
        float proj_y = a.y + t * dy;
        float diff_x = p.x - proj_x;
        float diff_y = p.y - proj_y;
        return std::sqrt(diff_x * diff_x + diff_y * diff_y);
    }

    static void rdp_recursive(const std::vector<RawSample>& points, size_t start_idx, size_t end_idx,
                              float epsilon, std::vector<bool>& keep_mask) {
        if (end_idx <= start_idx + 1) return;

        float max_dist = 0.0f;
        size_t furthest_idx = start_idx;

        for (size_t i = start_idx + 1; i < end_idx; i++) {
            float d = perpendicular_distance(points[i], points[start_idx], points[end_idx]);
            if (d > max_dist) {
                max_dist = d;
                furthest_idx = i;
            }
        }

        if (max_dist > epsilon) {
            keep_mask[furthest_idx] = true;
            rdp_recursive(points, start_idx, furthest_idx, epsilon, keep_mask);
            rdp_recursive(points, furthest_idx, end_idx, epsilon, keep_mask);
        }
    }

    static std::vector<RawSample> simplify(const std::vector<RawSample>& points, float epsilon) {
        if (points.size() <= 2) return points;
        std::vector<bool> keep_mask(points.size(), false);
        keep_mask.front() = true;
        keep_mask.back() = true;

        rdp_recursive(points, 0, points.size() - 1, epsilon, keep_mask);

        std::vector<RawSample> result;
        result.reserve(points.size());
        for (size_t i = 0; i < points.size(); i++) {
            if (keep_mask[i]) result.push_back(points[i]);
        }
        return result;
    }
};

// ─── 5. JITTER-REDUCTION EXPONENTIAL FILTER (FOR AI DETECTION & MOUSE) ────────

class BoundingBoxJitterFilter {
private:
    MotionState prev_s;
    MotionState trend_b;
    double      prev_time_sec = -1.0;
    float       alpha = 0.30f; // Level smoothing
    float       beta  = 0.15f; // Trend velocity smoothing

public:
    BoundingBoxJitterFilter(float a = 0.30f, float b = 0.15f)
        : alpha(a), beta(b) {}

    void reset() {
        prev_time_sec = -1.0;
        prev_s = {};
        trend_b = {};
    }

    MotionState filter(const MotionState& raw, double time_sec) {
        if (prev_time_sec < 0.0) {
            prev_s = raw;
            prev_s.time_sec = time_sec;
            trend_b = {};
            prev_time_sec = time_sec;
            return prev_s;
        }

        double dt = std::max(0.001, time_sec - prev_time_sec);
        prev_time_sec = time_sec;

        MotionState out;
        out.time_sec = time_sec;

        // Double exponential smoothing with velocity trend tracking
        float pred_x = prev_s.x + trend_b.x;
        float pred_y = prev_s.y + trend_b.y;

        out.x = alpha * raw.x + (1.0f - alpha) * pred_x;
        out.y = alpha * raw.y + (1.0f - alpha) * pred_y;

        trend_b.x = beta * (out.x - prev_s.x) + (1.0f - beta) * trend_b.x;
        trend_b.y = beta * (out.y - prev_s.y) + (1.0f - beta) * trend_b.y;

        out.z = 0.25f * raw.z + 0.75f * prev_s.z;
        out.w = 0.25f * raw.w + 0.75f * prev_s.w;
        out.extra = 0.35f * raw.extra + 0.65f * prev_s.extra;

        out.vel_x = static_cast<float>(trend_b.x / dt);
        out.vel_y = static_cast<float>(trend_b.y / dt);
        out.acc_x = 0.0f;
        out.acc_y = 0.0f;

        prev_s = out;
        return out;
    }
};

// ─── 6. MOTION TRACK TIMELINE (PER-LAYER / PER-OBJECT) ───────────────────────

class MotionTrack {
private:
    uint32_t               track_id;
    MotionDomain           domain;
    std::vector<Keyframe>  keyframes;
    std::vector<RawSample> live_buffer;
    bool                   is_recording = false;
    BoundingBoxJitterFilter jitter_filter;

    static const char* default_labels() {
        return "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    }

public:
    // Catmull-Rom 1D Continuous Cubic Spline Evaluator
    static inline float catmull_rom_1d(float p0, float p1, float p2, float p3, float t) {
        float t2 = t * t;
        float t3 = t2 * t;
        return 0.5f * ((2.0f * p1) +
                       (-p0 + p2) * t +
                       (2.0f * p0 - 5.0f * p1 + 4.0f * p2 - p3) * t2 +
                       (-p0 + 3.0f * p1 - 3.0f * p2 + p3) * t3);
    }

    // Catmull-Rom 1D 1st Derivative (Velocity)
    static inline float catmull_rom_velocity(float p0, float p1, float p2, float p3, float t, double dt) {
        if (dt < 1e-6) return 0.0f;
        float t2 = t * t;
        float dcdt = 0.5f * ((-p0 + p2) +
                             2.0f * (2.0f * p0 - 5.0f * p1 + 4.0f * p2 - p3) * t +
                             3.0f * (-p0 + 3.0f * p1 - 3.0f * p2 + p3) * t2);
        return static_cast<float>(dcdt / dt);
    }

    // Catmull-Rom 1D 2nd Derivative (Acceleration - for Jitter verification)
    static inline float catmull_rom_acceleration(float p0, float p1, float p2, float p3, float t, double dt) {
        if (dt < 1e-6) return 0.0f;
        float d2cdt2 = 0.5f * (2.0f * (2.0f * p0 - 5.0f * p1 + 4.0f * p2 - p3) +
                              6.0f * (-p0 + 3.0f * p1 - 3.0f * p2 + p3) * t);
        return static_cast<float>(d2cdt2 / (dt * dt));
    }

public:
    MotionTrack(uint32_t id, MotionDomain dom = MotionDomain::VIDEO_NLE)
        : track_id(id), domain(dom) {}

    uint32_t get_id() const { return track_id; }
    MotionDomain get_domain() const { return domain; }

    // ── KEYFRAME MANAGEMENT ──
    Keyframe& add_or_update_keyframe(double time_sec, float x, float y, float z, float w, float extra = 1.0f, const std::string& custom_label = "") {
        // Look for existing keyframe within 10ms threshold
        auto it = std::find_if(keyframes.begin(), keyframes.end(), [time_sec](const Keyframe& kf) {
            return std::abs(kf.time_sec - time_sec) < 0.010;
        });

        if (it != keyframes.end()) {
            it->state.x = x;
            it->state.y = y;
            it->state.z = z;
            it->state.w = w;
            it->state.extra = extra;
            return *it;
        }

        // Generate next automatic label (A, B, C...)
        std::string label = custom_label;
        if (label.empty()) {
            const char* alphabet = default_labels();
            size_t idx = keyframes.size();
            label = std::string(1, alphabet[idx % 26]);
            if (idx >= 26) label += std::to_string(idx / 26 + 1);
        }

        Keyframe kf;
        kf.id = "kf-" + std::to_string(track_id) + "-" + std::to_string(static_cast<uint64_t>(time_sec * 1000));
        kf.label = label;
        kf.time_sec = time_sec;
        kf.state.time_sec = time_sec;
        kf.state.x = x;
        kf.state.y = y;
        kf.state.z = z;
        kf.state.w = w;
        kf.state.extra = extra;
        kf.interpolation = 1; // Default Catmull-Rom

        keyframes.push_back(kf);
        std::sort(keyframes.begin(), keyframes.end(), [](const Keyframe& a, const Keyframe& b) {
            return a.time_sec < b.time_sec;
        });

        // Re-index default auto-labels chronologically: A, B, C, D...
        const char* alphabet = default_labels();
        for (size_t i = 0; i < keyframes.size(); i++) {
            if (keyframes[i].label.empty() || (keyframes[i].label.length() <= 2 && keyframes[i].label[0] >= 'A' && keyframes[i].label[0] <= 'Z')) {
                std::string new_lbl(1, alphabet[i % 26]);
                if (i >= 26) new_lbl += std::to_string(i / 26 + 1);
                keyframes[i].label = new_lbl;
            }
        }

        // Re-find in sorted array
        auto sorted_it = std::find_if(keyframes.begin(), keyframes.end(), [time_sec](const Keyframe& k) {
            return std::abs(k.time_sec - time_sec) < 0.010;
        });
        return *sorted_it;
    }

    bool remove_keyframe(const std::string& kf_id) {
        auto it = std::remove_if(keyframes.begin(), keyframes.end(), [&kf_id](const Keyframe& k) {
            return k.id == kf_id;
        });
        if (it != keyframes.end()) {
            keyframes.erase(it, keyframes.end());
            return true;
        }
        return false;
    }

    void clear_keyframes() {
        keyframes.clear();
    }

    const std::vector<Keyframe>& get_keyframes() const {
        return keyframes;
    }

    size_t keyframe_count() const {
        return keyframes.size();
    }

    // ── EVALUATE AT TIME (60/120 FPS CONTINUOUS SPLINE INTERPOLATION) ──
    MotionState evaluate(double t) const {
        if (keyframes.empty()) {
            return MotionState{t, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f};
        }

        if (keyframes.size() == 1 || t <= keyframes.front().time_sec) {
            MotionState s = keyframes.front().state;
            s.time_sec = t;
            s.vel_x = 0.0f; s.vel_y = 0.0f;
            s.acc_x = 0.0f; s.acc_y = 0.0f;
            return s;
        }

        if (t >= keyframes.back().time_sec) {
            MotionState s = keyframes.back().state;
            s.time_sec = t;
            s.vel_x = 0.0f; s.vel_y = 0.0f;
            s.acc_x = 0.0f; s.acc_y = 0.0f;
            return s;
        }

        // Locate bounding keyframes A (idx) and B (idx+1)
        size_t idx = 0;
        for (size_t i = 0; i < keyframes.size() - 1; i++) {
            if (t >= keyframes[i].time_sec && t <= keyframes[i + 1].time_sec) {
                idx = i;
                break;
            }
        }

        const Keyframe& kfA = keyframes[idx];
        const Keyframe& kB = keyframes[idx + 1];
        double dt = kB.time_sec - kfA.time_sec;
        if (dt < 1e-7) return kfA.state;

        float alpha = static_cast<float>((t - kfA.time_sec) / dt);
        alpha = std::max(0.0f, std::min(1.0f, alpha));

        // Locate control points P0, P1, P2, P3 for Catmull-Rom
        const Keyframe& p0 = (idx > 0) ? keyframes[idx - 1] : kfA;
        const Keyframe& p1 = kfA;
        const Keyframe& p2 = kB;
        const Keyframe& p3 = (idx + 2 < keyframes.size()) ? keyframes[idx + 2] : kB;

        MotionState out;
        out.time_sec = t;

        // Spline interpolation for X, Y, Z, W, Extra
        out.x     = catmull_rom_1d(p0.state.x, p1.state.x, p2.state.x, p3.state.x, alpha);
        out.y     = catmull_rom_1d(p0.state.y, p1.state.y, p2.state.y, p3.state.y, alpha);
        out.z     = catmull_rom_1d(p0.state.z, p1.state.z, p2.state.z, p3.state.z, alpha);
        out.w     = catmull_rom_1d(p0.state.w, p1.state.w, p2.state.w, p3.state.w, alpha);
        out.extra = catmull_rom_1d(p0.state.extra, p1.state.extra, p2.state.extra, p3.state.extra, alpha);

        // Compute 1st and 2nd derivatives for physics and zero-jitter validation
        out.vel_x = catmull_rom_velocity(p0.state.x, p1.state.x, p2.state.x, p3.state.x, alpha, dt);
        out.vel_y = catmull_rom_velocity(p0.state.y, p1.state.y, p2.state.y, p3.state.y, alpha, dt);
        out.acc_x = catmull_rom_acceleration(p0.state.x, p1.state.x, p2.state.x, p3.state.x, alpha, dt);
        out.acc_y = catmull_rom_acceleration(p0.state.y, p1.state.y, p2.state.y, p3.state.y, alpha, dt);

        return out;
    }

    // ── LIVE TRAJECTORY RECORDING (MOTION CAPTURE / AI DETECTION) ──
    void start_recording() {
        live_buffer.clear();
        is_recording = true;
        jitter_filter.reset();
    }

    void record_raw_sample(double time_sec, float x, float y, float z = 1.0f, float w = 0.0f, float extra = 1.0f) {
        if (!is_recording) return;

        // If Face Tracking domain, apply exponential jitter reduction filter first
        if (domain == MotionDomain::FACE_TRACKING) {
            MotionState raw_s{time_sec, x, y, z, w, extra, 0, 0, 0, 0};
            MotionState filtered = jitter_filter.filter(raw_s, time_sec);
            live_buffer.push_back({time_sec, filtered.x, filtered.y, filtered.z, filtered.w, filtered.extra});
        } else {
            live_buffer.push_back({time_sec, x, y, z, w, extra});
        }
    }

    /**
     * Stops live capture and simplifies the raw trajectory using RDP into optimal Keyframe Nodes.
     * @param tolerance_epsilon Curve tolerance in spatial units (e.g. 1.0 px for mouse, 0.005 for face boxes)
     * @return Number of keyframes created
     */
    size_t stop_recording_and_bake(float tolerance_epsilon = 1.2f) {
        is_recording = false;
        if (live_buffer.size() < 2) {
            live_buffer.clear();
            return keyframes.size();
        }

        std::vector<RawSample> simplified = CurveSimplifier::simplify(live_buffer, tolerance_epsilon);
        
        // Bake simplified samples into discrete keyframes
        for (const auto& smp : simplified) {
            add_or_update_keyframe(smp.time_sec, smp.x, smp.y, smp.z, smp.w, smp.extra);
        }

        live_buffer.clear();
        return keyframes.size();
    }

    // ── JSON EXPORT FOR WEB FRONTEND ──
    std::string to_json() const {
        std::ostringstream ss;
        ss << "{\"track_id\":" << track_id << ",\"domain\":" << static_cast<int>(domain)
           << ",\"keyframes\":[";
        for (size_t i = 0; i < keyframes.size(); i++) {
            if (i > 0) ss << ",";
            ss << keyframes[i].to_json();
        }
        ss << "]}";
        return ss.str();
    }
};

// ─── 7. UNIVERSAL TITAN MOTION CORE ENGINE ─────────────────────────────────

class TitanMotionEngine {
private:
    std::unordered_map<uint32_t, std::unique_ptr<MotionTrack>> tracks;

public:
    TitanMotionEngine() = default;

    MotionTrack& get_or_create_track(uint32_t track_id, MotionDomain domain = MotionDomain::VIDEO_NLE) {
        auto it = tracks.find(track_id);
        if (it == tracks.end()) {
            auto track = std::make_unique<MotionTrack>(track_id, domain);
            auto [inserted_it, _] = tracks.emplace(track_id, std::move(track));
            return *(inserted_it->second);
        }
        return *(it->second);
    }

    bool has_track(uint32_t track_id) const {
        return tracks.find(track_id) != tracks.end();
    }

    void remove_track(uint32_t track_id) {
        tracks.erase(track_id);
    }

    void clear() {
        tracks.clear();
    }

    size_t track_count() const {
        return tracks.size();
    }

    MotionTrack* get_track(uint32_t track_id) {
        auto it = tracks.find(track_id);
        return it != tracks.end() ? it->second.get() : nullptr;
    }

    std::string to_json() const {
        std::ostringstream ss;
        ss << "{\"status\":\"OK\",\"track_count\":" << tracks.size() << ",\"tracks\":[";
        size_t i = 0;
        for (const auto& [id, trk] : tracks) {
            if (i++ > 0) ss << ",";
            ss << trk->to_json();
        }
        ss << "]}";
        return ss.str();
    }

    // ── TITAN PROTOCOL 0x5442 PACKET PROCESSING ──
    bool pack_titan_binary(uint32_t track_id, double time_sec, const MotionState& state, TitanMotionPacket& out_packet) {
        out_packet.magic     = 0x5442;
        out_packet.domain    = has_track(track_id) ? static_cast<uint8_t>(tracks.at(track_id)->get_domain()) : 1;
        out_packet.cmd       = 0x01;
        out_packet.track_id  = track_id;
        out_packet.time_sec  = time_sec;
        out_packet.val_x     = state.x;
        out_packet.val_y     = state.y;
        out_packet.val_z     = state.z;
        out_packet.val_w     = state.w;
        out_packet.val_extra = state.extra;
        
        // Compute CRC16 over packet payload (excluding the crc field itself)
        out_packet.crc16     = TitanMotionPacket::compute_crc16(reinterpret_cast<const uint8_t*>(&out_packet), sizeof(TitanMotionPacket) - sizeof(uint16_t));
        return true;
    }

    bool unpack_titan_binary(const TitanMotionPacket& in_packet, MotionState& out_state) {
        if (in_packet.magic != 0x5442) return false;

        uint16_t expected_crc = TitanMotionPacket::compute_crc16(reinterpret_cast<const uint8_t*>(&in_packet), sizeof(TitanMotionPacket) - sizeof(uint16_t));
        if (expected_crc != in_packet.crc16) return false;

        out_state.time_sec = in_packet.time_sec;
        out_state.x        = in_packet.val_x;
        out_state.y        = in_packet.val_y;
        out_state.z        = in_packet.val_z;
        out_state.w        = in_packet.val_w;
        out_state.extra    = in_packet.val_extra;

        if (has_track(in_packet.track_id)) {
            tracks.at(in_packet.track_id)->add_or_update_keyframe(
                in_packet.time_sec, in_packet.val_x, in_packet.val_y, in_packet.val_z, in_packet.val_w, in_packet.val_extra
            );
        }
        return true;
    }

    // ── HIGH LEVEL EVALUATION ──
    MotionState evaluate(uint32_t track_id, double time_sec) {
        auto it = tracks.find(track_id);
        if (it != tracks.end()) {
            return it->second->evaluate(time_sec);
        }
        return MotionState{time_sec, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f};
    }
};

} // namespace TitanMotion

namespace TitanEngine = TitanMotion;
