/**
 * @file OpenCRSF.ino
 * @brief OpenCRSF — CRSF (ExpressLRS) to PWM converter for ESP32-C3 SuperMini.
 *
 * ╔═══════════════════════════════════════════════════════════╗
 * ║                      OpenCRSF                            ║
 * ║      CRSF / ExpressLRS → 6-channel PWM Servo Output      ║
 * ║                ESP32-C3 SuperMini                         ║
 * ╚═══════════════════════════════════════════════════════════╝
 *
 * This is the top-level sketch.  It owns the three subsystem objects
 * (parser, servo manager, failsafe manager) and the main loop that wires
 * them together.  No protocol logic, servo maths, or failsafe decisions
 * live here — each concern is delegated to its own module.
 *
 * Loop execution flow
 * -------------------
 *  1. crsf.update()         — drain UART FIFO, advance parser FSM
 *  2. Check hasNewFrame()   — if true: forward live channel values to servos
 *                             and notify failsafe manager
 *  3. failsafe.update()     — evaluate signal timeout, drive LED
 *  4. If failsafe active    — overwrite servo outputs with safe positions
 *
 * The loop is entirely non-blocking.  millis() is used for all timing.
 *
 * @project  OpenCRSF
 * @hardware ESP32-C3 SuperMini
 * @board    esp32:esp32:esp32c3  (Arduino IDE 2 board manager)
 * @version  2.2.0 (one-way ESC)
 * @license  MIT
 * @author   OpenCRSF contributors
 */

#include <esp_system.h>
#include <esp_task_wdt.h>
#include "config.h"
#include "crsf.h"
#include "servo.h"
#include "failsafe.h"
#include "drive_mode.h"

// ============================================================
//  Subsystem objects
// ============================================================

/** CRSF frame parser — reads from UART1 at 420 000 baud. */
static CrsfParser  g_crsf;

/** Servo PWM manager — drives 6 outputs via LEDC at 50 Hz. */
static ServoManager g_servo;

/** Failsafe and LED state machine. */
static FailsafeManager g_failsafe;

/** Gear selector and brake logic for the throttle output. */
static DriveMode g_drive;

// ============================================================
//  Diagnostic serial (optional — USB CDC on ESP32-C3)
// ============================================================

/**
 * @brief Baud rate for the USB CDC diagnostic serial port.
 *
 * Used only for boot messages and runtime statistics; disable in
 * production by setting to 0 if the USB pull-up is unwanted.
 */
static constexpr uint32_t DIAG_SERIAL_BAUD = 115200;

/** Interval in milliseconds between diagnostic prints. */
static constexpr uint32_t DIAG_PRINT_INTERVAL_MS = 2000;

/** Timestamp of the last diagnostic print. */
static uint32_t g_lastDiagMs = 0;

// ============================================================
//  Forward declarations
// ============================================================

/**
 * @brief Apply live CRSF channel values to servo outputs.
 *
 * Reads each of the SERVO_CHANNEL_COUNT outputs from the CRSF parser
 * using the channel mapping defined in CHANNEL_MAP[], converts to µs,
 * and calls servo.setChannel().
 */
static void applyLiveChannels();

/**
 * @brief Apply failsafe positions to all servo outputs.
 *
 * Overrides live channel values with the safe positions defined in
 * config.h.  CH3 (index 2) receives the throttle failsafe position;
 * all other channels receive the steering / neutral position.
 */
static void applyFailsafeChannels();

/**
 * @brief Print a brief runtime diagnostic snapshot to Serial.
 *
 * Called every DIAG_PRINT_INTERVAL_MS milliseconds.  Output is
 * human-readable and suitable for Arduino Serial Monitor at 115 200 baud.
 */
static void printDiagnostics();

/** @brief Restart the chip if loop() stops running for WATCHDOG_TIMEOUT_MS. */
static void startWatchdog();

// ============================================================
//  setup()
// ============================================================

void setup()
{
    // Start the outputs first: the ESC needs a stop pulse at power-up, and
    // the USB wait below takes 1.5 s when no computer is connected.
    g_failsafe.begin();   // LED and state machine
    g_servo.begin();      // LEDC PWM — servos at centre, throttle at stop
    g_crsf.begin();       // UART1 at 420 000 baud

    // Diagnostic UART (USB CDC) — available on ESP32-C3 via Serial.
#if ARDUINO_USB_CDC_ON_BOOT && ARDUINO_USB_MODE
    Serial.setTxBufferSize(1024);
#endif
    Serial.begin(DIAG_SERIAL_BAUD);
    // Short non-blocking wait for the USB enumeration to settle.
    // We use millis() to avoid delay().
    const uint32_t bootStart = millis();
    while (!Serial && (millis() - bootStart < 1500u)) {
        // Yield to the RTOS while waiting for CDC host.
    }

    Serial.println(F(""));
    Serial.println(F("╔══════════════════════════════╗"));
    Serial.println(F("║       OpenCRSF v2.2.0-40A    ║"));
    Serial.println(F("║  CRSF → PWM  ESP32-C3        ║"));
    Serial.println(F("╚══════════════════════════════╝"));
    Serial.printf ("  CRSF UART : GPIO%d (RX) / GPIO%d (TX) @ %lu baud\r\n",
                   PIN_CRSF_RX, PIN_CRSF_TX, (unsigned long)CRSF_BAUD);
    Serial.printf ("  Servo CH  : %d channels @ %d Hz\r\n",
                   SERVO_CHANNEL_COUNT, SERVO_FREQ_HZ);
    Serial.printf ("  Failsafe  : %lu ms timeout\r\n", (unsigned long)CRSF_TIMEOUT_MS);
    Serial.println(F(""));

    if (esp_reset_reason() == ESP_RST_TASK_WDT) {
        Serial.println(F("[OpenCRSF] WARNING: restarted by the watchdog"));
    }

    g_lastDiagMs = millis();

    Serial.println(F("[OpenCRSF] Boot complete — waiting for receiver..."));

#if ARDUINO_USB_CDC_ON_BOOT && ARDUINO_USB_MODE
    // Drop diagnostics instead of waiting for the computer. A stalled serial
    // monitor could otherwise block loop(), and the failsafe with it.
    Serial.setTxTimeoutMs(0);
#endif
    startWatchdog();
}

// ============================================================
//  startWatchdog()
// ============================================================

static void startWatchdog()
{
    const esp_task_wdt_config_t config = {
        .timeout_ms     = WATCHDOG_TIMEOUT_MS,
        .idle_core_mask = 0,
        .trigger_panic  = true,
    };
    esp_err_t err = esp_task_wdt_reconfigure(&config);
    if (err == ESP_ERR_INVALID_STATE) {
        err = esp_task_wdt_init(&config);
    }
    enableLoopWDT();   // the Arduino core feeds it before every loop() call

    if (err != ESP_OK || esp_task_wdt_status(nullptr) != ESP_OK) {
        Serial.println(F("[OpenCRSF] ERROR: watchdog is not running"));
    }
}

// ============================================================
//  loop()
// ============================================================

void loop()
{
    // ----------------------------------------------------------
    //  Step 1: Drain UART FIFO and advance the CRSF parser.
    // ----------------------------------------------------------
    g_crsf.update();

    // ----------------------------------------------------------
    //  Step 2: Handle a newly decoded RC frame.
    // ----------------------------------------------------------
    if (g_crsf.hasNewFrame()) {
        // Notify the failsafe manager that the link is alive.
        g_failsafe.onFrameReceived();

        // Apply live channel values — failsafe will override below if needed.
        applyLiveChannels();
    }

    // ----------------------------------------------------------
    //  Step 3: Update failsafe state machine and LED.
    // ----------------------------------------------------------
    g_failsafe.update();

    // ----------------------------------------------------------
    //  Step 4: Override servo outputs when in failsafe.
    // ----------------------------------------------------------
    if (g_failsafe.isFailsafe() || g_failsafe.isNoSignal()) {
        applyFailsafeChannels();
    }

    // ----------------------------------------------------------
    //  Step 5: Periodic diagnostics (optional, non-blocking).
    // ----------------------------------------------------------
    if ((millis() - g_lastDiagMs) >= DIAG_PRINT_INTERVAL_MS) {
        g_lastDiagMs = millis();
        printDiagnostics();
    }
}

// ============================================================
//  applyLiveChannels()
// ============================================================

static void applyLiveChannels()
{
    for (uint8_t i = 0; i < SERVO_CHANNEL_COUNT; ++i) {
        // CHANNEL_MAP translates servo output index → CRSF channel index.
        const uint8_t  crsfCh = CHANNEL_MAP[i];
        uint16_t us           = g_crsf.getChannelUs(crsfCh);

        if (DRIVE_MODE_ENABLED && i == THROTTLE_OUTPUT_INDEX) {
            us = g_drive.update(us,
                                g_crsf.getChannelUs(GEAR_CRSF_CHANNEL),
                                g_crsf.getChannelUs(BRAKE_CRSF_CHANNEL),
                                millis());
        }
        g_servo.setChannel(i, us);
    }
}

// ============================================================
//  applyFailsafeChannels()
// ============================================================

static void applyFailsafeChannels()
{
    g_drive.onLinkLost();

    for (uint8_t i = 0; i < SERVO_CHANNEL_COUNT; ++i) {
        const uint16_t us = (i == THROTTLE_OUTPUT_INDEX)
            ? FailsafeManager::failsafeThrottleUs()
            : FailsafeManager::failsafeSteeringUs();

        g_servo.setChannel(i, us);
    }
}

// ============================================================
//  printDiagnostics()
// ============================================================

static void printDiagnostics()
{
    const char* stateStr = "UNKNOWN";
    switch (g_failsafe.linkState()) {
        case LinkState::NO_SIGNAL:  stateStr = "NO_SIGNAL";  break;
        case LinkState::CONNECTED:  stateStr = "CONNECTED";  break;
        case LinkState::FAILSAFE:   stateStr = "FAILSAFE";   break;
    }

    Serial.printf("[Diag] State=%-10s | Frames=%lu | CRCerr=%lu | LostMs=%lu\r\n",
                  stateStr,
                  (unsigned long)g_crsf.frameCount(),
                  (unsigned long)g_crsf.crcErrorCount(),
                  (unsigned long)g_crsf.msSinceLastFrame());

    if (DRIVE_MODE_ENABLED) {
        const char gear = g_drive.gear() == Gear::DRIVE   ? 'D'
                        : g_drive.gear() == Gear::REVERSE ? 'R' : 'P';
        Serial.printf("       Gear=%c%s\r\n", gear,
                      g_drive.isLocked() ? "  (lower the throttle to unlock)" : "");
    }

    // Print all six servo output values.
    Serial.print(F("       Servos: "));
    for (uint8_t i = 0; i < SERVO_CHANNEL_COUNT; ++i) {
        Serial.printf("CH%d=%4uus", i + 1, g_servo.getChannel(i));
        if (i < SERVO_CHANNEL_COUNT - 1u) Serial.print(F("  "));
    }
    Serial.println();
}

