# VESC firmware for the Makerbase 75200 V2, with corrected current measurement

This is my fork of the [VESC firmware](https://github.com/vedderb/bldc), based on version 7.00. It adds **one board target** for the [Makerbase MKSESC 75200 V2](https://makerbase3d.com/product/makerbase-vesc-75200-v2/) that shows and limits the real current, also at full throttle.

<img src="documentation/mks_75200_v2/board.png" width="480" alt="Control board of my Makerbase MKSESC 75200 V2">

*The control board of my controller, marked "MKSESC 75200 V2.0".*

- **Problem:** my controller showed 17 to 23 % too little battery current at high speed, so the current limits acted too late.
- **Fix:** the firmware now compensates for the slow current amplifiers and for a common offset of the three sensors.
- **Result:** the display is within 2.4 % of the battery BMS from 9,000 ERPM to full throttle at up to 140 A motor current, and 3.3 % too low at 160 A. At full throttle I tested it up to 100 A.

![Error of the displayed battery current before and after the fix](documentation/mks_75200_v2/before_after.svg)

This is a private project and not an official VESC or Makerbase release. The original README is here: [README_VESC.md](README_VESC.md).

## What was wrong

The 75200 V2 measures the motor current with shunts below the low side FETs. A phase can only be measured while its low side FET is on.

1. **Too little time at full throttle.** The current amplifiers need a few microseconds to settle. At full throttle the window of the highest phase is only about 1 to 3 µs long, so this phase reads far too low.
2. **Common offset.** Under load, all three sensors read a few amps too high. When the firmware uses only two of them and calculates the third, this offset goes in twice.
3. **Wrong scale.** At the same displayed current, the controller made about 10 % less torque than my second VESC.

![Settling of the low side current amplifier](documentation/mks_75200_v2/settling.svg)

## What I changed

| File | Change |
|---|---|
| [hw_fsesc_75_200_alu_mks_v2.h](hwconf/flipsky/hw_fsesc_75_200_alu_mks_v2.h) / [.c](hwconf/flipsky/hw_fsesc_75_200_alu_mks_v2.c) | New board target. It uses the existing `fsesc_75_200_alu` profile and adds the current scale (0.905) and the two settling constants. |
| [foc_low_side_comp.h](motor/foc_low_side_comp.h) | The correction itself, with the formula in the comments. |
| [mcpwm_foc.c](motor/mcpwm_foc.c) | 18 added lines that call the correction right after the current is read. |
| [tests/low_side_comp](tests/low_side_comp) | Small test of the formula that runs on a PC. |

`mcpwm_foc.c` is shared by all boards. The correction is only compiled in if a board defines `HW_LOW_SIDE_SETTLE_TAU_US`, and only the new target does that. For the normal `fsesc_75_200_alu` target I compared the generated code of this file: apart from two embedded line numbers it is the same as before.

<details>
<summary><b>How the correction works</b></summary>

For each phase, `w` is the time from low side turn-on to the ADC hold:

```
reading = current * (1 - exp(-(w - 0.5 µs) / 2.5 µs)) + offset
```

The firmware knows `w` from the PWM timer, and the three phase currents add up to zero. That is enough to solve for the offset and the three real currents in every control cycle. If the window of a phase gets too short, its current follows smoothly from the other two phases.

The raw samples and the check for unbalanced currents are not changed.
</details>

## Tests and results

### Test setup

![Test bench with two motors, two controllers and two batteries](documentation/mks_75200_v2/test_bench.svg)

| Part | Details |
|---|---|
| Controller under test | Makerbase MKSESC 75200 V2 with this firmware, speed control |
| Brake | HGLTECH HI200 with VESC firmware 7.00, brake current control |
| Motors | 2 x Maytech 65161, 120 KV |
| Coupling | HTD 5M belt, 25 mm wide, two 3D printed 40 tooth pulleys (1:1) |
| Drive battery | 14S14P, about 50 V. Its Daly BMS is the reference for the battery current. |
| Brake battery | 16S16P, about 62 V. The brake charges it, so part of the energy is recovered. |
| Control | Python script over WiFi. It sets speed and load and logs both controllers. |

In each run the 75200 V2 holds a speed while the brake load goes up in a ramp. Each load is held for about 2 seconds, and I compare the last second with the BMS. The script stops the run on a fault code, a high temperature or a slipping belt.

### Results

**Battery current, display against BMS** (`foc_overmod_factor` 1.0)

| Operating point | Before: display / BMS | Error | After: display / BMS | Error |
|---|---|---|---|---|
| 12,000 ERPM, 70 A motor | 39.0 / 47.0 A | −17 % | 48.6 / 48.4 A | 0 % |
| Full throttle, 70 A motor | 42.8 / 55.5 A | −23 % | 55.6 / 56.0 A | −1 % |
| Full throttle, 80 A motor | 51.1 / 66.3 A | −23 % | 65.3 / 66.4 A | −2 % |
| Full throttle, 100 A motor | 67.5 / 82.7 A | −18 % | 80.9 / 82.3 A | −2 % |

"Before" already includes the corrected scale, so it shows only the effect of the settling time and the offset.

**Other tests**

| Test | Result |
|---|---|
| Full throttle with `foc_overmod_factor` 1.1, up to 100 A motor | 0 to −2.4 % error |
| 10,200 ERPM, 104 A motor | 66.3 A shown, 65.7 A real (+1 %) |
| 10,400 ERPM, 141 A motor | 96.9 A shown, 98.4 A real (−2 %) |
| 10,200 ERPM, 159 A motor | 110.1 A shown, 113.9 A real (−3 %) |
| 175 to 180 A motor | reached for less than a second without a fault code. The speed dropped at the 180 A limit, and in the next run the coupling of my test bench broke, so there is no valid comparison. |
| 9,000 ERPM, 40 and 70 A motor | 0 to +1 % error |
| 4,000 ERPM, 38 A motor | 9.2 A shown, 9.7 A real |
| Fault codes in all runs | none |
| Formula test on the PC | at most 0.3 A error at 80 A |

## Before you use it

- I tested this on **one** controller, at 30 kHz (`foc_f_zv`), with valid results up to 159 A motor current. Check the values on your own hardware first.
- The current limits now act on the real current. With the same settings, the controller can deliver less power at high speed than before.
- Flashing resets the motor configuration. Save your motor and app settings first and write them back afterwards. If they were made with the original scale, run the motor detection again and check your limits.
- The board still reports the name `FSESC_75_200_ALU`. A normal firmware update in VESC Tool therefore installs the original firmware again.

## Build

```bash
git clone https://github.com/L1rs/bldc.git
cd bldc
make arm_sdk_install
make fw_fsesc_75_200_alu_mks_v2
```

The image is then in `build/fsesc_75_200_alu_mks_v2/`. I built my tested version with GCC 14.2.1, not with the older compiler that `make arm_sdk_install` downloads. How to upload it is described in [README_VESC.md](README_VESC.md#upload-to-vesc).

To run the formula test:

```bash
make -C tests/low_side_comp run
```

## License

GNU General Public License version 3.0, like the original firmware.
