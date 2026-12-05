// 🐬 DOLPHIN VIDEO STUDIO PRO — TITAN MOTION ENGINE BACKEND (v2.0)
// High-throughput 16-Bit C++20 Catmull-Rom Spline & Everest Bus 0x5442
#include "dolphin_runtime.hpp"
#include "runtime/titan_motion_engine.hpp"
#include "runtime/titan_geometry_engine.hpp"
#include "runtime/titan_typography_engine.hpp"
#include "runtime/titan_color_engine.hpp"
#include "runtime/titan_audio_engine.hpp"
#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <memory>

static std::shared_ptr<TitanMotion::TitanMotionEngine> g_engine = std::make_shared<TitanMotion::TitanMotionEngine>();
static std::shared_ptr<TitanGeometry::TitanGeometryEngine> g_geo_engine = std::make_shared<TitanGeometry::TitanGeometryEngine>();
static std::shared_ptr<TitanTypography::TitanTypographyEngine> g_typo_engine = std::make_shared<TitanTypography::TitanTypographyEngine>();
static std::shared_ptr<TitanColor::TitanColorEngine> g_color_engine = std::make_shared<TitanColor::TitanColorEngine>();
static std::shared_ptr<TitanAudio::TitanAudioEngine> g_audio_engine = std::make_shared<TitanAudio::TitanAudioEngine>();

static inline std::string escape_json_string(const std::string& input) {
    std::ostringstream ss;
    for (char c : input) {
        if (c == '"') ss << "\\\"";
        else if (c == '\\') ss << "\\\\";
        else if (c == '\b') ss << "\\b";
        else if (c == '\f') ss << "\\f";
        else if (c == '\n') ss << "\\n";
        else if (c == '\r') ss << "\\r";
        else if (c == '\t') ss << "\\t";
        else ss << c;
    }
    return ss.str();
}

int main() {
    dolphin_init();
    dolphin_println(var("========================================================="));
    dolphin_println(var(" 🐬 DOLPHIN VIDEO STUDIO PRO — TITAN MOTION ENGINE v2.0  "));
    dolphin_println(var(" 🦚 120 FPS Spline Core | Everest Bus 0x5442 | Port 8080 "));
    dolphin_println(var("========================================================="));

    var sys = DolphinSystem.all();
    dolphin_println(var("🧠 System Silicon: ") + sys["chip"]["formatted"]);

    // Wire Everest Bus 0x5442 Hardware Registers to Typo, Color & Motion Engines
    g_geo_engine->set_everest_register_callback([](uint16_t reg_addr, float val) {
        if (reg_addr >= 0x4200 && reg_addr <= 0x423F) {
            g_typo_engine->dispatch_everest_register(reg_addr, val);
        } else if (reg_addr >= 0x4120 && reg_addr <= 0x4126) {
            g_color_engine->dispatch_everest_register(reg_addr, val);
        } else if (reg_addr >= 0x4100 && reg_addr <= 0x411F) {
            // Spatial / Motion Registers: 0x4101 (Scale), 0x4102 (Rotation), 0x4103 (PosX), 0x4104 (PosY), 0x4105 (Opacity)
            auto node = g_geo_engine->get_or_create_node("active_node");
            if (reg_addr == 0x4101) { node->scale.x = val / 100.0f; node->scale.y = val / 100.0f; }
            else if (reg_addr == 0x4102) { node->rotation_deg = val; }
            else if (reg_addr == 0x4103) { node->position.x = val; }
            else if (reg_addr == 0x4104) { node->position.y = val; }
            else if (reg_addr == 0x4105) { node->opacity = val / 100.0f; }
        } else if (reg_addr >= 0x4000 && reg_addr <= 0x400F) {
            // Master Timeline & Transport Registers: 0x4001 (Play/Pause), 0x4002 (Playhead ms), 0x4003 (Master Volume), 0x4004 (Active Tool)
            if (reg_addr == 0x4002) {
                // Playhead scrub sync in milliseconds
            } else if (reg_addr == 0x4003) {
                g_audio_engine->dispatch_everest_register(reg_addr, val);
            }
        } else if (reg_addr == 0x4300 || (reg_addr >= 0x3100 && reg_addr <= 0x310F) || (reg_addr >= 0x4310 && reg_addr <= 0x431F)) {
            // Audio DSP Micro-Bus: 0x4300 (Master Output), 0x3100-0x3109 (Bands), 0x4310-0x4319 (Freqs)
            g_audio_engine->dispatch_everest_register(reg_addr, val);
        }
    });

    var server = DolphinHttp.Server();
    server.serve_static(var("D:/dolphin-video-editor/public"));
    server.cors(var(true));

    // ── 1. Root / Studio Application ──
    server.get(var("/"), var([](const std::vector<var>& args) mutable -> var {
        var res = args.size() > 1 ? args[1] : var();
        std::ifstream file("D:/dolphin-video-editor/views/index.html", std::ios::binary);
        if (file.is_open()) {
            std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
            auto replace_all = [](std::string& str, const std::string& from, const std::string& to) {
                size_t start_pos = 0;
                while((start_pos = str.find(from, start_pos)) != std::string::npos) {
                    str.replace(start_pos, from.length(), to);
                    start_pos += to.length();
                }
            };
            replace_all(content, "{{ project_name }}", "Danphe 4K Master Cinema");
            replace_all(content, "{{ fps }}", "60.00 FPS");
            replace_all(content, "{{ nepali_date }}", "२०८३ भाद्र २७");
            replace_all(content, "{{ memory_usage }}", "8.4 MB");
            res.html(var(content));
        } else {
            res.status(var(404));
            res.send(var("views/index.html not found"));
        }
        return var();
    }));

    // ── 1.2 Clean Canvas Studio with Titan Binary Relay: GET /editor ──
    server.get(var("/editor"), var([](const std::vector<var>& args) mutable -> var {
        var res = args.size() > 1 ? args[1] : var();
        std::ifstream file("views/editor.html", std::ios::binary);
        if (file.is_open()) {
            std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
            res.html(var(content));
        } else {
            res.status(var(404));
            res.send(var("views/editor.html not found"));
        }
        return var();
    }));

    // ── 1.1 Status Dashboard ──
    server.get(var("/api/dashboard"), var([](const std::vector<var>& args) mutable -> var {
        var res = args.size() > 1 ? args[1] : var();
        std::ostringstream ss;
        ss << "<!DOCTYPE html><html><head><meta charset='utf-8'><title>🐬 Dolphin Titan Motion Engine v2.0</title>"
           << "<style>body{background:#0b0f19;color:#e2e8f0;font-family:system-ui,sans-serif;padding:40px;line-height:1.6}"
           << "h1{color:#38bdf8;margin:0 0 10px} .badge{display:inline-block;padding:4px 10px;background:#0369a1;color:#fff;border-radius:4px;font-size:12px;font-weight:bold;margin-right:6px}"
           << ".card{background:#131d31;border:1px solid #1e293b;border-radius:8px;padding:20px;margin-top:20px}"
           << "pre{background:#080c14;padding:12px;border-radius:6px;color:#a5f3fc;font-size:13px;overflow-x:auto}"
           << "</style></head><body>"
           << "<h1>🐬 Dolphin Video Studio Pro</h1>"
           << "<span class='badge'>EVEREST BUS 0x5442</span> <span class='badge' style='background:#16a34a'>TITAN MOTION CORE v2.0</span>"
           << "<div class='card'>"
           << "<h3>🚀 Native C++20 Motion Engine Online</h3>"
           << "<p>16-Bit C2 Continuous Catmull-Rom Cubic Spline & Holt-Winters Jitter Filter active on port 8080.</p>"
           << "<p>Active Motion Tracks: <strong>" << g_engine->track_count() << "</strong></p>"
           << "<pre>GET  /api/status\nPOST /api/motion/keyframe\nPOST /api/motion/keyframes/batch\nGET  /api/motion/evaluate?track_id=1&time=2.5\nGET  /api/motion/tracks</pre>"
           << "</div></body></html>";
        res.html(var(ss.str()));
        return var();
    }));

    // ── 2. Health / System Status ──
    server.get(var("/api/status"), var([](const std::vector<var>& args) mutable -> var {
        var res = args.size() > 1 ? args[1] : var();
        var mem = DolphinSystem.memory();
        var cpu = DolphinSystem.cpu();
        std::ostringstream ss;
        ss << "{\"status\":\"ONLINE\",\"engine\":\"Dolphin Titan Motion Engine\",\"version\":\"2.0\",\"bus_protocol\":\"0x5442\","
           << "\"active_tracks\":" << g_engine->track_count() << ","
           << "\"ram\":\"" << mem["formatted"].toString() << "\","
           << "\"cpu\":\"" << cpu["formatted"].toString() << "\"}";
        res.json(var(ss.str()));
        return var();
    }));

    // ── 3. Add or Update Keyframe: POST /api/motion/keyframe ──
    server.post(var("/api/motion/keyframe"), var([](const std::vector<var>& args) mutable -> var {
        var req = args.size() > 0 ? args[0] : var();
        var res = args.size() > 1 ? args[1] : var();
        var b = req["body"];

        uint32_t track_id = !b["track_id"].isNull() ? (uint32_t)b["track_id"].toInt() : 1;
        int domain_id = !b["domain"].isNull() ? (int)b["domain"].toInt() : 0;
        double t = b["time"].toDouble();
        float x = (float)b["x"].toDouble();
        float y = (float)b["y"].toDouble();
        float scale = !b["scale"].isNull() ? (float)b["scale"].toDouble() : 100.0f;
        float rot = !b["rotation"].isNull() ? (float)b["rotation"].toDouble() : 0.0f;
        float op = !b["opacity"].isNull() ? (float)b["opacity"].toDouble() : 1.0f;
        std::string label = !b["label"].isNull() ? b["label"].toString() : "";

        TitanMotion::MotionDomain domain = static_cast<TitanMotion::MotionDomain>(domain_id);
        auto& track = g_engine->get_or_create_track(track_id, domain);
        const auto& kf = track.add_or_update_keyframe(t, x, y, scale, rot, op, label);

        std::cout << " [Titan Core] Keyframe " << kf.label << " recorded for Track #" << track_id 
                  << " @ " << t << "s (x=" << x << ", y=" << y << ", scale=" << scale << "%)" << std::endl;

        std::ostringstream ss;
        ss << "{\"status\":\"OK\",\"track_id\":" << track_id << ",\"keyframe_count\":" << track.keyframe_count()
           << ",\"label\":\"" << kf.label << "\",\"time\":" << kf.time_sec << "}";
        res.json(var(ss.str()));
        return var();
    }));

    // ── 4. Batch Keyframes Ingestion: POST /api/motion/keyframes/batch ──
    server.post(var("/api/motion/keyframes/batch"), var([](const std::vector<var>& args) mutable -> var {
        var req = args.size() > 0 ? args[0] : var();
        var res = args.size() > 1 ? args[1] : var();
        var b = req["body"];

        uint32_t track_id = !b["track_id"].isNull() ? (uint32_t)b["track_id"].toInt() : 1;
        int domain_id = !b["domain"].isNull() ? (int)b["domain"].toInt() : 0;
        TitanMotion::MotionDomain domain = static_cast<TitanMotion::MotionDomain>(domain_id);
        auto& track = g_engine->get_or_create_track(track_id, domain);

        if (b["keyframes"].isArray()) {
            track.clear_keyframes();
            auto kfs = b["keyframes"];
            int total = (int)kfs.length().toInt();
            for (int i = 0; i < total; i++) {
                var k = kfs[i];
                double t = k["time"].toDouble();
                float x = (float)k["x"].toDouble();
                float y = (float)k["y"].toDouble();
                float scale = !k["scale"].isNull() ? (float)k["scale"].toDouble() : 100.0f;
                float rot = !k["rotation"].isNull() ? (float)k["rotation"].toDouble() : 0.0f;
                float op = !k["opacity"].isNull() ? (float)k["opacity"].toDouble() : 1.0f;
                std::string label = !k["label"].isNull() ? k["label"].toString() : "";
                track.add_or_update_keyframe(t, x, y, scale, rot, op, label);
            }
        }

        std::ostringstream ss;
        ss << "{\"status\":\"OK\",\"track_id\":" << track_id << ",\"keyframe_count\":" << track.keyframe_count() << "}";
        res.json(var(ss.str()));
        return var();
    }));

    // ── 5. Evaluate Spline State: GET /api/motion/evaluate ──
    server.get(var("/api/motion/evaluate"), var([](const std::vector<var>& args) mutable -> var {
        var req = args.size() > 0 ? args[0] : var();
        var res = args.size() > 1 ? args[1] : var();
        var q = req["query"];

        uint32_t track_id = !q["track_id"].isNull() ? (uint32_t)q["track_id"].toInt() : 1;
        double t = !q["time"].isNull() ? q["time"].toDouble() : 0.0;

        TitanMotion::MotionState s = g_engine->evaluate(track_id, t);

        std::ostringstream ss;
        ss << std::fixed << std::setprecision(4);
        ss << "{\"status\":\"OK\",\"track_id\":" << track_id << ",\"time\":" << t
           << ",\"x\":" << s.x << ",\"y\":" << s.y << ",\"scale\":" << s.z
           << ",\"rotation\":" << s.w << ",\"opacity\":" << s.extra
           << ",\"velocity_x\":" << s.vel_x << ",\"velocity_y\":" << s.vel_y << "}";
        res.json(var(ss.str()));
        return var();
    }));


    // ── 6. Get All Motion Tracks & Spline Data: GET /api/motion/tracks ──
    server.get(var("/api/motion/tracks"), var([](const std::vector<var>& args) mutable -> var {
        var res = args.size() > 1 ? args[1] : var();
        std::string json_str = g_engine->to_json();
        res.json(var(json_str));
        return var();
    }));

    // ── 7. Timeline Action proxy compatibility: POST /api/timeline/action ──
    server.post(var("/api/timeline/action"), var([](const std::vector<var>& args) mutable -> var {
        var req = args.size() > 0 ? args[0] : var();
        var res = args.size() > 1 ? args[1] : var();
        var b = req["body"];
        std::string action = !b["action"].isNull() ? b["action"].toString() : "timeline";
        std::ostringstream ss;
        ss << "{\"status\":\"OK\",\"action\":\"" << action << "\",\"titan_engine\":\"0x5442\"}";
        res.json(var(ss.str()));
        return var();
    }));

    // ── 8. Universal Geometry Engine: Set/Update Spatial Node: POST /api/geometry/node ──
    server.post(var("/api/geometry/node"), var([](const std::vector<var>& args) mutable -> var {
        var req = args.size() > 0 ? args[0] : var();
        var res = args.size() > 1 ? args[1] : var();
        var b = req["body"];

        std::string id = !b["id"].isNull() ? b["id"].toString() : "node_default";
        std::string name = !b["name"].isNull() ? b["name"].toString() : id;

        auto node = g_geo_engine->get_or_create_node(id, name);
        if (!b["x"].isNull()) node->position.x = (float)b["x"].toDouble();
        if (!b["y"].isNull()) node->position.y = (float)b["y"].toDouble();
        if (!b["width"].isNull()) node->base_bounds.width = (float)b["width"].toDouble();
        if (!b["height"].isNull()) node->base_bounds.height = (float)b["height"].toDouble();
        if (!b["bound_x"].isNull()) node->base_bounds.x = (float)b["bound_x"].toDouble();
        if (!b["bound_y"].isNull()) node->base_bounds.y = (float)b["bound_y"].toDouble();
        if (!b["scale_x"].isNull()) node->scale.x = (float)b["scale_x"].toDouble();
        if (!b["scale_y"].isNull()) node->scale.y = (float)b["scale_y"].toDouble();
        if (!b["rotation"].isNull()) node->rotation_deg = (float)b["rotation"].toDouble();
        if (!b["opacity"].isNull()) node->opacity = (float)b["opacity"].toDouble();
        if (!b["crop_left"].isNull()) node->crop.left = (float)b["crop_left"].toDouble();
        if (!b["crop_right"].isNull()) node->crop.right = (float)b["crop_right"].toDouble();
        if (!b["crop_top"].isNull()) node->crop.top = (float)b["crop_top"].toDouble();
        if (!b["crop_bottom"].isNull()) node->crop.bottom = (float)b["crop_bottom"].toDouble();

        res.json(var(node->to_json()));
        return var();
    }));

    // ── 9. Universal Geometry Engine: List All Nodes: GET /api/geometry/nodes ──
    server.get(var("/api/geometry/nodes"), var([](const std::vector<var>& args) mutable -> var {
        var res = args.size() > 1 ? args[1] : var();
        res.json(var(g_geo_engine->export_all_nodes_json()));
        return var();
    }));

    // ── 10. Universal Geometry Engine: 8-Handle Hit-Test: POST /api/geometry/hit-test ──
    server.post(var("/api/geometry/hit-test"), var([](const std::vector<var>& args) mutable -> var {
        var req = args.size() > 0 ? args[0] : var();
        var res = args.size() > 1 ? args[1] : var();
        var b = req["body"];

        float px = (float)b["x"].toDouble();
        float py = (float)b["y"].toDouble();
        TitanGeometry::GizmoHandle handle = TitanGeometry::GizmoHandle::NONE;
        auto hit_node = g_geo_engine->hit_test_point({ px, py }, &handle);

        std::ostringstream ss;
        if (hit_node) {
            auto local = hit_node->screen_to_local({ px, py });
            const char* handle_name = "NONE";
            switch (handle) {
                case TitanGeometry::GizmoHandle::INSIDE_BODY: handle_name = "INSIDE_BODY"; break;
                case TitanGeometry::GizmoHandle::TOP_LEFT:    handle_name = "TOP_LEFT"; break;
                case TitanGeometry::GizmoHandle::TOP_MID:     handle_name = "TOP_MID"; break;
                case TitanGeometry::GizmoHandle::TOP_RIGHT:   handle_name = "TOP_RIGHT"; break;
                case TitanGeometry::GizmoHandle::MID_RIGHT:   handle_name = "MID_RIGHT"; break;
                case TitanGeometry::GizmoHandle::BOT_RIGHT:   handle_name = "BOT_RIGHT"; break;
                case TitanGeometry::GizmoHandle::BOT_MID:     handle_name = "BOT_MID"; break;
                case TitanGeometry::GizmoHandle::BOT_LEFT:    handle_name = "BOT_LEFT"; break;
                case TitanGeometry::GizmoHandle::MID_LEFT:    handle_name = "MID_LEFT"; break;
                case TitanGeometry::GizmoHandle::ROTATE_STEM: handle_name = "ROTATE_STEM"; break;
                default: break;
            }
            ss << "{\"status\":\"OK\",\"hit\":true,\"node_id\":\"" << hit_node->id
               << "\",\"handle\":" << (int)handle << ",\"handle_name\":\"" << handle_name << "\""
               << ",\"local_x\":" << local.x << ",\"local_y\":" << local.y << "}";
        } else {
            ss << "{\"status\":\"OK\",\"hit\":false,\"handle\":0,\"handle_name\":\"NONE\"}";
        }
        res.json(var(ss.str()));
        return var();
    }));

    // ── 11. Universal Geometry Engine: Everest Bus / SCADA Tag Binding & Dispatch: POST /api/geometry/plc-tag & /api/geometry/everest-tag ──
    auto everest_tag_handler = [](const std::vector<var>& args) mutable -> var {
        var req = args.size() > 0 ? args[0] : var();
        var res = args.size() > 1 ? args[1] : var();
        var b = req["body"];

        std::string action = !b["action"].isNull() ? b["action"].toString() : "dispatch";
        if (action == "bind") {
            std::string node_id = !b["node_id"].isNull() ? b["node_id"].toString() : "";
            auto node = g_geo_engine->get_or_create_node(node_id);
            TitanGeometry::EverestRegisterBinding binding;
            binding.tag_name = !b["tag_name"].isNull() ? b["tag_name"].toString() : "TAG";
            binding.register_addr = (uint16_t)b["register_addr"].toInt();
            binding.raw_min = (float)b["raw_min"].toDouble();
            binding.raw_max = (float)b["raw_max"].toDouble();
            binding.target_min = (float)b["target_min"].toDouble();
            binding.target_max = (float)b["target_max"].toDouble();
            binding.transform_type = static_cast<TitanGeometry::EverestTransformType>(b["transform_type"].toInt());
            node->tag_bindings.push_back(binding);

            res.json(var("{\"status\":\"OK\",\"action\":\"bound\",\"tag\":\"" + binding.tag_name + "\",\"protocol\":\"EVEREST_BUS_0x5442\"}"));
        } else {
            uint16_t reg = (uint16_t)b["register_addr"].toInt();
            float val = (float)b["value"].toDouble();
            g_geo_engine->dispatch_everest_register(reg, val);
            res.json(var("{\"status\":\"OK\",\"action\":\"dispatched\",\"register\":" + std::to_string(reg) + ",\"protocol\":\"EVEREST_BUS_0x5442\"}"));
        }
        return var();
    };

    server.post(var("/api/geometry/plc-tag"), var(everest_tag_handler));
    server.post(var("/api/geometry/everest-tag"), var(everest_tag_handler));

    // ── 11.1 Typography Rich Text Evaluation & Code Generator: POST /api/typography/evaluate ──
    server.post(var("/api/typography/evaluate"), var([](const std::vector<var>& args) mutable -> var {
        var req = args.size() > 0 ? args[0] : var();
        var res = args.size() > 1 ? args[1] : var();
        var b = req["body"];

        uint32_t clip_id = !b["clip_id"].isNull() ? (uint32_t)b["clip_id"].toInt() : 1;
        auto& block = g_typo_engine->get_or_create_block(clip_id);

        if (b["spans"].isArray()) {
            block.clear();
            var spans_arr = b["spans"];
            int sz = spans_arr.size().toInt();
            for (int i = 0; i < sz; ++i) {
                var s = spans_arr[i];
                TitanTypography::TextSpan span;
                span.text = !s["text"].isNull() ? s["text"].toString() : "";
                span.tag = TitanTypography::string_to_tag(!s["tag"].isNull() ? s["tag"].toString() : "span");
                span.font_size = !s["font_size"].isNull() ? (float)s["font_size"].toDouble() : 64.0f;
                span.tracking = !s["tracking"].isNull() ? (float)s["tracking"].toDouble() : 0.0f;
                span.stroke_width = !s["stroke_width"].isNull() ? (float)s["stroke_width"].toDouble() : 0.0f;
                span.extrude_depth = !s["extrude_depth"].isNull() ? (float)s["extrude_depth"].toDouble() : 0.0f;
                span.flags = !s["flags"].isNull() ? (uint32_t)s["flags"].toInt() : 0;
                span.font_family = !s["font_family"].isNull() ? s["font_family"].toString() : "Montserrat";
                if (!s["color"].isNull()) span.color = TitanTypography::ColorRGBA::from_hex(s["color"].toString());
                if (!s["stroke_color"].isNull()) span.stroke_color = TitanTypography::ColorRGBA::from_hex(s["stroke_color"].toString());
                if (s["gradient_colors"].isArray()) {
                    var gc = s["gradient_colors"];
                    int gsz = gc.size().toInt();
                    for (int j = 0; j < gsz; ++j) span.gradient_colors.push_back(gc[j].toString());
                }
                block.add_span(span);
            }
        }

        std::string html_out = block.to_html();
        std::string css_out = block.to_css();
        std::string tw_out = block.to_tailwind();

        std::ostringstream ss;
        ss << "{\"status\":\"OK\",\"clip_id\":" << clip_id
           << ",\"spans_count\":" << block.spans.size()
           << ",\"html\":\"" << escape_json_string(html_out) << "\""
           << ",\"css\":\"" << escape_json_string(css_out) << "\""
           << ",\"tailwind\":\"" << escape_json_string(tw_out) << "\"}";
        res.json(var(ss.str()));
        return var();
    }));

    // ── 11.2 Hollywood Color Grading Evaluation: POST /api/color/grade ──
    server.post(var("/api/color/grade"), var([](const std::vector<var>& args) mutable -> var {
        var req = args.size() > 0 ? args[0] : var();
        var res = args.size() > 1 ? args[1] : var();
        var b = req["body"];

        uint32_t clip_id = !b["clip_id"].isNull() ? (uint32_t)b["clip_id"].toInt() : 1;
        auto& grade = g_color_engine->get_or_create_grade(clip_id);

        if (!b["exposure"].isNull()) grade.exposure = (float)b["exposure"].toDouble();
        if (!b["contrast"].isNull()) grade.contrast = (float)b["contrast"].toDouble();
        if (!b["saturation"].isNull()) grade.saturation = (float)b["saturation"].toDouble();
        if (!b["temperature"].isNull()) grade.temperature = (float)b["temperature"].toDouble();
        if (!b["tint"].isNull()) grade.tint = (float)b["tint"].toDouble();
        if (!b["highlights"].isNull()) grade.highlights = (float)b["highlights"].toDouble();
        if (!b["shadows"].isNull()) grade.shadows = (float)b["shadows"].toDouble();

        std::string css_filter = grade.to_css_filter();

        std::ostringstream ss;
        ss << "{\"status\":\"OK\",\"clip_id\":" << clip_id
           << ",\"css_filter\":\"" << escape_json_string(css_filter) << "\""
           << ",\"exposure\":" << grade.exposure
           << ",\"temperature\":" << grade.temperature << "}";
        res.json(var(ss.str()));
        return var();
    }));

    // ── 11.3 Titan Audio DSP Studio Engine: GET & POST /api/audio/dsp ──
    server.get(var("/api/audio/dsp"), var([](const std::vector<var>& args) mutable -> var {
        var res = args.size() > 1 ? args[1] : var();
        res.json(var(g_audio_engine->to_json()));
        return var();
    }));

    server.post(var("/api/audio/dsp"), var([](const std::vector<var>& args) mutable -> var {
        var req = args.size() > 0 ? args[0] : var();
        var res = args.size() > 1 ? args[1] : var();
        var b = req["body"];

        // 1. Single 16-Bit Consolidated Register
        if (!b["output_register"].isNull()) {
            uint16_t w = (uint16_t)b["output_register"].toInt();
            g_audio_engine->unpack_output_register(w);
        }

        // 2. Preset Selection
        if (!b["preset"].isNull()) {
            g_audio_engine->apply_preset(b["preset"].toString());
        }

        // 3. Master Volume (0.0 to 2.0 or 0 to 100%)
        if (!b["master_volume"].isNull()) {
            float v = (float)b["master_volume"].toDouble();
            if (v > 2.0f) v /= 100.0f;
            g_audio_engine->set_master_volume(v);
        }

        // 4. Master Preamp Gain (0 to 200)
        if (!b["master_gain"].isNull()) {
            g_audio_engine->set_master_gain((uint8_t)b["master_gain"].toInt());
        }

        // 5. Bypass & 3D Spatial Flags
        if (!b["bypassed"].isNull()) {
            g_audio_engine->set_bypassed(b["bypassed"].toBool());
        }
        if (!b["surround_3d"].isNull()) {
            g_audio_engine->set_surround_3d(b["surround_3d"].toBool());
        }

        // 6. 10-Band Gains Array
        if (b["bands"].isArray()) {
            var bands_arr = b["bands"];
            int sz = (int)bands_arr.length().toInt();
            for (int i = 0; i < sz && i < 10; ++i) {
                g_audio_engine->set_band_gain(i, (float)bands_arr[i].toDouble());
            }
        }

        // 7. 10-Band Tunable Frequencies Array
        if (b["frequencies"].isArray()) {
            var freqs_arr = b["frequencies"];
            int sz = (int)freqs_arr.length().toInt();
            for (int i = 0; i < sz && i < 10; ++i) {
                g_audio_engine->set_band_frequency(i, (float)freqs_arr[i].toDouble());
            }
        }

        res.json(var(g_audio_engine->to_json()));
        return var();
    }));

    // ── 11.4 Titan Audio DSP Frequency Evaluation: GET /api/audio/evaluate ──
    server.get(var("/api/audio/evaluate"), var([](const std::vector<var>& args) mutable -> var {
        var req = args.size() > 0 ? args[0] : var();
        var res = args.size() > 1 ? args[1] : var();
        var q = req["query"];

        float f = !q["freq"].isNull() ? (float)q["freq"].toDouble() : 1000.0f;
        float total_gain = g_audio_engine->evaluate_total_gain_db_at(f);

        std::ostringstream ss;
        ss << std::fixed << std::setprecision(2);
        ss << "{\"status\":\"OK\",\"frequency\":" << f
           << ",\"gain_db\":" << total_gain
           << ",\"bypassed\":" << (g_audio_engine->is_bypassed() ? "true" : "false")
           << ",\"output_register\":\"0x" << std::hex << std::uppercase << g_audio_engine->pack_output_register() << std::dec << "\"}";
        res.json(var(ss.str()));
        return var();
    }));

    // ── 11.5 Titan Audio 2-Wire Serial Hardware Bridge: POST /api/audio/2wire ──
    server.post(var("/api/audio/2wire"), var([](const std::vector<var>& args) mutable -> var {
        var req = args.size() > 0 ? args[0] : var();
        var res = args.size() > 1 ? args[1] : var();
        var b = req["body"];

        uint8_t dev_addr = !b["device_addr"].isNull() ? (uint8_t)b["device_addr"].toInt() : 0x4A;
        uint16_t reg_addr = !b["reg_addr"].isNull() ? (uint16_t)b["reg_addr"].toInt() : 0x4300;
        uint16_t data_word = !b["data_word"].isNull() ? (uint16_t)b["data_word"].toInt() : 0;

        bool ack = g_audio_engine->send_2wire_packet(dev_addr, reg_addr, data_word);
        uint16_t out_reg = g_audio_engine->pack_output_register();

        std::ostringstream ss;
        ss << "{\"status\":\"OK\",\"ack\":" << (ack ? "true" : "false")
           << ",\"device_addr\":\"0x" << std::hex << (int)dev_addr << "\""
           << ",\"reg_addr\":\"0x" << reg_addr << "\""
           << ",\"output_register\":\"0x" << out_reg << std::dec << "\""
           << ",\"master_gain\":" << (int)g_audio_engine->get_master_gain() << "}";
        res.json(var(ss.str()));
        return var();
    }));


    // ── 12. Titan-to-Titan TCP Relay Direct Binary Frame Ingestion: POST /api/geometry/titan-relay ──
    server.post(var("/api/geometry/titan-relay"), var([](const std::vector<var>& args) mutable -> var {
        var req = args.size() > 0 ? args[0] : var();
        var res = args.size() > 1 ? args[1] : var();
        var b = req["body"];

        auto extract_bytes = [](const var& body) -> std::vector<uint8_t> {
            std::vector<uint8_t> result;
            if (body.isNull()) return result;
            std::string s = body.toString();
            if (s.empty()) return result;

            // 1. Direct binary packet (starts with 0x54 0x42)
            if (s.size() >= 24 && (uint8_t)s[0] == 0x54 && (uint8_t)s[1] == 0x42) {
                result.assign(reinterpret_cast<const uint8_t*>(s.data()), reinterpret_cast<const uint8_t*>(s.data()) + s.size());
                return result;
            }

            // 2. JSON object with "hex" field
            std::string hex_candidate = "";
            try {
                if (!body["hex"].isNull()) {
                    hex_candidate = body["hex"].toString();
                }
            } catch (...) {}

            // 3. Raw JSON string search fallback for "hex":"..."
            if (hex_candidate.empty()) {
                size_t p = s.find("\"hex\":");
                if (p == std::string::npos) p = s.find("\"hex\" :");
                if (p != std::string::npos) {
                    size_t q1 = s.find("\"", p + 6);
                    if (q1 != std::string::npos) {
                        size_t q2 = s.find("\"", q1 + 1);
                        if (q2 != std::string::npos) {
                            hex_candidate = s.substr(q1 + 1, q2 - q1 - 1);
                        }
                    }
                } else if (s.size() >= 48 && s.find_first_not_of("0123456789abcdefABCDEF") == std::string::npos) {
                    hex_candidate = s;
                }
            }

            // Decode hex string if found
            if (!hex_candidate.empty()) {
                result.reserve(hex_candidate.length() / 2);
                for (size_t i = 0; i + 1 < hex_candidate.length(); i += 2) {
                    std::string byte_str = hex_candidate.substr(i, 2);
                    uint8_t byte = (uint8_t)std::strtoul(byte_str.c_str(), nullptr, 16);
                    result.push_back(byte);
                }
            }
            return result;
        };

        std::vector<uint8_t> bytes = extract_bytes(b);
        size_t processed = 0;
        if (!bytes.empty()) {
            processed = g_geo_engine->feed_titan_tcp_bytes(bytes.data(), bytes.size());
        }

        std::ostringstream ss;
        ss << "{\"status\":\"OK\",\"frames_processed\":" << processed 
           << ",\"protocol\":\"0x5442\",\"transport\":\"TITAN_TCP_RELAY\"}";
        res.json(var(ss.str()));
        return var();
    }));

    // ── 12.1 Titan Binary Bus HTTP Bridge: POST /api/titan/bus ──
    server.post(var("/api/titan/bus"), var([](const std::vector<var>& args) mutable -> var {
        var req = args.size() > 0 ? args[0] : var();
        var res = args.size() > 1 ? args[1] : var();
        var b = req["body"];

        auto extract_bytes = [](const var& body) -> std::vector<uint8_t> {
            std::vector<uint8_t> result;
            if (body.isNull()) return result;
            std::string s = body.toString();
            if (s.empty()) return result;

            if (s.size() >= 24 && (uint8_t)s[0] == 0x54 && (uint8_t)s[1] == 0x42) {
                result.assign(reinterpret_cast<const uint8_t*>(s.data()), reinterpret_cast<const uint8_t*>(s.data()) + s.size());
                return result;
            }

            std::string hex_candidate = "";
            try {
                if (!body["hex"].isNull()) hex_candidate = body["hex"].toString();
            } catch (...) {}

            if (hex_candidate.empty()) {
                size_t p = s.find("\"hex\":");
                if (p == std::string::npos) p = s.find("\"hex\" :");
                if (p != std::string::npos) {
                    size_t q1 = s.find("\"", p + 6);
                    if (q1 != std::string::npos) {
                        size_t q2 = s.find("\"", q1 + 1);
                        if (q2 != std::string::npos) hex_candidate = s.substr(q1 + 1, q2 - q1 - 1);
                    }
                } else if (s.size() >= 48 && s.find_first_not_of("0123456789abcdefABCDEF") == std::string::npos) {
                    hex_candidate = s;
                }
            }

            if (!hex_candidate.empty()) {
                result.reserve(hex_candidate.length() / 2);
                for (size_t i = 0; i + 1 < hex_candidate.length(); i += 2) {
                    std::string byte_str = hex_candidate.substr(i, 2);
                    uint8_t byte = (uint8_t)std::strtoul(byte_str.c_str(), nullptr, 16);
                    result.push_back(byte);
                }
            }
            return result;
        };

        std::vector<uint8_t> bytes = extract_bytes(b);
        size_t processed = 0;
        if (!bytes.empty()) {
            processed = g_geo_engine->feed_titan_tcp_bytes(bytes.data(), bytes.size());
        }

        std::ostringstream ss;
        ss << "{\"status\":\"OK\",\"frames_processed\":" << processed 
           << ",\"protocol\":\"0x5442\",\"bus\":\"TITAN_BINARY_HIGHWAY\"}";
        res.json(var(ss.str()));
        return var();
    }));

    // ── 13. Native WebSocket / TCP Relay Core on Port 9092 ──
    var ws_server = WebSocket.Server();
    ws_server.on(var("connection"), var([](const std::vector<var>& args) mutable -> var {
        var ws = args[0];
        std::cout << "⚡ [Titan WebSocket] Client connected to 0x5442 Binary Relay!" << std::endl;
        ws.on(var("message"), var([](const std::vector<var>& msg_args) mutable -> var {
            std::string payload = msg_args[0].toString();
            if (!payload.empty()) {
                g_geo_engine->feed_titan_tcp_bytes((const uint8_t*)payload.data(), payload.size());
            }
            return var();
        }));
        return var();
    }));
    ws_server.listen(var(9092));

    dolphin_println(var("⚡ [✓] Titan Motion Engine Server listening on http://127.0.0.1:8080"));
    dolphin_println(var("⚡ [✓] Titan Binary WebSocket Relay listening on ws://127.0.0.1:9092"));
    server.listen(var(8080));
    DolphinRuntime::EventLoop::instance().run();
    return 0;
}



