# CAB202 Assessment 2 – Simon on QUTy

## Project Overview

This firmware implements the Simon game on the ATmega4809-based QUTy board using only on-chip peripherals (SPI, TCA0 PWM, TCB timers, ADC, UART). The implementation follows the 2025 Semester 2 specification, including UART gameplay commands, frequency/octave adjustment, pseudo-random sequence generation, adjustable playback delay, and SRAM-resident high-score tracking.

## Student Configuration

Update `include/config.h` before building:

- `STUDENT_ID_HEX` – the student number (n########) encoded as a 32-bit hexadecimal literal. Example: `n12345678` → `0x12345678`.
- `STUDENT_ID_XY` – the decimal value of the last two digits of the student number (00–99).

These values seed the LFSR and define the four base tone frequencies (400 + xy Hz anchor, octave offsets applied in `tones.c`).

## Build & Flash

1. Install PlatformIO (>= 6) or use the PlatformIO core bundled with the CAB202 toolchain.
2. From the project root run:

   ```sh
   ~/.platformio/penv/bin/platformio run
   ```

   *(On Apple Silicon/macOS the `quty` platform package may not be downloadable—see below.)*

3. Flash the generated firmware (e.g. onto `/dev/cu.usbmodemXXXX`) once a compatible CAB202 toolchain is available:

   ```sh
   ~/.platformio/penv/bin/platformio run --target upload --upload-port <PORT>
   ```

4. Monitor UART output at 9600-8-N-1 if required:

   ```sh
   ~/.platformio/penv/bin/platformio device monitor -b 9600
   ```

### PlatformIO Note (macOS Apple Silicon)

The public `quty` PlatformIO package is not currently published for `darwin_arm64`. If the build step fails with `UnknownPackageError`, use an x86_64 environment (Rosetta shell or CI) or obtain the official CAB202 toolchain bundle from QUT before rerunning the build.

## Hardware Mapping

- **Buttons (S1–S4)** – PORTB pins PB3..PB0 with internal pull-ups enabled.
- **7-Segment Display** – SPI0 (ALT1 routing) driving the 74HC595 latch on PA1, MOSI/SCK on PORTC, multiplexed via TCB1 at 2 kHz (each digit refreshed at 1 kHz).
- **Potentiometer** – ADC0 channel AIN2 (PA2) sampled before every tone to recompute the 0.25–2.0 s playback delay.
- **Buzzer** – TCA0 WO0 routed to PA5 generating 50 % duty-cycle PWM across the 20–20 kHz band.
- **UART** – USART0 on PA0 (RX) / PA1 (TX) configured for 9600-8-N-1 with RX interrupt-driven buffering.

## Gameplay Summary

- Simon sequences are generated on-the-fly with the specified 0xE2025CAB mask LFSR; the anchor state persists across games per Section B.
- Playback timing always enforces 50 % on/off windows and reflects the current potentiometer position (re-sampled before each tone).
- User inputs (buttons or UART keys) respect the “max(½ delay, key down)” rule; UART keystrokes are treated as instantaneous.
- UART commands (Table 3 plus `INC FREQ`/`DEC FREQ`) are accepted concurrently with tone playback; frequency shifts apply immediately.
- High-score entries are stored in SRAM (top five) and survive game resets until system reset. Name prompts enforce the 5 s inactivity timeouts.

## Gradescope / Autograder

- Ensure all debugging prints are disabled—the firmware only emits the specified strings (`SUCCESS`, `GAME OVER`, high-score entries, and prompts).
- Provide a screenshot or log of a successful `platformio run` from a supported environment if the local host cannot install the `quty` platform.

## File Structure Highlights

- `src/hal/` – peripheral abstractions (buttons, display, buzzer, ADC, clock, UART).
- `src/lfsr.c` – pseudo-random step generation adhering to the assignment mask/seed rules.
- `src/delay.c` – potentiometer to playback delay mapping (0.25–2.0 s, linear).
- `src/tones.c` – frequency synthesis and octave shifts with 50 % PWM duty.
- `src/ui.c` – segment patterns for gameplay, success/fail, and score display.
- `src/uart.c` – command parser, name prompt handling, seed capture, and event queue.
- `src/fsm.c` – main game state machine (RESET, SIMON_TURN, USER_TURN, SUCCESS, FAIL, NAME_ENTRY).
- `src/highscore.c` – SRAM high-score table utilities.

Keep this README up-to-date with any environment-specific steps (e.g. if using a custom upload script or alternative toolchain).
