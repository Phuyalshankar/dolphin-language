#pragma once
// 🐬 TITAN AUDIO ENGINE (v2.0)
// High-Performance 10-Band Studio DSP Equalizer & Audio Engine
// Single 16-Bit Output Register 0x4300 | Everest Bus 0x5442 | 2-Wire Serial 0x4A
// Zero-Dependency C++20 Biquad IIR Filter DSP Architecture
#include <vector>
#include <cmath>
#include <string>
#include <sstream>
#include <iomanip>
#include <cstdint>
#include <algorithm>
#include <array>
#include <memory>
#include <cstring>

namespace TitanAudio {

    // ── 0. REGISTER & HARDWARE BUS CONSTANTS ──────────────────────────────────────
    constexpr uint16_t TITAN_REG_AUDIO_DSP_OUT  = 0x4300; // Consolidated 16-Bit Master DSP Register
    constexpr uint8_t  DANPHE_DSP_2WIRE_ADDR    = 0x4A;   // 2-Wire Serial I2C/TWI Hardware Address
    constexpr uint16_t TITAN_REG_MASTER_VOLUME  = 0x4003; // Master Timeline Volume (0 - 100%)
    constexpr uint16_t TITAN_REG_EQ_GAIN        = 0x310A; // Internal Master Preamp Gain (0 - 200)
    constexpr uint16_t TITAN_REG_EQ_FLAGS       = 0x310B; // Internal DSP Flags (Bypass / 3D)

    // Internal 10-Band Gain Registers (0x3100 - 0x3109)
    constexpr std::array<uint16_t, 10> REG_EQ_BANDS = {
        0x3100, 0x3101, 0x3102, 0x3103, 0x3104,
        0x3105, 0x3106, 0x3107, 0x3108, 0x3109
    };

    // Internal 10-Band Tunable Frequency Registers (0x4310 - 0x4319)
    constexpr std::array<uint16_t, 10> REG_EQ_FREQS = {
        0x4310, 0x4311, 0x4312, 0x4313, 0x4314,
        0x4315, 0x4316, 0x4317, 0x4318, 0x4319
    };

    constexpr std::array<float, 10> DEFAULT_FREQUENCIES = {
        32.0f, 64.0f, 125.0f, 250.0f, 500.0f, 1000.0f, 2000.0f, 4000.0f, 8000.0f, 16000.0f
    };

    // ── 1. BIQUAD IIR FILTER MATH (Audio EQ Cookbook) ───────────────────────────
    enum class FilterType {
        LOW_SHELF,
        PEAKING,
        HIGH_SHELF
    };

    struct BiquadFilter {
        // Direct Form II Transposed / Direct Form I Coefficients
        float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f;
        float a1 = 0.0f, a2 = 0.0f;

        // Filter State History
        float x1 = 0.0f, x2 = 0.0f;
        float y1 = 0.0f, y2 = 0.0f;

        FilterType type = FilterType::PEAKING;
        float freq_hz = 1000.0f;
        float gain_db = 0.0f;
        float q_factor = 1.414f;

        void reset_state() {
            x1 = x2 = y1 = y2 = 0.0f;
        }

        void compute_coefficients(float sample_rate = 48000.0f) {
            constexpr float PI = 3.14159265358979323846f;
            float f0 = std::max(10.0f, std::min(sample_rate * 0.49f, freq_hz));
            float w0 = 2.0f * PI * f0 / sample_rate;
            float cos_w0 = std::cos(w0);
            float sin_w0 = std::sin(w0);
            float A = std::pow(10.0f, gain_db / 40.0f); // sqrt(10^(dB/20))
            float alpha = sin_w0 / (2.0f * std::max(0.1f, q_factor));

            float a0 = 1.0f;

            switch (type) {
                case FilterType::LOW_SHELF: {
                    float two_sqrt_A_alpha = 2.0f * std::sqrt(A) * alpha;
                    b0 =    A * ((A + 1.0f) - (A - 1.0f) * cos_w0 + two_sqrt_A_alpha);
                    b1 = 2.0f * A * ((A - 1.0f) - (A + 1.0f) * cos_w0);
                    b2 =    A * ((A + 1.0f) - (A - 1.0f) * cos_w0 - two_sqrt_A_alpha);
                    a0 =        (A + 1.0f) + (A - 1.0f) * cos_w0 + two_sqrt_A_alpha;
                    a1 = -2.0f * ((A - 1.0f) + (A + 1.0f) * cos_w0);
                    a2 =        (A + 1.0f) + (A - 1.0f) * cos_w0 - two_sqrt_A_alpha;
                    break;
                }
                case FilterType::HIGH_SHELF: {
                    float two_sqrt_A_alpha = 2.0f * std::sqrt(A) * alpha;
                    b0 =    A * ((A + 1.0f) + (A - 1.0f) * cos_w0 + two_sqrt_A_alpha);
                    b1 = -2.0f * A * ((A - 1.0f) + (A + 1.0f) * cos_w0);
                    b2 =    A * ((A + 1.0f) - (A - 1.0f) * cos_w0 - two_sqrt_A_alpha);
                    a0 =        (A + 1.0f) - (A - 1.0f) * cos_w0 + two_sqrt_A_alpha;
                    a1 =  2.0f * ((A - 1.0f) - (A + 1.0f) * cos_w0);
                    a2 =        (A + 1.0f) - (A - 1.0f) * cos_w0 - two_sqrt_A_alpha;
                    break;
                }
                case FilterType::PEAKING:
                default: {
                    b0 = 1.0f + alpha * A;
                    b1 = -2.0f * cos_w0;
                    b2 = 1.0f - alpha * A;
                    a0 = 1.0f + alpha / A;
                    a1 = -2.0f * cos_w0;
                    a2 = 1.0f - alpha / A;
                    break;
                }
            }

            // Normalize by a0
            if (std::abs(a0) > 1e-9f) {
                float inv_a0 = 1.0f / a0;
                b0 *= inv_a0;
                b1 *= inv_a0;
                b2 *= inv_a0;
                a1 *= inv_a0;
                a2 *= inv_a0;
            }
        }

        inline float process_sample(float in) {
            float out = b0 * in + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2;
            x2 = x1;
            x1 = in;
            y2 = y1;
            y1 = out;
            return out;
        }

        // Complex Frequency Response Evaluation |H(e^(jw))| in dB
        float evaluate_gain_db_at(float eval_f, float sample_rate = 48000.0f) const {
            constexpr float PI = 3.14159265358979323846f;
            float w = 2.0f * PI * eval_f / sample_rate;
            float cos_w = std::cos(w);
            float cos_2w = std::cos(2.0f * w);
            float sin_w = std::sin(w);
            float sin_2w = std::sin(2.0f * w);

            // Numerator: B(e^jw) = b0 + b1 e^-jw + b2 e^-2jw
            float num_re = b0 + b1 * cos_w + b2 * cos_2w;
            float num_im = -b1 * sin_w - b2 * sin_2w;

            // Denominator: A(e^jw) = 1 + a1 e^-jw + a2 e^-2jw
            float den_re = 1.0f + a1 * cos_w + a2 * cos_2w;
            float den_im = -a1 * sin_w - a2 * sin_2w;

            float num_mag2 = num_re * num_re + num_im * num_im;
            float den_mag2 = den_re * den_re + den_im * den_im;

            if (den_mag2 < 1e-12f) return 0.0f;
            float mag2 = num_mag2 / den_mag2;
            return 10.0f * std::log10(std::max(1e-6f, mag2));
        }
    };

    // ── 2. 2-WIRE SERIAL DSP PACKET PROTOCOL (I2C/TWI Compatible) ───────────────
    struct Danphe2WireDSPPacket {
        uint8_t  device_addr = DANPHE_DSP_2WIRE_ADDR; // 0x4A
        uint16_t reg_addr = TITAN_REG_AUDIO_DSP_OUT;  // 16-bit register
        uint16_t data_word = 0x6400;                  // 16-bit payload (Gain 100, Flat)
    };

    // ── 3. TITAN AUDIO ENGINE HARDWARE DSP CLASS ─────────────────────────────────
    class TitanAudioEngine {
    private:
        std::array<float, 10> bands_db_;   // -12 dB to +12 dB
        std::array<float, 10> freqs_hz_;   // Tunable frequencies in Hz
        std::array<BiquadFilter, 10> filters_;

        uint8_t master_gain_ = 100;        // 0 to 200 (100 = 1.0 unity 0dB)
        float master_volume_ = 1.0f;       // 0.0 to 1.0 (Timeline Master Preamp)
        bool is_bypassed_ = false;         // Equalizer bypass
        bool surround_3d_ = false;         // Spatial expansion
        uint8_t active_preset_id_ = 1;      // 1: Flat, 2: Bass, 3: Rock, 4: EDM, 5: Vocal, 6: Cinema
        float sample_rate_ = 48000.0f;

    public:
        TitanAudioEngine(float sample_rate = 48000.0f) : sample_rate_(sample_rate) {
            reset();
        }

        void reset() {
            for (int i = 0; i < 10; ++i) {
                bands_db_[i] = 0.0f;
                freqs_hz_[i] = DEFAULT_FREQUENCIES[i];
            }
            master_gain_ = 100;
            master_volume_ = 1.0f;
            is_bypassed_ = false;
            surround_3d_ = false;
            active_preset_id_ = 1; // Flat

            // Initialize Filter Chain types
            filters_[0].type = FilterType::LOW_SHELF;
            for (int i = 1; i < 9; ++i) {
                filters_[i].type = FilterType::PEAKING;
            }
            filters_[9].type = FilterType::HIGH_SHELF;

            recalculate_filters();
        }

        void recalculate_filters() {
            for (int i = 0; i < 10; ++i) {
                filters_[i].freq_hz = freqs_hz_[i];
                filters_[i].gain_db = is_bypassed_ ? 0.0f : bands_db_[i];
                filters_[i].q_factor = 1.414f;
                filters_[i].compute_coefficients(sample_rate_);
            }
        }

        // ── 🎚️ Gain & Frequency Controls ──────────────────────────────────────────
        void set_band_gain(size_t band_idx, float db) {
            if (band_idx >= 10) return;
            bands_db_[band_idx] = std::max(-12.0f, std::min(12.0f, db));
            filters_[band_idx].gain_db = is_bypassed_ ? 0.0f : bands_db_[band_idx];
            filters_[band_idx].compute_coefficients(sample_rate_);
        }

        float get_band_gain(size_t band_idx) const {
            return band_idx < 10 ? bands_db_[band_idx] : 0.0f;
        }

        void set_band_frequency(size_t band_idx, float freq_hz) {
            if (band_idx >= 10) return;
            freqs_hz_[band_idx] = std::max(20.0f, std::min(22000.0f, freq_hz));
            filters_[band_idx].freq_hz = freqs_hz_[band_idx];
            filters_[band_idx].compute_coefficients(sample_rate_);
        }

        float get_band_frequency(size_t band_idx) const {
            return band_idx < 10 ? freqs_hz_[band_idx] : 1000.0f;
        }

        void set_master_gain(uint8_t gain) {
            master_gain_ = std::min((uint8_t)200, gain);
        }

        uint8_t get_master_gain() const {
            return master_gain_;
        }

        void set_master_volume(float vol) {
            master_volume_ = std::max(0.0f, std::min(2.0f, vol));
        }

        float get_master_volume() const {
            return master_volume_;
        }

        void set_bypassed(bool bypass) {
            is_bypassed_ = bypass;
            recalculate_filters();
        }

        bool is_bypassed() const {
            return is_bypassed_;
        }

        void set_surround_3d(bool enable) {
            surround_3d_ = enable;
        }

        bool is_surround_3d() const {
            return surround_3d_;
        }

        // ── 🎛️ Presets ──────────────────────────────────────────────────────────
        void apply_preset(const std::string& name) {
            std::string n = name;
            std::transform(n.begin(), n.end(), n.begin(), ::tolower);

            // Reset frequencies to factory tuning
            for (size_t i = 0; i < 10; ++i) freqs_hz_[i] = DEFAULT_FREQUENCIES[i];

            if (n == "bass" || n == "bass boost") {
                const float g[10] = { 6.0f, 5.0f, 4.0f, 2.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
                for (size_t i = 0; i < 10; ++i) bands_db_[i] = g[i];
                active_preset_id_ = 2;
            } else if (n == "rock") {
                const float g[10] = { 5.0f, 4.0f, 2.0f, -1.0f, -2.0f, 0.0f, 2.0f, 3.0f, 4.0f, 5.0f };
                for (size_t i = 0; i < 10; ++i) bands_db_[i] = g[i];
                active_preset_id_ = 3;
            } else if (n == "edm") {
                const float g[10] = { 6.0f, 5.0f, 1.0f, 0.0f, -2.0f, 2.0f, 1.0f, 3.0f, 5.0f, 6.0f };
                for (size_t i = 0; i < 10; ++i) bands_db_[i] = g[i];
                active_preset_id_ = 4;
            } else if (n == "vocal" || n == "voice") {
                const float g[10] = { -2.0f, -2.0f, 0.0f, 2.0f, 5.0f, 5.0f, 3.0f, 1.0f, 0.0f, -1.0f };
                for (size_t i = 0; i < 10; ++i) bands_db_[i] = g[i];
                active_preset_id_ = 5;
            } else if (n == "cinema" || n == "3d") {
                const float g[10] = { 4.0f, 3.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 2.0f, 4.0f, 6.0f };
                for (size_t i = 0; i < 10; ++i) bands_db_[i] = g[i];
                active_preset_id_ = 6;
                surround_3d_ = true;
            } else { // Flat
                for (size_t i = 0; i < 10; ++i) bands_db_[i] = 0.0f;
                active_preset_id_ = 1;
                surround_3d_ = false;
            }

            recalculate_filters();
        }

        uint8_t get_active_preset_id() const {
            return active_preset_id_;
        }

        // ── 🔌 SINGLE 16-BIT MASTER DSP OUTPUT REGISTER (0x4300) ───────────────────
        /**
         * Consolidated 16-Bit Register Word:
         * [15:8]: Master Output Gain (0 - 200, 100 = unity 0 dB)
         * [7:0] : Status Flags (Bit 0: Bypass, Bit 1: 3D, Bit 3-7: Preset Index)
         */
        uint16_t pack_output_register() const {
            uint8_t flags = 0;
            if (is_bypassed_) flags |= 0x01;
            if (surround_3d_) flags |= 0x02;
            flags |= ((active_preset_id_ & 0x1F) << 3);
            return ((uint16_t)master_gain_ << 8) | (uint16_t)flags;
        }

        void unpack_output_register(uint16_t word) {
            master_gain_ = (uint8_t)((word >> 8) & 0xFF);
            uint8_t flags = (uint8_t)(word & 0xFF);
            is_bypassed_ = (flags & 0x01) != 0;
            surround_3d_ = (flags & 0x02) != 0;
            active_preset_id_ = (flags >> 3) & 0x1F;
            recalculate_filters();
        }

        // ── ⚡ EVEREST BUS 0x5442 HARDWARE REGISTER DISPATCH ─────────────────────────
        void dispatch_everest_register(uint16_t reg_addr, float val) {
            if (reg_addr == TITAN_REG_AUDIO_DSP_OUT) {
                unpack_output_register((uint16_t)val);
                return;
            }

            if (reg_addr == TITAN_REG_MASTER_VOLUME) {
                // Volume: 0 - 100% or 0.0 - 2.0
                if (val > 2.0f) set_master_volume(val / 100.0f);
                else set_master_volume(val);
                return;
            }

            if (reg_addr == TITAN_REG_EQ_GAIN) {
                set_master_gain((uint8_t)std::clamp(val, 0.0f, 200.0f));
                return;
            }

            if (reg_addr == TITAN_REG_EQ_FLAGS) {
                uint8_t flags = (uint8_t)val;
                set_bypassed((flags & 0x01) != 0);
                set_surround_3d((flags & 0x02) != 0);
                return;
            }

            // 10-Band dB Gain Registers: 0x3100 - 0x3109
            for (size_t i = 0; i < 10; ++i) {
                if (reg_addr == REG_EQ_BANDS[i]) {
                    set_band_gain(i, val);
                    return;
                }
            }

            // 10-Band Tunable Frequency Registers: 0x4310 - 0x4319
            for (size_t i = 0; i < 10; ++i) {
                if (reg_addr == REG_EQ_FREQS[i]) {
                    set_band_frequency(i, val);
                    return;
                }
            }
        }

        float get_register(uint16_t reg_addr) const {
            if (reg_addr == TITAN_REG_AUDIO_DSP_OUT) return (float)pack_output_register();
            if (reg_addr == TITAN_REG_MASTER_VOLUME) return master_volume_ * 100.0f;
            if (reg_addr == TITAN_REG_EQ_GAIN) return (float)master_gain_;
            if (reg_addr == TITAN_REG_EQ_FLAGS) {
                uint8_t flags = 0;
                if (is_bypassed_) flags |= 0x01;
                if (surround_3d_) flags |= 0x02;
                return (float)flags;
            }

            for (size_t i = 0; i < 10; ++i) {
                if (reg_addr == REG_EQ_BANDS[i]) return bands_db_[i];
                if (reg_addr == REG_EQ_FREQS[i]) return freqs_hz_[i];
            }
            return 0.0f;
        }

        // ── 🛰️ 2-WIRE SERIAL BUS PROTOCOL (I2C/TWI Addr: 0x4A) ─────────────────────
        bool send_2wire_packet(uint8_t dev_addr, uint16_t reg_addr, uint16_t data_word) {
            if (dev_addr != DANPHE_DSP_2WIRE_ADDR) return false;

            if (reg_addr == TITAN_REG_AUDIO_DSP_OUT) {
                unpack_output_register(data_word);
                return true;
            }

            for (size_t i = 0; i < 10; ++i) {
                if (reg_addr == REG_EQ_BANDS[i]) {
                    // Analog 8-bit mapping: 0 = -12dB, 128 = 0dB, 255 = +12dB
                    float db = 0.0f;
                    if (data_word > 128) db = ((float)(data_word - 128) / 127.0f) * 12.0f;
                    else if (data_word < 128) db = ((float)(data_word - 128) / 128.0f) * 12.0f;
                    set_band_gain(i, db);
                    return true;
                }
                if (reg_addr == REG_EQ_FREQS[i]) {
                    set_band_frequency(i, (float)data_word);
                    return true;
                }
            }
            return false;
        }

        uint16_t read_2wire_packet(uint8_t dev_addr, uint16_t reg_addr) const {
            if (dev_addr != DANPHE_DSP_2WIRE_ADDR) return 0;
            if (reg_addr == TITAN_REG_AUDIO_DSP_OUT) return pack_output_register();

            for (size_t i = 0; i < 10; ++i) {
                if (reg_addr == REG_EQ_BANDS[i]) {
                    float db = bands_db_[i];
                    return (uint16_t)std::round(128.0f + (db / 12.0f) * 127.0f);
                }
                if (reg_addr == REG_EQ_FREQS[i]) {
                    return (uint16_t)std::round(freqs_hz_[i]);
                }
            }
            return 0;
        }

        // ── 🎵 Audio Buffer Processing ──────────────────────────────────────────────
        void process_buffer(float* samples, size_t count) {
            if (!samples || count == 0) return;
            float gain_factor = (float)master_gain_ / 100.0f * master_volume_;

            for (size_t s = 0; s < count; ++s) {
                float smp = samples[s];
                if (!is_bypassed_) {
                    for (int b = 0; b < 10; ++b) {
                        smp = filters_[b].process_sample(smp);
                    }
                }
                samples[s] = smp * gain_factor;
            }
        }

        // ── 📊 Frequency Curve Evaluation ──────────────────────────────────────────
        float evaluate_total_gain_db_at(float eval_f) const {
            if (is_bypassed_) return 0.0f;
            float sum_db = 0.0f;
            for (int i = 0; i < 10; ++i) {
                sum_db += filters_[i].evaluate_gain_db_at(eval_f, sample_rate_);
            }
            return sum_db;
        }

        // ── 📄 JSON Serialization ──────────────────────────────────────────────────
        std::string to_json() const {
            std::ostringstream ss;
            ss << std::fixed << std::setprecision(2);
            ss << "{\"status\":\"OK\",\"engine\":\"TitanAudioEngine\",\"version\":\"2.0\","
               << "\"output_register\":\"0x" << std::hex << std::uppercase << pack_output_register() << std::dec << "\","
               << "\"output_register_dec\":" << pack_output_register() << ","
               << "\"master_gain\":" << (int)master_gain_ << ","
               << "\"master_volume\":" << master_volume_ << ","
               << "\"bypassed\":" << (is_bypassed_ ? "true" : "false") << ","
               << "\"surround_3d\":" << (surround_3d_ ? "true" : "false") << ","
               << "\"active_preset_id\":" << (int)active_preset_id_ << ","
               << "\"bands\":[";
            for (size_t i = 0; i < 10; ++i) {
                ss << bands_db_[i] << (i < 9 ? "," : "");
            }
            ss << "],\"frequencies\":[";
            for (size_t i = 0; i < 10; ++i) {
                ss << (int)freqs_hz_[i] << (i < 9 ? "," : "");
            }
            ss << "]}";
            return ss.str();
        }
    };

} // namespace TitanAudio
