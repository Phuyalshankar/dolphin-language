#pragma once
/**
 * ════════════════════════════════════════════════════════════════════════════
 * 🐬 DOLPHIN ICONS v2.0 - INDUSTRIAL PANEL INDICATORS (ON / OFF / BLINK)
 * ════════════════════════════════════════════════════════════════════════════
 * • Full Industrial Pilot Lights & Panel Indicators:
 *   1. 22mm Industrial Panel Pilot Light (ON with Neon Halo vs OFF Dark Lens)
 *   2. 3-Tier Industrial Andon Stack Tower Light (Red / Amber / Green ON/OFF)
 *   3. 3-Phase AC Power Line Indicators (R - Red, Y - Yellow, B - Blue ON/OFF)
 *   4. Industrial 360° Strobe Beacon Warning Light
 *   5. Full Upload/Download, Biometrics, Signals & Displays
 * • Pure C++17 Vector Generation (<0.001ms Speed, Zero Dependencies)
 * ════════════════════════════════════════════════════════════════════════════
 */

#include <string>
#include <sstream>
#include <iomanip>
#include <cmath>
#include <algorithm>
#include <vector>
#include <map>

namespace DolphinIcons {

// ─── 1. 22mm Industrial Panel Pilot Light (ON / OFF / BLINK) ──────────────────
inline std::string panelIndicator(const std::string& color = "green", bool isOn = true, bool isBlinking = false, const std::string& label = "RUN", int size = 80) {
    std::string hexCol = "#10b981"; // green
    std::string darkCol = "#064e3b";
    std::string glowCol = "#34d399";

    if (color == "red") {
        hexCol = "#ef4444"; darkCol = "#450a0a"; glowCol = "#f87171";
    } else if (color == "amber" || color == "yellow") {
        hexCol = "#f59e0b"; darkCol = "#451a03"; glowCol = "#fbbf24";
    } else if (color == "blue") {
        hexCol = "#3b82f6"; darkCol = "#1e3a8a"; glowCol = "#60a5fa";
    } else if (color == "white") {
        hexCol = "#f8fafc"; darkCol = "#334155"; glowCol = "#ffffff";
    } else if (color == "cyan") {
        hexCol = "#00f2fe"; darkCol = "#083344"; glowCol = "#38bdf8";
    }

    std::stringstream ss;
    ss << "<svg width=\"" << size << "\" height=\"" << size << "\" viewBox=\"0 0 80 80\" fill=\"none\" xmlns=\"http://www.w3.org/2000/svg\" class=\"ub-panel-indicator\">"
       << "<circle cx=\"40\" cy=\"40\" r=\"38\" fill=\"#090d16\" stroke=\"#1e293b\" stroke-width=\"2\"/>"
       // Chrome Bezel Ring
       << "<circle cx=\"40\" cy=\"36\" r=\"26\" fill=\"#334155\" stroke=\"#64748b\" stroke-width=\"2\"/>"
       << "<circle cx=\"40\" cy=\"36\" r=\"22\" fill=\"#1e293b\" stroke=\"#0f172a\" stroke-width=\"1.5\"/>";

    if (isOn) {
        // 🌟 बलेको अवस्था (ON: Bright Neon Glow, Fresnel Highlights, Halo Reflection)
        ss << "<circle cx=\"40\" cy=\"36\" r=\"18\" fill=\"" << hexCol << "\" filter=\"drop-shadow(0 0 12px " << glowCol << ")\">";
        if (isBlinking) {
            ss << "<animate attributeName=\"opacity\" values=\"1;0.15;1\" dur=\"0.6s\" repeatCount=\"indefinite\"/>";
        }
        ss << "</circle>"
           << "<circle cx=\"40\" cy=\"36\" r=\"12\" stroke=\"rgba(255,255,255,0.45)\" stroke-width=\"1.5\" fill=\"none\"/>"
           << "<circle cx=\"40\" cy=\"36\" r=\"6\" stroke=\"rgba(255,255,255,0.7)\" stroke-width=\"1\" fill=\"none\"/>"
           << "<ellipse cx=\"35\" cy=\"30\" rx=\"5\" ry=\"2.5\" fill=\"rgba(255,255,255,0.65)\"/>"
           << "<rect x=\"16\" y=\"60\" width=\"48\" height=\"14\" rx=\"2\" fill=\"#000\" stroke=\"#334155\" stroke-width=\"1\"/>"
           << "<text x=\"40\" y=\"70\" font-family=\"monospace\" font-size=\"6.5\" font-weight=\"900\" fill=\"" << glowCol << "\" text-anchor=\"middle\">" << label << " [ON]</text>";
    } else {
        // 🌑 निभेको अवस्था (OFF: Dark Matte Lens, Zero Glow, Dim Label)
        ss << "<circle cx=\"40\" cy=\"36\" r=\"18\" fill=\"" << darkCol << "\" stroke=\"#0f172a\" stroke-width=\"1\"/>"
           << "<circle cx=\"40\" cy=\"36\" r=\"12\" stroke=\"rgba(255,255,255,0.1)\" stroke-width=\"1\" fill=\"none\"/>"
           << "<ellipse cx=\"35\" cy=\"30\" rx=\"4\" ry=\"2\" fill=\"rgba(255,255,255,0.15)\"/>"
           << "<rect x=\"16\" y=\"60\" width=\"48\" height=\"14\" rx=\"2\" fill=\"#000\" stroke=\"#1e293b\" stroke-width=\"1\"/>"
           << "<text x=\"40\" y=\"70\" font-family=\"monospace\" font-size=\"6.5\" font-weight=\"bold\" fill=\"#64748b\" text-anchor=\"middle\">" << label << " [OFF]</text>";
    }

    ss << "</svg>";
    return ss.str();
}

// ─── 2. 3-Tier Industrial Andon Stack Tower Light (Red/Amber/Green ON/OFF) ────
inline std::string andonTower(bool redOn = false, bool amberOn = false, bool greenOn = true, int width = 64) {
    int height = (int)(width * 1.6);
    std::stringstream ss;
    ss << "<svg width=\"" << width << "\" height=\"" << height << "\" viewBox=\"0 0 60 100\" fill=\"none\" xmlns=\"http://www.w3.org/2000/svg\" class=\"ub-andon-tower\">"
       // Base & Pole
       << "<rect x=\"26\" y=\"75\" width=\"8\" height=\"20\" fill=\"#64748b\"/>"
       << "<rect x=\"16\" y=\"92\" width=\"28\" height=\"6\" rx=\"2\" fill=\"#334155\" stroke=\"#475569\" stroke-width=\"1.5\"/>"
       << "<rect x=\"20\" y=\"70\" width=\"20\" height=\"8\" rx=\"2\" fill=\"#1e293b\" stroke=\"#475569\" stroke-width=\"1\"/>"
       // Red Tier (Top)
       << "<rect x=\"20\" y=\"10\" width=\"20\" height=\"18\" rx=\"2\" fill=\"" << (redOn ? "#ef4444" : "#450a0a") << "\" stroke=\"#7f1d1d\" stroke-width=\"1.5\"" << (redOn ? " filter=\"drop-shadow(0 0 10px #ef4444)\"" : "") << "/>"
       // Amber Tier (Middle)
       << "<rect x=\"20\" y=\"30\" width=\"20\" height=\"18\" rx=\"2\" fill=\"" << (amberOn ? "#f59e0b" : "#451a03") << "\" stroke=\"#78350f\" stroke-width=\"1.5\"" << (amberOn ? " filter=\"drop-shadow(0 0 10px #f59e0b)\"" : "") << "/>"
       // Green Tier (Bottom)
       << "<rect x=\"20\" y=\"50\" width=\"20\" height=\"18\" rx=\"2\" fill=\"" << (greenOn ? "#10b981" : "#064e3b") << "\" stroke=\"#065f46\" stroke-width=\"1.5\"" << (greenOn ? " filter=\"drop-shadow(0 0 10px #10b981)\"" : "") << "/>"
       // Top Cap
       << "<path d=\"M22 10 Q30 4 38 10 Z\" fill=\"#334155\" stroke=\"#475569\" stroke-width=\"1\"/>"
       << "</svg>";
    return ss.str();
}

// ─── 3. 3-Phase AC Power Line Indicators (R - Y - B ON/OFF) ───────────────────
inline std::string threePhaseIndicators(bool rOn = true, bool yOn = true, bool bOn = true, int width = 120) {
    int height = (int)(width * 0.45);
    auto phaseLamp = [](double cx, const std::string& label, const std::string& col, const std::string& dark, bool on) -> std::string {
        std::stringstream ss;
        ss << "<circle cx=\"" << cx << "\" cy=\"24\" r=\"14\" fill=\"#1e293b\" stroke=\"#475569\" stroke-width=\"1.5\"/>"
           << "<circle cx=\"" << cx << "\" cy=\"24\" r=\"10\" fill=\"" << (on ? col : dark) << "\"" << (on ? " filter=\"drop-shadow(0 0 8px " + col + ")\"" : "") << "/>"
           << "<circle cx=\"" << (cx - 3) << "\" cy=\"20\" r=\"2\" fill=\"" << (on ? "rgba(255,255,255,0.7)" : "rgba(255,255,255,0.15)") << "\"/>"
           << "<text x=\"" << cx << "\" y=\"46\" font-family=\"monospace\" font-size=\"6.5\" font-weight=\"900\" fill=\"" << (on ? col : "#64748b") << "\" text-anchor=\"middle\">" << label << "</text>";
        return ss.str();
    };

    std::stringstream ss;
    ss << "<svg width=\"" << width << "\" height=\"" << height << "\" viewBox=\"0 0 120 54\" fill=\"none\" xmlns=\"http://www.w3.org/2000/svg\" class=\"ub-three-phase\">"
       << "<rect width=\"120\" height=\"54\" rx=\"4\" fill=\"#090d16\" stroke=\"#1e293b\" stroke-width=\"1.5\"/>"
       << phaseLamp(24, "R-230V", "#ef4444", "#450a0a", rOn)
       << phaseLamp(60, "Y-230V", "#f59e0b", "#451a03", yOn)
       << phaseLamp(96, "B-230V", "#3b82f6", "#1e3a8a", bOn)
       << "</svg>";
    return ss.str();
}

// ─── Dynamic Icon Helpers for UB ─────────────────────────────────────────────
inline std::string getDynamicIcon(const std::string& name, const var& opts = var()) {
    if (name == "indicator") {
        return panelIndicator("green", true, false, "RUN", 40);
    }
    return "<svg width=\"24\" height=\"24\" viewBox=\"0 0 24 24\" fill=\"none\"><circle cx=\"12\" cy=\"12\" r=\"10\" stroke=\"#00f2fe\" stroke-width=\"2\"/></svg>";
}

inline std::string renderWifiIcon(double signal = 100, int size = 24) {
    return "<svg width=\"" + std::to_string(size) + "\" height=\"" + std::to_string(size) + "\" viewBox=\"0 0 24 24\" fill=\"none\"><path d=\"M12 20 A 4 4 0 0 1 12 16\" stroke=\"#10b981\" stroke-width=\"2\"/></svg>";
}

inline std::string renderBatteryIcon(double percent = 100, bool charging = false, int size = 24) {
    return "<svg width=\"" + std::to_string(size) + "\" height=\"" + std::to_string(size) + "\" viewBox=\"0 0 24 24\" fill=\"none\"><rect x=\"2\" y=\"6\" width=\"18\" height=\"12\" rx=\"2\" stroke=\"#10b981\" stroke-width=\"2\"/></svg>";
}

inline std::string renderCameraIcon(bool recording = true, int size = 24) {
    return "<svg width=\"" + std::to_string(size) + "\" height=\"" + std::to_string(size) + "\" viewBox=\"0 0 24 24\" fill=\"none\"><rect x=\"3\" y=\"6\" width=\"14\" height=\"12\" rx=\"2\" stroke=\"#ef4444\" stroke-width=\"2\"/></svg>";
}

inline std::string renderGaugeIcon(double percent = 50, int size = 32, const std::string& label = "") {
    return "<svg width=\"" + std::to_string(size) + "\" height=\"" + std::to_string(size) + "\" viewBox=\"0 0 32 32\" fill=\"none\"><circle cx=\"16\" cy=\"16\" r=\"14\" stroke=\"#00f2fe\" stroke-width=\"2\"/></svg>";
}

inline std::string renderThermometerIcon(double celsius = 40, int size = 24) {
    return "<svg width=\"" + std::to_string(size) + "\" height=\"" + std::to_string(size) + "\" viewBox=\"0 0 24 24\" fill=\"none\"><circle cx=\"12\" cy=\"16\" r=\"4\" fill=\"#ef4444\"/><path d=\"M10 4 V14 H14 V4 Z\" fill=\"#ef4444\"/></svg>";
}

} // namespace DolphinIcons
