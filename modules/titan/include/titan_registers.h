#ifndef TITAN_REGISTERS_H
#define TITAN_REGISTERS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// ═════════════════════════════════════════════════════════════════════
// 🗺️ TITAN 2-BYTE (16-BIT: 0 - 65,535) MEMORY REGISTER MAP
// ═════════════════════════════════════════════════════════════════════

// 1. Core & Page Navigation Registers (0 - 999)
#define REG_BUS_STATUS           1
#define REG_BUS_HEARTBEAT        2    // Heartbeat ticker (Updated with 8-bit rolling token)
#define REG_SECURITY_TOKEN       3    // Current 8-bit Rolling Security Token (0-255)
#define REG_SECURITY_STATUS      4    // 0 = Open/Local, 1 = Secured/Rolling, 2 = Locked Out
#define REG_SECURITY_FAILURES    5    // Consecutive auth failure counter (Auto-lockout at 3)
#define REG_ACTIVE_SCREEN        10   // 10 = Active Screen ID
#define REG_DRAWER_STATE         11   // 0 = Closed, 1 = Open
#define REG_THEME_MODE           12   // 0 = Light, 1 = Dark, 2 = OLED

// System Clock & Patro / Miti Registers (30 - 49)
#define REG_TIME_HOUR            30   // 0 - 23 Hour (NPT)
#define REG_TIME_MIN             31   // 0 - 59 Minute
#define REG_TIME_SEC             32   // 0 - 59 Second
#define REG_DATE_BS_YEAR         33   // Bikram Sambat Year (e.g. 2083)
#define REG_DATE_BS_MONTH        34   // 1 - 12 (Baisakh .. Chaitra)
#define REG_DATE_BS_GATE         35   // 1 - 32 (Day of month)
#define REG_DATE_BS_BAR          36   // 0 - 6 (Aaitabar=0 .. Shanibar=6)
#define REG_DATE_AD_YEAR         37   // Gregorian Year
#define REG_DATE_AD_MONTH        38   // 1 - 12
#define REG_DATE_AD_DAY          39   // 1 - 31

// Error Management & Telemetry Registers (90 - 99)
#define REG_ERROR_MASTER         90   // Master Error Status: 0=OK, 1=WARN, 2=ERROR, 3=FATAL
#define REG_ERROR_COUNT          91   // Cumulative error count
#define REG_ERROR_MODULE         92   // Node ID / Module of last error
#define REG_ERROR_CODE           93   // Numeric error code of last error
#define REG_ERROR_SEVERITY       94   // Severity of last error (1..4)
#define REG_ERROR_JSON           99   // Rich JSON payload descriptor / sub-register

// 2. UI & Visual Components (1,000 - 9,999)
#define REG_KEYPAD_DIAL_BUFFER   1000 // Current dial string / buffer
#define REG_KEYPAD_LAST_KEY      1001 // Last key pressed ('0'..'9', '*', '#')
#define REG_KEYPAD_DTMF_TONE     1002 // Currently playing DTMF tone
#define REG_LCD_LINE_1           1010 // 16x2 Character LCD Top Line (16 chars)
#define REG_LCD_LINE_2           1011 // 16x2 Character LCD Bottom Line (16 chars)
#define REG_SPEEDOMETER_VALUE    1020 // 0 - 240 Speedometer gauge
#define REG_VU_METER_LEFT        1021 // Audio VU Left (0 - 100)
#define REG_VU_METER_RIGHT       1022 // Audio VU Right (0 - 100)

// 3. Database & Storage Space (10,000 - 19,999)
#define REG_DB_CONTACT_BASE      10000 // Contact IDs: 10000 + Contact ID
#define REG_DB_CALLLOG_BASE      15000 // Call Log IDs: 15000 + Log ID
#define REG_DB_PROFILE_USER      19000 // Current User Profile Memory

// 4. Hardware Relays & GPIO Coils (20,000 - 29,999)
#define REG_RELAY_BASE           20000 // Relay IDs: 20000 + Relay Index (1..256)
#define REG_RELAY_1              20001
#define REG_RELAY_2              20002
#define REG_SOLENOID_LOCK        20010 // Solenoid pulse trigger
#define REG_GPIO_OUTPUT_MASK     20100 // 32-bit digital output bitmask

// 5. Sensors & Telemetry (30,000 - 39,999)
#define REG_SENSOR_CPU_LOAD      30001 // 0 - 100%
#define REG_SENSOR_BATTERY_ADC   30002 // Millivolts / Percentage
#define REG_SENSOR_TEMPERATURE   30003 // Degrees Celsius * 10 (-40°C..+125°C -> -400..+1250)
#define REG_SENSOR_WIFI_RSSI     30004 // Signal strength in dBm (-30dBm..-95dBm)

// 6. 🎛️ ANALOG BYTE & HARDWARE REGISTERS (Bank 0x40 - 0x4F: 0x4000 - 0x44FF)
// Audio Sliders (0x4000 - 0x401F / 16384 - 16415)
#define REG_AUDIO_MASTER_VOL     0x4000 // 0 - 255 (0% to 200% Gain)
#define REG_AUDIO_PAN_STEREO     0x4001 // 0 - 255 (128 = Center)
#define REG_AUDIO_DENOISE_AI     0x4002 // 0 - 255 (AI Noise Gate)
#define REG_AUDIO_CLARITY        0x4003 // 0 - 255 (Voice Exciter)
#define REG_AUDIO_DUCKING        0x4004 // 0 - 255 (Sidechain Ducking)
#define REG_AUDIO_REVERB         0x4005 // 0 - 255 (Reverb Wet/Dry)

// Video Compositing Sliders (0x4100 - 0x411F / 16640 - 16671)
#define REG_VIDEO_OPACITY        0x4100 // 0 - 255 (Alpha 0% - 100%)
#define REG_VIDEO_SCALE          0x4101 // 0 - 255 (Scale 100% - 400%)
#define REG_VIDEO_ROTATION       0x4102 // 0 - 255 (Angle 0° - 360°)
#define REG_VIDEO_POS_X          0x4103 // 0 - 255 (Canvas X: 128 Center)
#define REG_VIDEO_POS_Y          0x4104 // 0 - 255 (Canvas Y: 128 Center)
#define REG_VIDEO_CORNER_RADIUS  0x4105 // 0 - 255 (PiP Rounding)
#define REG_VIDEO_BLUR           0x4106 // 0 - 255 (DoF Blur)

// Color Grading Sliders (0x4200 - 0x421F / 16896 - 16927)
#define REG_COLOR_EXPOSURE       0x4200 // 0 - 255 (Exposure / Backlight)
#define REG_COLOR_CONTRAST       0x4201 // 0 - 255 (Gamma S-Curve)
#define REG_COLOR_SATURATION     0x4202 // 0 - 255 (Color Saturation)
#define REG_COLOR_TEMP_KELVIN    0x4203 // 0 - 255 (2000K - 9000K)
#define REG_COLOR_TINT_MAGENTA   0x4204 // 0 - 255 (Tint Balance)
#define REG_COLOR_HIGHLIGHTS     0x4205 // 0 - 255 (Highlight Roll-off)
#define REG_COLOR_SHADOWS        0x4206 // 0 - 255 (Shadow Lift)

// Hardware GPIO & PWM Out (0x4300 - 0x431F / 17152 - 17183)
#define REG_GPIO_PWM_STUDIO_LIGHT 0x4300 // 0 - 255 (PWM Dimmer)
#define REG_GPIO_PWM_MOTOR_FADER  0x4301 // 0 - 255 (Motor Slider Track)
#define REG_GPIO_TALLY_INDICATOR  0x4302 // 0 - 255 (Tally Light)

// Network & Analog Level Gauges (0x4400 - 0x441F / 17408 - 17439)
#define REG_GAUGE_WIFI_RSSI      0x4400 // 0 - 255 (WiFi Signal Strength)
#define REG_GAUGE_BATTERY_LEVEL  0x4401 // 0 - 255 (Battery Charge %)
#define REG_GAUGE_CELLULAR_RSSI  0x4402 // 0 - 255 (4G/5G Signal Bars)
#define REG_GAUGE_VOLUME_LEVEL   0x4403 // 0 - 255 (Speaker Level)

// Universal Studio SISO & Motion Animation Registers (0x4700 - 0x471F / 18176 - 18207)
#define REG_ANIM_STAGE           0x4700 // 0=in, 1=overall, 2=out, 3=trans, 4=hover, 5=scroll, 6=click, 7=loop
#define REG_ANIM_OPCODE          0x4701 // 0x00 - 0xFF (256 Animations)
#define REG_ANIM_DURATION        0x4702 // Duration in 100ms units (e.g. 8 = 0.8s)
#define REG_ANIM_EASING          0x4703 // 0=Cubic, 1=Linear, 2=Ease, 3=EaseIn, 4=EaseOut, 5=EaseInOut, 6=Spring
#define REG_ANIM_TARGET          0x4704 // Target Element / Layer ID
#define REG_ANIM_TRIGGER         0x4705 // 1=Trigger Now, 2=Pause, 3=Reset

// 7. User Custom & Dynamic Extension Space (40,000 - 65,535)
#define REG_CUSTOM_BASE          40000

// ═════════════════════════════════════════════════════════════════════
// 🛠️ SIGNED REGISTER HELPER FUNCTIONS (int16_t & int32_t Support)
// ═════════════════════════════════════════════════════════════════════

/**
 * Encodes temperature in deci-Celsius (-400 to +1250 for -40.0°C to +125.0°C)
 * as a signed 16-bit register value.
 */
static inline int16_t titan_reg_encode_temperature(int16_t deci_celsius) {
    return deci_celsius;
}

/**
 * Decodes signed 16-bit register value to temperature in deci-Celsius.
 */
static inline int16_t titan_reg_decode_temperature(int16_t reg_val) {
    return reg_val;
}

/**
 * Converts float temperature in Celsius (-40.0 to +125.0) to deci-Celsius int16_t.
 */
static inline int16_t titan_reg_encode_temp_float(float celsius) {
    return (int16_t)(celsius * 10.0f);
}

/**
 * Converts deci-Celsius int16_t register value to float temperature in Celsius.
 */
static inline float titan_reg_decode_temp_float(int16_t reg_val) {
    return ((float)reg_val) / 10.0f;
}

/**
 * Encodes signed WiFi/Cellular RSSI in dBm (-95 dBm to -30 dBm) as signed 16-bit.
 */
static inline int16_t titan_reg_encode_rssi(int16_t rssi_dbm) {
    return rssi_dbm;
}

/**
 * Decodes signed 16-bit register value to RSSI dBm.
 */
static inline int16_t titan_reg_decode_rssi(int16_t reg_val) {
    return reg_val;
}

/**
 * Encodes a signed 32-bit integer (-2,147,483,648 to +2,147,483,647) into two 16-bit register words.
 */
static inline void titan_reg_encode_int32(int32_t value, uint16_t* high_word, uint16_t* low_word) {
    uint32_t uval = (uint32_t)value;
    if (high_word) *high_word = (uint16_t)((uval >> 16) & 0xFFFF);
    if (low_word)  *low_word  = (uint16_t)(uval & 0xFFFF);
}

/**
 * Decodes two 16-bit register words into a signed 32-bit integer preserving two's complement.
 */
static inline int32_t titan_reg_decode_int32(uint16_t high_word, uint16_t low_word) {
    uint32_t uval = ((uint32_t)high_word << 16) | (uint32_t)low_word;
    return (int32_t)uval;
}

/**
 * Encodes signed modifier flags (combining 16-bit flag bitmask and signed 16-bit modifier).
 */
static inline int32_t titan_reg_encode_signed_modifier(uint16_t flags, int16_t modifier) {
    uint32_t uval = ((uint32_t)flags << 16) | ((uint32_t)(uint16_t)modifier);
    return (int32_t)uval;
}

/**
 * Decodes signed modifier value from packed 32-bit register modifier word.
 */
static inline int16_t titan_reg_decode_signed_modifier(int32_t packed_val) {
    return (int16_t)((uint32_t)packed_val & 0xFFFF);
}

/**
 * Decodes flag bits from packed 32-bit register modifier word.
 */
static inline uint16_t titan_reg_decode_modifier_flags(int32_t packed_val) {
    return (uint16_t)(((uint32_t)packed_val >> 16) & 0xFFFF);
}

/**
 * 🌟 Clamps an integer to uint8_t (0 - 255) for Analog Byte Channels.
 */
static inline uint8_t titan_reg_clamp_u8(int32_t val) {
    if (val < 0) return 0;
    if (val > 255) return 255;
    return (uint8_t)val;
}

/**
 * 🌟 Clamps an integer to int8_t (-128 to +127) for Signed DSP Channels.
 */
static inline int8_t titan_reg_clamp_i8(int32_t val) {
    if (val < -128) return -128;
    if (val > 127) return 127;
    return (int8_t)val;
}

/**
 * 🌟 Clamps an integer to uint16_t (0 - 65,535) for 16-Bit Extended Analog Word Channels.
 * Used for Playhead Timecode (ms), 4K Frame Numbers, ADC Sensors, and Timeline Clocks.
 */
static inline uint16_t titan_reg_clamp_u16(int32_t val) {
    if (val < 0) return 0;
    if (val > 65535) return 65535;
    return (uint16_t)val;
}

/**
 * Encodes an unsigned 8-bit analog value (0-255) into a 16-bit register word.
 */
static inline uint16_t titan_reg_encode_analog(uint8_t analog_byte) {
    return (uint16_t)analog_byte;
}

/**
 * Decodes a 16-bit register word into an unsigned 8-bit analog value (0-255).
 */
static inline uint8_t titan_reg_decode_analog(uint16_t reg_val) {
    return titan_reg_clamp_u8((int32_t)reg_val);
}

/**
 * Encodes an unsigned 16-bit analog word (0 - 65535) into a 16-bit register word.
 */
static inline uint16_t titan_reg_encode_analog16(uint16_t analog_word) {
    return analog_word;
}

/**
 * Decodes a 16-bit register word into an unsigned 16-bit analog word (0 - 65535).
 */
static inline uint16_t titan_reg_decode_analog16(uint16_t reg_val) {
    return titan_reg_clamp_u16((int32_t)reg_val);
}

#ifdef __cplusplus
}
#endif

#endif // TITAN_REGISTERS_H
