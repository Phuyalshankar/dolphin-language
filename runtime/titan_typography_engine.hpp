#pragma once
// 🐬 TITAN TYPOGRAPHY ENGINE (v2.0)
// High-performance Rich Text Hierarchy & Vector Typography Core
// Everest Bus 0x5442 (Registers 0x4200 - 0x423F)
// Dual Pipeline: Danphe-3 / ThorVG Bytecode + Semantic HTML5 / Tailwind CSS
#include <string>
#include <vector>
#include <cmath>
#include <sstream>
#include <iomanip>
#include <cstdint>
#include <algorithm>
#include <unordered_map>

namespace TitanTypography {

    // ── 0. BITMASK FLAGS FOR REG 0x4210 ─────────────────────────────────────────
    enum TypoFlags : uint32_t {
        TYPO_BOLD              = 1 << 0,  // Bit 0: Bold
        TYPO_ITALIC            = 1 << 1,  // Bit 1: Italic
        TYPO_ALL_CAPS          = 1 << 2,  // Bit 2: All-Caps
        TYPO_UNDERLINE         = 1 << 3,  // Bit 3: Underline
        TYPO_LINE_THROUGH      = 1 << 4,  // Bit 4: Strikethrough
        TYPO_NEON_GLOW         = 1 << 6,  // Bit 6: Neon / Glow
        TYPO_EXTRUDE_3D        = 1 << 7,  // Bit 7: 3D Extrusion
        TYPO_METALLIC_GRADIENT = 1 << 8,  // Bit 8: Metallic / Gradient Fill
        TYPO_KARAOKE_ACTIVE    = 1 << 9,  // Bit 9: Karaoke dynamic active highlight
        TYPO_CURVED_ARC        = 1 << 10  // Bit 10: Circular curve bend
    };

    // ── 1. COLOR RGBA HELPER ───────────────────────────────────────────────────
    struct ColorRGBA {
        uint8_t r = 255;
        uint8_t g = 255;
        uint8_t b = 255;
        uint8_t a = 255;

        static ColorRGBA from_hex(const std::string& hex) {
            ColorRGBA c;
            if (hex.empty()) return c;
            std::string clean = hex;
            if (clean[0] == '#') clean = clean.substr(1);
            if (clean.length() == 3) {
                c.r = (uint8_t)(std::stoi(clean.substr(0, 1) + clean.substr(0, 1), nullptr, 16));
                c.g = (uint8_t)(std::stoi(clean.substr(1, 1) + clean.substr(1, 1), nullptr, 16));
                c.b = (uint8_t)(std::stoi(clean.substr(2, 1) + clean.substr(2, 1), nullptr, 16));
            } else if (clean.length() >= 6) {
                c.r = (uint8_t)(std::stoi(clean.substr(0, 2), nullptr, 16));
                c.g = (uint8_t)(std::stoi(clean.substr(2, 2), nullptr, 16));
                c.b = (uint8_t)(std::stoi(clean.substr(4, 2), nullptr, 16));
                if (clean.length() >= 8) {
                    c.a = (uint8_t)(std::stoi(clean.substr(6, 2), nullptr, 16));
                }
            }
            return c;
        }

        std::string to_hex() const {
            std::ostringstream ss;
            ss << "#" << std::hex << std::setfill('0')
               << std::setw(2) << (int)r
               << std::setw(2) << (int)g
               << std::setw(2) << (int)b;
            return ss.str();
        }

        std::string to_rgba_css() const {
            std::ostringstream ss;
            ss << "rgba(" << (int)r << ", " << (int)g << ", " << (int)b << ", "
               << std::fixed << std::setprecision(2) << (a / 255.0f) << ")";
            return ss.str();
        }
    };

    // ── 2. RICH TEXT HIERARCHY: TAG ENUM & SPAN ────────────────────────────────
    enum class TextTag {
        H1,
        H2,
        H3,
        P,
        SPAN
    };

    inline std::string tag_to_string(TextTag tag) {
        switch (tag) {
            case TextTag::H1: return "h1";
            case TextTag::H2: return "h2";
            case TextTag::H3: return "h3";
            case TextTag::P:  return "p";
            case TextTag::SPAN: default: return "span";
        }
    }

    inline TextTag string_to_tag(const std::string& str) {
        if (str == "h1" || str == "H1") return TextTag::H1;
        if (str == "h2" || str == "H2") return TextTag::H2;
        if (str == "h3" || str == "H3") return TextTag::H3;
        if (str == "p"  || str == "P")  return TextTag::P;
        return TextTag::SPAN;
    }

    struct TextSpan {
        std::string text;
        TextTag tag = TextTag::SPAN;
        ColorRGBA color{255, 255, 255, 255};
        float font_size = 64.0f;
        float tracking = 0.0f;
        float stroke_width = 0.0f;
        ColorRGBA stroke_color{0, 0, 0, 255};
        float extrude_depth = 0.0f;
        uint32_t flags = 0;
        std::string font_family = "Montserrat";
        std::vector<std::string> gradient_colors; // Empty if solid color
        std::string custom_class;                 // Tailwind or custom CSS class
    };

    // ── 3. WORD-WRAP GLYPH METRICS & 3D EXTRUDE POLYGON ───────────────────────
    struct GlyphMetric {
        char character;
        float x;
        float y;
        float width;
        float height;
        float advance_x;
    };

    struct ExtrudeVertex {
        float x, y, z;
        ColorRGBA color;
    };

    struct ExtrudePolygon {
        std::vector<ExtrudeVertex> front_vertices;
        std::vector<ExtrudeVertex> back_vertices;
        std::vector<ExtrudeVertex> side_facets;
    };

    // ── 4. RICH TEXT BLOCK: MULTI-SPAN CONTAINER ──────────────────────────────
    class RichTextBlock {
    public:
        std::vector<TextSpan> spans;
        float max_width = 1920.0f;
        float line_height_factor = 1.25f;
        float curve_bend_deg = 0.0f;
        std::string background_style = "none";
        float bg_opacity = 0.8f;
        float bg_radius = 8.0f;

        void add_span(const TextSpan& span) {
            spans.push_back(span);
        }

        void clear() {
            spans.clear();
        }

        /**
         * Calculate multi-line line count and wrapped spans.
         * For average Latin fonts, char width ~ 0.55 * font_size.
         */
        size_t calculate_line_breaks(float container_width, std::vector<std::vector<TextSpan>>& out_lines) const {
            out_lines.clear();
            if (spans.empty()) return 0;

            float current_line_width = 0.0f;
            std::vector<TextSpan> current_line;

            for (const auto& span : spans) {
                std::istringstream iss(span.text);
                std::string word;
                float char_w = span.font_size * 0.55f + span.tracking;

                while (iss >> word) {
                    float word_w = word.length() * char_w + span.font_size * 0.28f;
                    if (current_line_width + word_w > container_width && !current_line.empty()) {
                        out_lines.push_back(current_line);
                        current_line.clear();
                        current_line_width = 0.0f;
                    }
                    TextSpan word_span = span;
                    word_span.text = word + " ";
                    current_line.push_back(word_span);
                    current_line_width += word_w;
                }
            }

            if (!current_line.empty()) {
                out_lines.push_back(current_line);
            }
            return out_lines.size();
        }

        /**
         * Generate 3D Extrusion Polygons for Samsung ThorVG / Danphe-3 native engine.
         * Generates back-extrusion layers stepping in z-depth.
         */
        ExtrudePolygon generate_extrude_mesh(float depth_px, float angle_deg = 45.0f) const {
            ExtrudePolygon poly;
            if (depth_px <= 0.0f) return poly;

            float rad = angle_deg * (3.14159265f / 180.0f);
            float offset_x = std::cos(rad) * depth_px;
            float offset_y = std::sin(rad) * depth_px;

            // Generate bounding vertices for bevel envelope
            float w = 400.0f; // Standard text baseline width
            float h = 100.0f;

            poly.front_vertices.push_back({ -w/2, -h/2, 0.0f, {255, 255, 255, 255} });
            poly.front_vertices.push_back({  w/2, -h/2, 0.0f, {255, 255, 255, 255} });
            poly.front_vertices.push_back({  w/2,  h/2, 0.0f, {255, 255, 255, 255} });
            poly.front_vertices.push_back({ -w/2,  h/2, 0.0f, {255, 255, 255, 255} });

            poly.back_vertices.push_back({ -w/2 + offset_x, -h/2 + offset_y, depth_px, {15, 23, 42, 255} });
            poly.back_vertices.push_back({  w/2 + offset_x, -h/2 + offset_y, depth_px, {15, 23, 42, 255} });
            poly.back_vertices.push_back({  w/2 + offset_x,  h/2 + offset_y, depth_px, {15, 23, 42, 255} });
            poly.back_vertices.push_back({ -w/2 + offset_x,  h/2 + offset_y, depth_px, {15, 23, 42, 255} });

            return poly;
        }

        /**
         * Dual-Mode Output 1: Semantic HTML5 Output
         * Generates structured <h1>, <h2>, <p>, <span> tags with styling.
         */
        std::string to_html() const {
            std::ostringstream ss;
            for (size_t i = 0; i < spans.size(); ++i) {
                const auto& s = spans[i];
                std::string tag = tag_to_string(s.tag);
                ss << "<" << tag << " class=\"titan-span";
                if (!s.custom_class.empty()) ss << " " << s.custom_class;
                ss << "\" style=\"";
                ss << "font-family: '" << s.font_family << "', sans-serif; ";
                ss << "font-size: " << s.font_size << "px; ";
                if (s.tracking != 0.0f) ss << "letter-spacing: " << s.tracking << "px; ";
                if (s.flags & TYPO_BOLD) ss << "font-weight: 900; ";
                if (s.flags & TYPO_ITALIC) ss << "font-style: italic; ";
                if (s.flags & TYPO_ALL_CAPS) ss << "text-transform: uppercase; ";

                if (!s.gradient_colors.empty()) {
                    ss << "background: linear-gradient(180deg";
                    for (const auto& c : s.gradient_colors) ss << ", " << c;
                    ss << "); -webkit-background-clip: text; -webkit-text-fill-color: transparent; ";
                } else {
                    ss << "color: " << s.color.to_hex() << "; ";
                }

                if (s.stroke_width > 0.0f) {
                    ss << "-webkit-text-stroke: " << s.stroke_width << "px " << s.stroke_color.to_hex() << "; ";
                }

                std::vector<std::string> shadows;
                if ((s.flags & TYPO_EXTRUDE_3D) && s.extrude_depth > 0.0f) {
                    shadows.push_back(std::to_string((int)s.extrude_depth) + "px " +
                                     std::to_string((int)s.extrude_depth) + "px 4px rgba(0,0,0,0.85)");
                }
                if (s.flags & TYPO_NEON_GLOW) {
                    shadows.push_back("0 0 20px " + s.color.to_rgba_css());
                }
                if (!shadows.empty()) {
                    ss << "text-shadow: ";
                    for (size_t k = 0; k < shadows.size(); ++k) {
                        if (k > 0) ss << ", ";
                        ss << shadows[k];
                    }
                    ss << "; ";
                }

                ss << "\">" << s.text << "</" << tag << ">\n";
            }
            return ss.str();
        }

        /**
         * Dual-Mode Output 2: Clean Modern CSS / Tailwind CSS export
         * Ready to be copied into Website Builders or Web Projects.
         */
        std::string to_css(const std::string& selector = ".titan-typography-layer") const {
            std::ostringstream ss;
            ss << selector << " {\n";
            ss << "    display: flex;\n";
            ss << "    flex-direction: column;\n";
            ss << "    align-items: center;\n";
            ss << "    text-align: center;\n";
            ss << "    line-height: " << std::fixed << std::setprecision(2) << line_height_factor << ";\n";
            ss << "}\n\n";

            for (size_t i = 0; i < spans.size(); ++i) {
                const auto& s = spans[i];
                std::string tag = tag_to_string(s.tag);
                ss << selector << " " << tag << " {\n";
                ss << "    font-family: '" << s.font_family << "', -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, sans-serif;\n";
                ss << "    font-size: " << s.font_size << "px;\n";
                if (s.tracking != 0.0f) {
                    ss << "    letter-spacing: " << s.tracking << "px;\n";
                }
                ss << "    font-weight: " << ((s.flags & TYPO_BOLD) ? "900" : "600") << ";\n";
                if (s.flags & TYPO_ITALIC) ss << "    font-style: italic;\n";
                if (s.flags & TYPO_ALL_CAPS) ss << "    text-transform: uppercase;\n";

                if (!s.gradient_colors.empty()) {
                    ss << "    background: linear-gradient(180deg";
                    for (const auto& c : s.gradient_colors) ss << ", " << c;
                    ss << ");\n";
                    ss << "    -webkit-background-clip: text;\n";
                    ss << "    -webkit-text-fill-color: transparent;\n";
                } else {
                    ss << "    color: " << s.color.to_hex() << ";\n";
                }

                if (s.stroke_width > 0.0f) {
                    ss << "    -webkit-text-stroke: " << s.stroke_width << "px " << s.stroke_color.to_hex() << ";\n";
                }

                if ((s.flags & TYPO_EXTRUDE_3D) && s.extrude_depth > 0.0f) {
                    ss << "    text-shadow: " << (int)s.extrude_depth << "px " << (int)s.extrude_depth << "px 4px rgba(0, 0, 0, 0.85);\n";
                }
                ss << "}\n\n";
            }
            return ss.str();
        }

        std::string to_tailwind() const {
            std::ostringstream ss;
            for (size_t i = 0; i < spans.size(); ++i) {
                const auto& s = spans[i];
                std::string tag = tag_to_string(s.tag);
                ss << "<" << tag << " class=\"";
                if (s.font_size >= 72.0f) ss << "text-6xl md:text-7xl ";
                else if (s.font_size >= 48.0f) ss << "text-4xl md:text-5xl ";
                else if (s.font_size >= 32.0f) ss << "text-2xl md:text-3xl ";
                else if (s.font_size >= 24.0f) ss << "text-xl ";
                else ss << "text-base ";

                if (s.flags & TYPO_BOLD) ss << "font-black ";
                else ss << "font-semibold ";

                if (s.flags & TYPO_ITALIC) ss << "italic ";
                if (s.flags & TYPO_ALL_CAPS) ss << "uppercase ";
                if (s.tracking > 6.0f) ss << "tracking-widest ";
                else if (s.tracking > 2.0f) ss << "tracking-wide ";

                if (!s.gradient_colors.empty()) {
                    ss << "bg-clip-text text-transparent bg-gradient-to-r from-amber-400 via-orange-500 to-rose-500 ";
                } else {
                    ss << "text-white ";
                }

                if ((s.flags & TYPO_EXTRUDE_3D) && s.extrude_depth > 0.0f) {
                    ss << "drop-shadow-[0_10px_10px_rgba(0,0,0,0.8)] ";
                }
                ss << "\">" << s.text << "</" << tag << ">\n";
            }
            return ss.str();
        }
    };

    // ── 5. TITAN TYPOGRAPHY ENGINE HARDWARE REGISTER MANAGER ──────────────────
    class TitanTypographyEngine {
    private:
        std::unordered_map<uint32_t, RichTextBlock> blocks_; // Keyed by clip/track numeric ID
        uint32_t active_clip_id_ = 1;

        // Current active registers
        float reg_font_size_     = 64.0f; // 0x4200
        float reg_tracking_      = 4.0f;  // 0x4201
        float reg_stroke_width_  = 2.0f;  // 0x4202
        float reg_shadow_blur_   = 15.0f; // 0x4203
        float reg_shadow_angle_  = 45.0f; // 0x4204
        float reg_shadow_dist_   = 8.0f;  // 0x4205
        float reg_extrude_depth_ = 4.0f;  // 0x4206
        float reg_glow_spread_   = 10.0f; // 0x4207
        float reg_curve_bend_    = 0.0f;  // 0x4208
        uint32_t reg_bitmask_    = TYPO_BOLD | TYPO_EXTRUDE_3D; // 0x4210

    public:
        TitanTypographyEngine() {
            RichTextBlock def_block;
            TextSpan h1;
            h1.tag = TextTag::H1;
            h1.text = "DANPHE 4K MASTER";
            h1.font_size = 72.0f;
            h1.tracking = 6.0f;
            h1.stroke_width = 2.0f;
            h1.extrude_depth = 6.0f;
            h1.flags = TYPO_BOLD | TYPO_EXTRUDE_3D | TYPO_METALLIC_GRADIENT;
            h1.gradient_colors = { "#fbbf24", "#b45309", "#f59e0b" };
            def_block.add_span(h1);
            blocks_[1] = def_block;
        }

        void set_active_clip(uint32_t clip_id) {
            active_clip_id_ = clip_id;
        }

        RichTextBlock& get_or_create_block(uint32_t clip_id) {
            return blocks_[clip_id];
        }

        void dispatch_everest_register(uint16_t reg_addr, float value) {
            switch (reg_addr) {
                case 0x4200: // Font Size
                    reg_font_size_ = value;
                    if (blocks_.count(active_clip_id_)) {
                        for (auto& s : blocks_[active_clip_id_].spans) s.font_size = value;
                    }
                    break;
                case 0x4201: // Tracking / Letter Spacing
                    reg_tracking_ = value;
                    if (blocks_.count(active_clip_id_)) {
                        for (auto& s : blocks_[active_clip_id_].spans) s.tracking = value;
                    }
                    break;
                case 0x4202: // Stroke Width
                    reg_stroke_width_ = value;
                    if (blocks_.count(active_clip_id_)) {
                        for (auto& s : blocks_[active_clip_id_].spans) s.stroke_width = value;
                    }
                    break;
                case 0x4203: // Shadow Blur
                    reg_shadow_blur_ = value;
                    break;
                case 0x4204: // Shadow Angle
                    reg_shadow_angle_ = value;
                    break;
                case 0x4205: // Shadow Distance
                    reg_shadow_dist_ = value;
                    break;
                case 0x4206: // 3D Extrude Depth
                    reg_extrude_depth_ = value;
                    if (blocks_.count(active_clip_id_)) {
                        for (auto& s : blocks_[active_clip_id_].spans) s.extrude_depth = value;
                    }
                    break;
                case 0x4207: // Glow Spread
                    reg_glow_spread_ = value;
                    break;
                case 0x4208: // Arc / Curve Bend Deg
                    reg_curve_bend_ = value;
                    if (blocks_.count(active_clip_id_)) {
                        blocks_[active_clip_id_].curve_bend_deg = value;
                    }
                    break;
                case 0x4210: // Typography Bitmask Flags
                    reg_bitmask_ = static_cast<uint32_t>(value);
                    if (blocks_.count(active_clip_id_)) {
                        for (auto& s : blocks_[active_clip_id_].spans) s.flags = reg_bitmask_;
                    }
                    break;
                default:
                    break;
            }
        }

        float get_register(uint16_t reg_addr) const {
            switch (reg_addr) {
                case 0x4200: return reg_font_size_;
                case 0x4201: return reg_tracking_;
                case 0x4202: return reg_stroke_width_;
                case 0x4203: return reg_shadow_blur_;
                case 0x4204: return reg_shadow_angle_;
                case 0x4205: return reg_shadow_dist_;
                case 0x4206: return reg_extrude_depth_;
                case 0x4207: return reg_glow_spread_;
                case 0x4208: return reg_curve_bend_;
                case 0x4210: return static_cast<float>(reg_bitmask_);
                default: return 0.0f;
            }
        }

        std::string export_html(uint32_t clip_id = 1) const {
            auto it = blocks_.find(clip_id);
            if (it != blocks_.end()) return it->second.to_html();
            return "";
        }

        std::string export_css(uint32_t clip_id = 1) const {
            auto it = blocks_.find(clip_id);
            if (it != blocks_.end()) return it->second.to_css();
            return "";
        }

        std::string export_tailwind(uint32_t clip_id = 1) const {
            auto it = blocks_.find(clip_id);
            if (it != blocks_.end()) return it->second.to_tailwind();
            return "";
        }
    };

} // namespace TitanTypography
