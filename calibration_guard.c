/* Calibration guard for the Keychron K10 HE
 * =========================================
 *
 * The stock firmware keeps adjusting each key's calibration while you type
 * (auto-calibration) and saves the results permanently. A few very hard presses
 * can then leave a key with a bad bottom-out point. With this add-on:
 *
 *   1. Auto-calibration still works while the keyboard is on, but its results are
 *      not saved. The permanently saved values are the ones from your last manual
 *      calibration (in Keychron Launcher).
 *   2. Every few seconds the live values are reset to those saved values, so
 *      whatever auto-calibration learned in the meantime is thrown away.
 *
 * REQUIRES the calibration_guard.patch change to Keychron's analog_matrix.c.
 * Run a manual calibration once after flashing, because values that the stock
 * firmware auto-saved earlier are still in the keyboard's memory until then.
 */
#include QMK_KEYBOARD_H
#include "analog_matrix.h"

/* ===================== SETTINGS: edit the values here ===================== */

// Default: false. false = auto-calibration results are never saved permanently.
// true = save them, as the stock firmware does.
#define CALGUARD_SAVE_AUTO_CALIBRATION false

// Default: 10. Seconds between resets of the live calibration to the saved one
// (allowed: 0 to 86400; 0 = never reset).
#define CALGUARD_RESTORE_INTERVAL_SEC 10

// Default: true. true = reset both the bottom-out point and the resting point.
// false = reset only the bottom-out point and keep the resting point the
// keyboard has measured since it started.
#define CALGUARD_RESTORE_REST_POSITION true

/* ========================== end of settings =============================== */

_Static_assert(CALGUARD_SAVE_AUTO_CALIBRATION == true || CALGUARD_SAVE_AUTO_CALIBRATION == false, "CALGUARD_SAVE_AUTO_CALIBRATION must be true or false");
_Static_assert(CALGUARD_RESTORE_INTERVAL_SEC >= 0 && CALGUARD_RESTORE_INTERVAL_SEC <= 86400, "CALGUARD_RESTORE_INTERVAL_SEC must be 0-86400");
_Static_assert(CALGUARD_RESTORE_REST_POSITION == true || CALGUARD_RESTORE_REST_POSITION == false, "CALGUARD_RESTORE_REST_POSITION must be true or false");

// Asked by the patched auto-calibration before it saves anything.
bool auto_calibration_save_kb(void) {
    return CALGUARD_SAVE_AUTO_CALIBRATION;
}

// Runs on every matrix scan. matrix_scan_user() is used (instead of housekeeping) so this
// can be combined with my other firmware mods.
void matrix_scan_user(void) {
    static uint32_t last_restore = 0; // the first reset is one interval after start

    if (CALGUARD_RESTORE_INTERVAL_SEC == 0) return;
    if (timer_elapsed32(last_restore) < (uint32_t)CALGUARD_RESTORE_INTERVAL_SEC * 1000UL) return;

    // Don't change values under a finger: wait until no key is pressed and try
    // again on a later scan.
    for (uint8_t row = 0; row < MATRIX_ROWS; row++) {
        if (matrix_get_row(row)) return;
    }

    // Returns false during a calibration, so we simply try again later.
    if (analog_matrix_restore_saved_calibration(CALGUARD_RESTORE_REST_POSITION)) {
        last_restore = timer_read32();
    }
}
