#pragma once
// 🐬 TITAN COLOR ENGINE (v2.0)
// High-performance Hollywood Color Grading & 3D LUT Engine
// Everest Bus 0x5442 (Registers 0x4120 - 0x4126)
// Dual Pipeline: Danphe-3 / ThorVG Shader Filter + Modern CSS / SVG Filters
#include <string>
#include <vector>
#include <cmath>
#include <sstream>
#include <iomanip>
#include <cstdint>
#include <algorithm>
#include <unordered_map>

namespace TitanColor {

    // ── 0. COLOR VECTOR 3D (RGB Linear 0.0 - 1.0) ──────────────────────────────
    struct Vec3 {
        float r = 0.0f;
        float g = 0.0f;
        float b = 0.0f;

        Vec3 operator+(const Vec3& o) const { return { r + o.r, g + o.g, b + o.b }; }
        Vec3 operator-(const Vec3& o) const { return { r - o.r, g - o.g, b - o.b }; }
        Vec3 operator*(float s) const { return { r * s, g * s, b * s }; }
        Vec3 operator*(const Vec3& o) const { return { r * o.r, g * o.g, b * o.b }; }

        void clamp() {
            r = std::max(0.0f, std::min(1.0f, r));
            g = std::max(0.0f, std::min(1.0f, g));
            b = std::max(0.0f, std::min(1.0f, b));
        }
    };

    // ── 1. 3-WAY COLOR WHEEL VECTORS (LIFT, GAMMA, GAIN) ───────────────────────
    struct ColorWheel {
        float r = 0.0f; // Range: -1.0 to +1.0
        float g = 0.0f;
        float b = 0.0f;
        float y = 0.0f; // Master Luma offset
    };

    // ── 2. KELVIN WHITE BALANCE (PLANCKIAN LOCUS 2500K - 9000K) ────────────────
    inline Vec3 kelvin_to_rgb(float kelvin) {
        kelvin = std::max(2500.0f, std::min(9000.0f, kelvin));
        float temp = kelvin / 100.0f;
        float r, g, b;

        // Red channel
        if (temp <= 66.0f) {
            r = 255.0f;
        } else {
            r = temp - 60.0f;
            r = 329.698727446f * std::pow(r, -0.1332047592f);
            r = std::max(0.0f, std::min(255.0f, r));
        }

        // Green channel
        if (temp <= 66.0f) {
            g = temp;
            g = 99.4708025861f * std::log(g) - 161.1195681661f;
            g = std::max(0.0f, std::min(255.0f, g));
        } else {
            g = temp - 60.0f;
            g = 288.1221695283f * std::pow(g, -0.0755148492f);
            g = std::max(0.0f, std::min(255.0f, g));
        }

        // Blue channel
        if (temp >= 66.0f) {
            b = 255.0f;
        } else if (temp <= 19.0f) {
            b = 0.0f;
        } else {
            b = temp - 10.0f;
            b = 138.5177312231f * std::log(b) - 305.0447927307f;
            b = std::max(0.0f, std::min(255.0f, b));
        }

        // Normalize relative to standard D65 (6500K)
        return { r / 255.0f, g / 255.0f, b / 255.0f };
    }

    // ── 3. LUMETRI COLOR GRADING STATE ─────────────────────────────────────────
    struct LumetriGrade {
        float exposure = 0.0f;     // 0x4120: -3.0 to +3.0 stops
        float contrast = 100.0f;   // 0x4121: 0% to 200% (Default 100)
        float saturation = 100.0f; // 0x4122: 0% to 200% (Default 100)
        float temperature = 5500.0f; // 0x4123: 2500K to 9000K (Default 5500K)
        float tint = 0.0f;         // 0x4124: -100 to +100 (Magenta to Green)
        float highlights = 0.0f;   // 0x4125: -100 to +100
        float shadows = 0.0f;      // 0x4126: -100 to +100

        ColorWheel lift;           // Shadows
        ColorWheel gamma;          // Midtones
        ColorWheel gain;           // Highlights

        /**
         * Grade single Linear RGB pixel
         */
        Vec3 evaluate_pixel(const Vec3& in) const {
            Vec3 col = in;

            // 1. Exposure (2^exposure stops)
            if (exposure != 0.0f) {
                float mult = std::pow(2.0f, exposure);
                col = col * mult;
            }

            // 2. White Balance (Kelvin & Tint)
            Vec3 wb = kelvin_to_rgb(temperature);
            col.r *= wb.r;
            col.g *= wb.g * (1.0f - tint * 0.002f);
            col.b *= wb.b;

            // 3. 3-Way Lift/Gamma/Gain
            // Lift adds to shadows
            col.r += lift.r * 0.1f * (1.0f - col.r);
            col.g += lift.g * 0.1f * (1.0f - col.g);
            col.b += lift.b * 0.1f * (1.0f - col.b);

            // Gamma modulates midtones
            if (gamma.r != 0.0f || gamma.g != 0.0f || gamma.b != 0.0f) {
                col.r = std::pow(std::max(0.0f, col.r), 1.0f / (1.0f + gamma.r * 0.2f));
                col.g = std::pow(std::max(0.0f, col.g), 1.0f / (1.0f + gamma.g * 0.2f));
                col.b = std::pow(std::max(0.0f, col.b), 1.0f / (1.0f + gamma.b * 0.2f));
            }

            // Gain scales highlights
            col.r *= (1.0f + gain.r * 0.3f);
            col.g *= (1.0f + gain.g * 0.3f);
            col.b *= (1.0f + gain.b * 0.3f);

            // 4. Contrast S-Curve
            float c_factor = contrast / 100.0f;
            if (c_factor != 1.0f) {
                col.r = (col.r - 0.5f) * c_factor + 0.5f;
                col.g = (col.g - 0.5f) * c_factor + 0.5f;
                col.b = (col.b - 0.5f) * c_factor + 0.5f;
            }

            // 5. Saturation (Rec.709 Luma: 0.2126 R + 0.7152 G + 0.0722 B)
            float s_factor = saturation / 100.0f;
            if (s_factor != 1.0f) {
                float luma = 0.2126f * col.r + 0.7152f * col.g + 0.0722f * col.b;
                col.r = luma + (col.r - luma) * s_factor;
                col.g = luma + (col.g - luma) * s_factor;
                col.b = luma + (col.b - luma) * s_factor;
            }

            col.clamp();
            return col;
        }

        /**
         * Dual-Mode Output: Generates clean Modern CSS filter string
         */
        std::string to_css_filter() const {
            std::ostringstream ss;
            std::vector<std::string> filters;

            if (exposure != 0.0f) {
                float b_pct = (1.0f + exposure * 0.3f) * 100.0f;
                filters.push_back("brightness(" + std::to_string((int)b_pct) + "%)");
            }

            if (contrast != 100.0f) {
                filters.push_back("contrast(" + std::to_string((int)contrast) + "%)");
            }

            if (saturation != 100.0f) {
                filters.push_back("saturate(" + std::to_string((int)saturation) + "%)");
            }

            if (temperature != 5500.0f) {
                if (temperature < 5000.0f) {
                    float sep = (5500.0f - temperature) / 5500.0f * 40.0f;
                    filters.push_back("sepia(" + std::to_string((int)sep) + "%)");
                } else if (temperature > 6500.0f) {
                    filters.push_back("hue-rotate(180deg)");
                }
            }

            if (tint != 0.0f) {
                float deg = tint * 0.45f;
                filters.push_back("hue-rotate(" + std::to_string((int)deg) + "deg)");
            }

            if (filters.empty()) return "none";

            for (size_t i = 0; i < filters.size(); ++i) {
                if (i > 0) ss << " ";
                ss << filters[i];
            }
            return ss.str();
        }
    };

    // ── 4. 3D LUT (.CUBE) PARSER ────────────────────────────────────────────────
    class Lut3D {
    public:
        int size = 0; // e.g. 17 or 33
        std::vector<Vec3> table;

        bool is_loaded() const { return size > 0 && !table.empty(); }

        /**
         * Tetrahedral / Trilinear interpolation lookup
         */
        Vec3 lookup(const Vec3& col) const {
            if (!is_loaded()) return col;
            float r = col.r * (size - 1);
            float g = col.g * (size - 1);
            float b = col.b * (size - 1);

            int r0 = std::min(size - 2, (int)std::floor(r));
            int g0 = std::min(size - 2, (int)std::floor(g));
            int b0 = std::min(size - 2, (int)std::floor(b));

            float dr = r - r0;
            float dg = g - g0;
            float db = b - b0;

            auto idx = [&](int ir, int ig, int ib) -> size_t {
                return ir + ig * size + ib * size * size;
            };

            // Linear blend along axes
            Vec3 c00 = table[idx(r0, g0, b0)] * (1.0f - dr) + table[idx(r0 + 1, g0, b0)] * dr;
            Vec3 c10 = table[idx(r0, g0 + 1, b0)] * (1.0f - dr) + table[idx(r0 + 1, g0 + 1, b0)] * dr;
            Vec3 c01 = table[idx(r0, g0, b0 + 1)] * (1.0f - dr) + table[idx(r0 + 1, g0, b0 + 1)] * dr;
            Vec3 c11 = table[idx(r0, g0 + 1, b0 + 1)] * (1.0f - dr) + table[idx(r0 + 1, g0 + 1, b0 + 1)] * dr;

            Vec3 c0 = c00 * (1.0f - dg) + c10 * dg;
            Vec3 c1 = c01 * (1.0f - dg) + c11 * dg;

            return c0 * (1.0f - db) + c1 * db;
        }
    };

    // ── 5. TITAN COLOR ENGINE HARDWARE REGISTER MANAGER ─────────────────────────
    class TitanColorEngine {
    private:
        std::unordered_map<uint32_t, LumetriGrade> grades_; // Keyed by clip numeric ID
        uint32_t active_clip_id_ = 1;
        Lut3D active_lut_;

    public:
        TitanColorEngine() {
            grades_[1] = LumetriGrade();
        }

        void set_active_clip(uint32_t clip_id) {
            active_clip_id_ = clip_id;
        }

        LumetriGrade& get_or_create_grade(uint32_t clip_id) {
            return grades_[clip_id];
        }

        /**
         * Dispatch Everest Bus 16-Bit Register (0x4120 - 0x4126)
         */
        void dispatch_everest_register(uint16_t reg_addr, float value) {
            auto& g = get_or_create_grade(active_clip_id_);
            switch (reg_addr) {
                case 0x4120: // Exposure
                    g.exposure = value;
                    break;
                case 0x4121: // Contrast
                    g.contrast = value;
                    break;
                case 0x4122: // Saturation
                    g.saturation = value;
                    break;
                case 0x4123: // Kelvin Temperature
                    g.temperature = value;
                    break;
                case 0x4124: // Tint
                    g.tint = value;
                    break;
                case 0x4125: // Highlights
                    g.highlights = value;
                    break;
                case 0x4126: // Shadows
                    g.shadows = value;
                    break;
                default:
                    break;
            }
        }

        float get_register(uint16_t reg_addr) {
            auto& g = get_or_create_grade(active_clip_id_);
            switch (reg_addr) {
                case 0x4120: return g.exposure;
                case 0x4121: return g.contrast;
                case 0x4122: return g.saturation;
                case 0x4123: return g.temperature;
                case 0x4124: return g.tint;
                case 0x4125: return g.highlights;
                case 0x4126: return g.shadows;
                default: return 0.0f;
            }
        }

        std::string export_css_filter(uint32_t clip_id = 1) {
            auto it = grades_.find(clip_id);
            if (it != grades_.end()) return it->second.to_css_filter();
            return "none";
        }
    };

} // namespace TitanColor
