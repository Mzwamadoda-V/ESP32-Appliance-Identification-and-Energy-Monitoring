#pragma once
#include <cstdint>
constexpr char FIRMWARE_VERSION[] = "2.4.0-current-learn";
// TARGET: classic dual-core ESP32-WROOM / ESP32 Dev Module, NOT C3/S2/S3.
// Real raw-signature learning. Verify the physical interface before using inputs.
constexpr bool DEMO_MODE = false;
constexpr bool CALIBRATED = false;
constexpr char AP_NAME[] = "Vezile-Energy";
constexpr char AP_PASSWORD[] = ""; // Replace before use, >=8 characters.
#ifdef ARDUINO
static_assert(sizeof(AP_PASSWORD) >= 9, "Set a local AP password before flashing");
#endif
constexpr int OLED_SCK = 18, OLED_MOSI = 23;
constexpr int OLED_RST = 16, OLED_DC = 17, OLED_CS = 27;
constexpr int VOLTAGE_GPIO = 34, CURRENT_GPIO = 35;
constexpr int VOLTAGE_ADC_CHANNEL = 6, CURRENT_ADC_CHANNEL = 7;
constexpr int SAMPLE_HZ = 12800; // per channel; ADC total = 25600 conversions/s
constexpr int WINDOW_N = 2048;   // 160 ms, eight nominal 50 Hz cycles
// Conservative software margins in ADC COUNTS, not mV or guaranteed clipping
// limits. Preserved from 2.3.0 until actual waveform range is established.
constexpr uint16_t ADC_LOW_GUARD = 150, ADC_HIGH_GUARD = 3800;
// Scale: physical RMS / measured waveform RMS in ADC COUNTS. Defaults are
// placeholders, intentionally blocked from energy billing by CALIBRATED=false.
constexpr float VOLTS_PER_COUNT = 1.0f;
constexpr float AMPS_PER_COUNT = 0.1f;
// Additional current delay relative to voltage, in per-channel samples.
// 0 already corrects the nominal half-sample multiplexing offset.
// Calibrate with a resistive load and verify against reactive/nonlinear loads.
constexpr float PHASE_SAMPLES = 0.0f; // supported range -16 to +16
constexpr float TARIFF_R_PER_KWH = 3.00f; // EXAMPLE flat energy rate, edit yours
constexpr float HIGH_POWER_W = 3500.0f; // informational threshold, not protection
constexpr float MIN_VOLTAGE_V = 180.0f, MAX_VOLTAGE_V = 260.0f;
constexpr float MIN_CURRENT_A = 0.05f; // tune from measured noise, not assumed
constexpr float EVENT_W = 40.0f;
constexpr int STABLE_WINDOWS = 3;
constexpr uint32_t DATA_STALE_MS = 2500;
constexpr uint32_t CHECKPOINT_MS = 60000;
constexpr uint32_t OLED_PERIOD_MS = 500;

// Structured USB telemetry for the Node-RED desktop bridge.
constexpr bool SERIAL_TELEMETRY_ENABLED = true;
constexpr uint32_t SERIAL_TELEMETRY_MS = 1000;

// Nominal spectral reference only; not a measured mains frequency.
constexpr float RECOGNITION_HZ=50.f;
static_assert(!DEMO_MODE && !CALIBRATED,"Current recognition edition requires raw real-sensor mode");

