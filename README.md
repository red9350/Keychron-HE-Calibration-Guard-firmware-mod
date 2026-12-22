# Keychron HE Calibration Guard

A firmware mod for **Keychron HE boards** and
[Keychron's QMK firmware](https://github.com/Keychron/qmk_firmware).

The stock firmware keeps adjusting each key's calibration while you type
(auto-calibration) and **saves** the results. A few very hard presses can leave a key
with a bad bottom-out point. With this add-on:

- Auto-calibration still works while the keyboard is on, but **its results are only stored in the keyboard's RAM**. Only your **manual calibration** will be saved permanently.
- **Every 10 seconds (adjustable)** the live values are reset to the saved ones, so whatever
  auto-calibration learned in the meantime is thrown away.

The idea of not saving auto-calibration follows what others have done (for example
[pull request 473](https://github.com/Keychron/qmk_firmware/pull/473)); the periodic
reset is added on top.

> Community project, not affiliated with or endorsed by Keychron or the QMK
> project. Flashing custom firmware is at your own risk. You can always go back
> to the stock firmware (see [Going back to stock](#going-back-to-stock)).

> Jump to [Build and flash](#build-and-flash) for compilation instructions.

## Files

| File | What it is |
|---|---|
| `calibration_guard.patch` | A git patch to change Keychron's `analog_matrix.c` and `analog_matrix.h`. Needed because the calibration data is private to that file. |
| `calibration_guard.c` | The settings and the periodic reset. Goes in your keymap folder. |

With the git patch applied but without `calibration_guard.c`, the firmware behaves as stock.


## Good to know

- **Short intervals limit auto-calibration.** Each reset also restarts
  auto-calibration's tracking, and it needs a couple of good presses of a key before it
  changes that key. At 10 seconds, only keys you press repeatedly within that window get
  adjusted, and only until the next reset. Raise the interval if you want
  auto-calibration to have more effect.
- **At start-up** the stock firmware re-measures the resting point of every key, and for
  keys that moved noticeably it uses a generic bottom-out value. That is not saved; the
  first reset (after one interval, 10s by default) replaces it with your saved calibration.
- **Resting point drift.** If the resting point drifts (for instance with temperature),
  resetting it to the saved value undoes the correction until auto-calibration learns it
  again. If keys misbehave after a reset, set `CALGUARD_RESTORE_REST_POSITION` to
  `false` and recompile - reflash, or manually calibrate in the launcher.
- If Keychron changes `analog_matrix.c`, the patch may stop applying. Written against
  commit `57e682c`. In case it's not compatible anymore, see the [Applying the Calibration Guard changes by hand](#applying-the-calibration-guard-changes-by-hand) section.

  
 ## Requirements

- A Keychron keyboard (this guide is for the **K10 HE** (ANSI or ISO)).
- A computer with Python 3 and Git, to build the firmware.
- Roughly 10 minutes and a USB cable. The wireless dongle doesn't need to be
  flashed, only the keyboard.
  

## Settings

Edit the values in the `SETTINGS` block of `calibration_guard.c`, then compile and
flash again. The default is written above each one.

| Setting | Default | Allowed | What it does |
|---|---|---|---|
| `CALGUARD_SAVE_AUTO_CALIBRATION` | `false` | `true` or `false` | `false`: auto-calibration is never saved. `true`: stock behaviour. |
| `CALGUARD_RESTORE_INTERVAL_SEC` | `10` | 0 to 86400 | Seconds between resets to the saved values. `0` = never. |
| `CALGUARD_RESTORE_REST_POSITION` | `true` | `true` or `false` | `true`: reset both the bottom-out and the resting point. `false`: reset only the bottom-out point. |

For example, to reset every 3 minutes (180 seconds) and leave the resting point alone:

```c
#define CALGUARD_RESTORE_INTERVAL_SEC 180
#define CALGUARD_RESTORE_REST_POSITION false
```


## How it works

- The git patch makes auto-calibration ask `auto_calibration_save_kb()` before saving. It
  also keeps the in-memory copy of the saved values untouched, so a later manual
  calibration can't write auto-calibrated values along with its own.
- It adds the `analog_matrix_restore_saved_calibration()` method, which copies the saved values
  over the live ones and restarts auto-calibration's tracking.
- `matrix_scan_user()` calls it once per interval. It waits until no key is pressed, and
  does nothing while a calibration is running.

  
## Build and flash

1. Install the QMK CLI and get the firmware source

	```bash
	python3 -m pip install qmk
	qmk setup Keychron/qmk_firmware
	```

This clones Keychron's repository to `~/qmk_firmware` and installs the build
tools. Answer `y` when it asks to install missing dependencies. On Windows, use
the [QMK MSYS](https://msys.qmk.fm/) environment and run the same commands in
it.

2. Apply the git patch:

   ```bash
   cd ~/qmk_firmware
   git apply /path/to/calibration_guard.patch
   ```

3. Make a keymap (use `iso` instead of `ansi` if you have the ISO model):

   ```bash
   cd ~/qmk_firmware/keyboards/keychron/k10_he/ansi/keymaps
   cp -r keychron calguard
   cp /path/to/calibration_guard.c calguard/
   ```
   
   To combine it with my other firmware mods ([Lock light](https://github.com/red9350/Keychron-Lock-Indicator-firmware-mod) and [HE Profile switch](https://github.com/red9350/Keychron-HE-OS-Switch-Profiles-firmware-mod)), put all the `.c` files in
	one keymap folder and list them in a single `rules.mk` containing:

	```make
	VIA_ENABLE = yes
	SRC += calibration_guard.c lock_indicator.c os_switch_profile.c
	```

4. Compile:

   ```bash
   cd ~/qmk_firmware
   qmk compile -kb keychron/k10_he/ansi -km calguard
   qmk flash   -kb keychron/k10_he/ansi -km calguard
   ```
   
5. Flash:

	Put the keyboard into bootloader mode (from Keychron's instructions for this
	board):

	1. Disconnect the USB cable.
	2. Set the mode switch to **Cable**.
	3. Hold down the **Esc** key (or press the reset button underneath the space
		bar) and keep it held.
	4. Plug the USB cable back in.

	Then either let QMK flash it:

	```bash
	qmk flash -kb keychron/k10_he/ansi -km locklight
	```

	or open `keychron_k10_he_ansi_locklight.bin` in
	[QMK Toolbox](https://github.com/qmk/qmk_toolbox) and press **Flash**. The
	keyboard restarts on its own when it's done.

	Flashing can reset settings stored on the keyboard, so check your lighting and
	key remaps in [Keychron Launcher](https://launcher.keychron.com/) afterwards.   

6. **Run a manual calibration** in [Keychron Launcher](https://launcher.keychron.com/).
   Values that the stock firmware auto-saved earlier stay in the keyboard until you do.

To undo the patch:

```bash
cd ~/qmk_firmware
git checkout keyboards/keychron/common/analog_matrix
```
  
  
  
  # Applying the Calibration Guard changes by hand

Use this if `git apply calibration_guard.patch` fails because Keychron changed the code.

Both files are in `keyboards/keychron/common/analog_matrix/`. Search for the names
below rather than relying on line numbers.

## 0. Try an automatic merge first

```bash
cd ~/qmk_firmware
git apply --3way /path/to/calibration_guard.patch
```

If it reports conflicts, fix the marked sections using the steps below. To start over:

```bash
git checkout HEAD -- keyboards/keychron/common/analog_matrix
```

## 1. Find the relevant code

```bash
cd ~/qmk_firmware/keyboards/keychron/common/analog_matrix
grep -n "save_calibration_value\|saved_calib_values\|auto_caliration_check\|cali_state" analog_matrix.c
```

- `calib_values` are the **live** values used while typing.
- `saved_calib_values` is the in-memory copy of the **permanently saved** values.
- `save_calibration_value(row, col)` (singular) pemanently saves one key's travel data. Auto-calibration uses it.
  **This is the one to block.**
- `save_calibration_values()` (plural) saves all keys. Manual calibration uses it.
  **Leave it alone.**
- `auto_caliration_check` is misspelled in Keychron's code (no "b"). Search for it that way.

## 2. Block the automatic save (`analog_matrix.c`)

Inside `auto_caliration_check()`, find this:

```c
/* Save */
saved_calib_values[row][col].zero_travel = calib_values[row][col].zero_travel;
saved_calib_values[row][col].full_travel = calib_values[row][col].full_travel;
save_calibration_value(row, col);
```

Wrap all three statements in the condition:

```c
/* Save */
if (auto_calibration_save_kb()) {
    saved_calib_values[row][col].zero_travel = calib_values[row][col].zero_travel;
    saved_calib_values[row][col].full_travel = calib_values[row][col].full_travel;
    save_calibration_value(row, col);
}
```

The two assignments must be inside too. Otherwise the reset would restore
auto-calibrated values, and a later manual calibration could save them.

## 3. Add the two functions (`analog_matrix.c`)

Paste this just **above** `void auto_caliration_check(...)`, which is below
`auto_calibration_init()`:

```c
/* Calibration guard: whether auto-calibration results may be saved permanently.
 * Stock behaviour is true; a keymap can override this. */
__attribute__((weak)) bool auto_calibration_save_kb(void) {
    return true;
}

/* Calibration guard: put the live calibration back to the permanently saved one.
 * Does nothing and returns false while a calibration is in progress. */
bool analog_matrix_restore_saved_calibration(bool restore_zero_travel) {
    if (cali_state != CALIB_OFF) return false;

    for (uint8_t r = 0; r < MATRIX_ROWS; r++) {
        for (uint8_t c = 0; c < MATRIX_COLS; c++) {
            if ((analog_matrix_mask[r] & (0x01U << c)) == 0) continue;
            if (restore_zero_travel) calib_values[r][c].zero_travel = saved_calib_values[r][c].zero_travel;
            calib_values[r][c].full_travel = saved_calib_values[r][c].full_travel;
        }
    }
    update_default_travel();
    update_travel_configs();
    update_scale_factors();
    auto_calibration_init();
    return true;
}
```

The three `update_...` calls are the ones auto-calibration itself makes after changing
`calib_values`. If Keychron's version of `auto_caliration_check()` now calls different
functions there, call those instead.

## 4. Declare them (`analog_matrix.h`)

Add these next to the other function declarations, for example after
`analog_matrix_calibrating`:

```c
bool         auto_calibration_save_kb(void);
bool         analog_matrix_restore_saved_calibration(bool restore_zero_travel);
```

## 5. Check the result

Look for **new** places that save during normal use:

```bash
grep -n "save_calibration\|OFFSET_CALIBRATED_DATA_START" analog_matrix*.c
```

Anything that writes calibration outside manual calibration and first-time setup may
need the same condition.

Then compile:

```bash
cd ~/qmk_firmware
qmk compile -kb keychron/k10_he/ansi -km calguard
```

A successful build doesn't prove that step 2 is in place, so check it by eye:

```bash
git diff keyboards/keychron/common/analog_matrix
```

## 6. Save your new patch

Once it works, replace the old patch so you don't have to do this again:

```bash
git diff keyboards/keychron/common/analog_matrix > calibration_guard.patch
```

## If the code has changed a lot

The goal stays the same:

1. Auto-calibration may change the live values, but must not write them to memory or to
   the in-memory copy of the saved values.
2. A function copies the saved values over the live ones, recalculates whatever is
   derived from them, and restarts auto-calibration's tracking.
3. That function does nothing during a calibration.

Keep the names `auto_calibration_save_kb` and
`analog_matrix_restore_saved_calibration`, so you won't need to change `calibration_guard.c` too.


### Going back to stock

Flash Keychron's official firmware the same way (QMK Toolbox, or Keychron's
firmware page), or compile the unmodified keymap:

```bash
cd ~/qmk_firmware
git checkout keyboards/keychron/k10_he/
qmk compile -kb keychron/k10_he/ansi -km keychron
```
