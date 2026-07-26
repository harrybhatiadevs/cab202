# Simon on QUTy

An event-driven Simon memory game implemented in embedded C for the ATmega4809-based QUTy development board.

The firmware coordinates button input, UART commands, a multiplexed seven-segment display, PWM audio, ADC-controlled timing, pseudo-random sequence generation, and an in-memory high-score table. It is structured as a hardware abstraction layer plus an explicit application state machine.

## Engineering highlights

- Non-blocking finite-state machine for the complete game lifecycle
- Interrupt-driven UART receive path and display multiplexing
- Debounced physical button input
- PWM tone generation with live frequency and octave adjustment
- ADC-controlled playback delay from 250 ms to 2 seconds
- LFSR-based deterministic sequence generation
- UART and hardware-button gameplay handled through a shared event model
- SRAM-resident top-five high-score table
- Modular hardware abstraction for display, buzzer, buttons, clock, ADC, and UART

## Hardware and tools

| Area | Technology |
| --- | --- |
| Microcontroller | AVR ATmega4809 |
| Language | C |
| Build system | PlatformIO |
| Inputs | Four buttons, potentiometer, UART |
| Outputs | Dual seven-segment display, buzzer, UART |
| Peripherals | GPIO, SPI, TCA0, TCB0/1, ADC0, USART0 |

## Software architecture

```mermaid
flowchart TD
    MAIN["main.c"] --> FSM["Game FSM"]
    BUTTONS["Button events"] --> FSM
    UART["UART event queue"] --> FSM
    ADC["ADC delay input"] --> FSM
    FSM --> UI["Display UI"]
    FSM --> TONES["Tone control"]
    FSM --> SCORES["High-score table"]
    UI --> HAL["Hardware abstraction layer"]
    TONES --> HAL
    BUTTONS --> HAL
    UART --> HAL
    ADC --> HAL
```

The main loop repeatedly advances the state machine. Interrupt service routines handle time-critical UART reception, system ticks, and display refresh; higher-level gameplay remains in normal application code.

## Game states

```text
RESET
  └──> SIMON_TURN
         └──> USER_TURN
                ├── correct sequence ──> SUCCESS ──> SIMON_TURN
                └── wrong input ──────> FAIL ─────> NAME_ENTRY / RESET
```

## Build and flash

### Prerequisites

- A QUTy board or compatible ATmega4809 setup
- PlatformIO 6 or newer
- The QUTy PlatformIO platform/toolchain supplied for CAB202

### Student configuration

Before building, update `include/config.h`:

- `STUDENT_ID_HEX` — student number encoded as a 32-bit hexadecimal literal
- `STUDENT_ID_XY` — final two student-number digits as a decimal value from 0 to 99

These values seed the LFSR and determine the base tone frequencies required by the board specification.

### Commands

```bash
pio run
pio run --target upload --upload-port /dev/cu.usbmodemXXXX
pio device monitor --baud 9600
```

If `pio` is not on your path, use the executable in your PlatformIO environment:

```bash
~/.platformio/penv/bin/platformio run
```

UART uses `9600-8-N-1`.

## Hardware mapping

| Component | Mapping |
| --- | --- |
| Buttons S1-S4 | `PORTB` pins `PB3..PB0`, internal pull-ups |
| Seven-segment display | SPI0 alternate route through 74HC595; latch on `PA1` |
| Display refresh | TCB1 at 2 kHz, giving 1 kHz per digit |
| Potentiometer | ADC0 `AIN2` on `PA2` |
| Buzzer | TCA0 `WO0` on `PA5`, 50% duty-cycle PWM |
| UART | USART0, 9600 baud, interrupt-driven receive |

## UART controls

| Input | Action |
| --- | --- |
| `1` / `q` | Step 1 |
| `2` / `w` | Step 2 |
| `3` / `e` | Step 3 |
| `4` / `r` | Step 4 |
| `,` / `k` | Decrease frequency |
| `.` / `l` | Increase frequency |
| `0` / `p` | Reset |
| `9` / `o` | Enter seed command |

## Project structure

```text
include/
├── fsm.h, lfsr.h, tones.h, highscore.h
└── hal/                # hardware-facing interfaces
src/
├── main.c
├── fsm.c              # game state machine
├── lfsr.c             # sequence generator
├── tones.c            # pitch and octave handling
├── uart.c             # command parser and event queue
├── highscore.c        # top-five score table
├── ui.c               # segment patterns and feedback
└── hal/               # AVR peripheral implementations
```

## Timing and state decisions

- Game sequences are generated on demand instead of stored as an expanding array.
- Playback uses separate tone-on and tone-off windows to avoid blocking the main loop.
- The potentiometer is sampled before tones so speed changes affect the current game.
- Physical buttons and UART commands converge into the same state-machine input path.
- Manual cancellation-style states are not inferred; game transitions occur only from explicit events and timers.

## Platform note

The public QUTy PlatformIO package may not be available for Apple Silicon (`darwin_arm64`). If installation reports `UnknownPackageError`, use the official CAB202 toolchain or an x86_64 environment.

## Project context

This firmware was developed against the CAB202 assessment specification and requires course-specific hardware to run. The repository demonstrates low-level peripheral control and event-driven embedded design; it is not intended as a portable desktop implementation of Simon.
