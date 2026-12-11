# XY Plotter Bin Sorter

Firmware for an automated six-bin storage and retrieval plotter, built for the **Infineon XMC4700 Relax Kit** with ModusToolbox. Two stepper-driven axes position a hook; a linear actuator raises and lowers it. A second microcontroller requests bins over UART, and an RC522 reader identifies a returned bin by its NFC tag.

## At a glance

- **Six indexed bins** in two rows of three. IDs `1`–`3` are the rear row; IDs `4`–`6` are the front row.
- **Automatic fetch and return.** The plotter temporarily moves a front bin when it blocks access to a rear bin, then restores it.
- **Timer-driven XY motion** with acceleration and deceleration, plus limit-switch homing.
- **Hook control** through a three-pin motor driver interface.
- **Single-byte UART protocol** for coordination with another controller.
- **RC522 / NTAG21x support** for reading and writing tag data. The active application reads the bin ID from the first byte of page 4.

> [!IMPORTANT]
> This is hardware-specific firmware. Check the pin map, motor direction, switch polarity, travel limits, and coordinates against your build before allowing the machine to move. The current homing input test conflicts with its active-low wiring comment; see [Current status and limitations](#current-status-and-limitations).

## How it works

```text
Second controller ── 115200 baud UART ──> XMC4700
                                         ├── CCU4 timer ──> X/Y stepper drivers
                                         ├── GPIO ────────> hook actuator driver
                                         ├── SPI ─────────> RC522 / NFC tag
                                         └── GPIO <──────── limit switches
```

At startup, `main.c` initializes the board, RC522, and UART, then calls `home()`. In the main loop:

1. A received ASCII digit `1`–`6` requests a bin. If `bin_present[]` says it is available, the controller sends `F`, calls `pick_part()`, then sends `D`. Otherwise, it sends `N`.
2. When an NTAG is presented, the controller reads page 4, sends its first byte as an ASCII bin ID, and waits for `A` from the other controller. For a valid ID, it sends `S`, calls `sort_part()`, and sends `R`.
3. The two on-board buttons also provide manual actions: P15.13 calls `reset_plotter()`; P15.12 directly calls `sort_part(3)` (bin ID 4).

Motion and sorting run synchronously. The CCU4 interrupt continues to generate axis steps while the main loop waits for both motors to finish. The hook routines use timed 2-second actuator movements.

## Hardware and wiring

The port notation below is **XMC GPIO port.pin**, not a physical header position. Confirm the corresponding header pins on your board. All connected controllers and drivers need a common signal ground; power the motors and actuator according to their drivers' ratings.

| Function | XMC pin | Connection / behavior |
| --- | --- | --- |
| X (lower) driver enable | P3.4 | EN+ |
| X (lower) driver direction | P0.11 | CW+ |
| X (lower) driver step | P0.5 | CLK+ |
| Y (upper) driver enable | P5.10 | EN+ |
| Y (upper) driver direction | P5.11 | CW+ |
| Y (upper) driver step | P2.13 | CLK+ |
| X limit input | P0.2 | Intended switch to GND with internal pull-up; verify polarity in code |
| Y limit input | P0.1 | Intended switch to GND with internal pull-up; verify polarity in code |
| Hook driver enable | P0.3 | EN1 |
| Hook driver input 1 | P0.4 | IN1 |
| Hook driver input 2 | P0.6 | IN2 |
| Controller UART TX | P2.14 | Connect to peer RX |
| Controller UART RX | P2.15 | Connect to peer TX |
| RC522 SPI MOSI / MISO / SCLK | P5.0 / P5.1 / P5.2 | SPI2 channel 0 |
| RC522 select / reset | P5.3 / P6.3 | Active-low select; reset controlled by firmware |
| HX711 data / clock | P6.1 / P6.2 | Load-cell module; not used in the active loop |
| Debug UART TX / RX | P1.5 / P1.4 | `printf` diagnostics via the board's debug UART |
| User button 1 / 2 | P15.13 / P15.12 | Active-low; reset / direct bin-4 sort |

The stepper-driver `CLK-`, `CW-`, and `EN-` terminals are connected to ground in the original wiring notes. The recorded motor-lead mapping is:

| Driver / axis | A+ | A− | B+ | B− |
| --- | --- | --- | --- | --- |
| Lower / X, marked blue | Blue | Red | Green | Black |
| Upper / Y | Red | Blue | Black | Green |

**Recorded driver settings:** 1.5 A running current, 20% stop current, 1/16-step excitation, and 50% decay. The original switch note says *all switches high except SW2 and S5*. Verify the physical driver's switch labeling and current rating before using those settings. At 1/16 microstepping, a 200-step motor uses 3,200 step pulses per revolution. The original travel notes list 9.75 revolutions for the upper axis and 10.75 for the lower axis per full length; the length itself is unspecified.

The hook H-bridge uses the following logic. Both hook functions hold the selected direction for 2 seconds, then electrically brake.

| Action | EN1 | IN1 | IN2 |
| --- | --- | --- | --- |
| Lower / extend | High | High | Low |
| Raise / retract | High | Low | High |
| Brake | High | Low | Low |
| Coast | Low | Low | Low |

## Coordinates and motion

Coordinates are in **centimeters from the homed origin**. Bin IDs in the protocol are one-based; the arrays in `xy_plotter.c` use zero-based indexes.

| Bin ID | Index | Row | X (cm) | Y (cm) |
| --- | ---: | --- | ---: | ---: |
| 1 | 0 | Rear | 5.0 | 25.6 |
| 2 | 1 | Rear | 12.625 | 25.6 |
| 3 | 2 | Rear | 20.25 | 25.6 |
| 4 | 3 | Front | 5.0 | 18.0 |
| 5 | 4 | Front | 12.625 | 18.0 |
| 6 | 5 | Front | 20.25 | 18.0 |

The delivery point is **(28.0, 2.0)** and the return/sort pickup point is **(12.625, 2.0)**. Temporary storage points for front-row bins are defined in `store_x_locations[]` and `store_y_locations[]`; the movement paths include approach and retreat offsets to clear adjacent bins.

The timer is configured for a 50 µs tick (20 kHz). `cartesian_move()` converts travel to steps at **1,040 steps/cm** on each axis and starts both motors together. The motion profile starts/stops at 200 steps/s, targets up to 9,000 steps/s, and uses 8,000 steps/s² acceleration. Homing drives each axis toward its switch at 1,000 steps/s, gives up after the equivalent of 70 cm, and backs off 0.5 cm before setting `(0, 0)`. These are firmware constants, not automatic measurements of the actual machine.

To adapt the mechanism, update the coordinate arrays and motion constants near the top of `xy_plotter.c`, then verify direction and switch behavior at low speed before using the full pick/sort sequence.

## UART protocol

The controller link is **115200 baud, 8 data bits, no parity, 1 stop bit** on P2.14/P2.15. Messages are individual bytes with no newline or framing. `printf` diagnostics use the separate debug UART.

| Direction | Byte | Meaning |
| --- | --- | --- |
| Peer → plotter | `'1'`–`'6'` | Request that bin |
| Plotter → peer | `'F'` | Fetch accepted; movement starting |
| Plotter → peer | `'D'` | Requested bin delivered |
| Plotter → peer | `'N'` | Request denied (invalid ID or bin marked absent) |
| Plotter → peer | `'1'`–`'6'` | Tag ID detected at return station |
| Peer → plotter | `'A'` | Acknowledge detected return ID |
| Plotter → peer | `'S'` | Sorting started |
| Plotter → peer | `'R'` | Bin returned to its slot |

Typical exchanges:

```text
Fetch:   peer '2'  →  plotter 'F'  →  movement  →  plotter 'D'
Return:  plotter '2'  →  peer 'A'  →  plotter 'S'  →  movement  →  plotter 'R'
Denied:  peer '2'  →  plotter 'N'
```

`bin_present[]` starts with all six entries set to `true`; it is held only in RAM. A successful fetch marks the requested bin absent, and a successful sort marks it present. The controller uses a one-byte receive slot, so the peer should wait for each response rather than sending a burst of commands.

## Build and program

1. Install [Infineon ModusToolbox](https://www.infineon.com/modustoolbox) and the GNU Arm toolchain it uses. The project is configured for `TARGET=APP_KIT_XMC47_RELAX_V1`, `TOOLCHAIN=GCC_ARM`, and a Debug build in the [Makefile](Makefile). Programming the Relax Kit also requires [SEGGER J-Link software](https://www.segger.com/downloads/jlink/#J-LinkSoftwareAndDocumentationPack).
2. From the repository root, enter the application directory:

   ```sh
   cd XY-Plotter-Dev
   make getlibs
   make build
   ```

   `make getlibs` populates the shared ModusToolbox libraries in the sibling `mtb_shared/` directory. If they are already present, proceed to `make build`.

3. Connect the board's debug/programming USB port and program it:

   ```sh
   make program
   ```

4. Wire and test the peripherals, then open the board's virtual COM port at **115200 baud** for `printf` diagnostics. The controller UART on P2.14/P2.15 is a separate connection.

The included [VS Code workspace](mtb-example-xmc-empty-app.code-workspace) contains paths from the original developer's machine. Update those paths for your ModusToolbox, compiler, and debugger installations if you use that workspace. The application output name still comes from the original template: `mtb-example-xmc-empty-app`.

## Code map

| File | Responsibility |
| --- | --- |
| [`main.c`](main.c) | Initialization, main loop, UART handshakes, tag-triggered returns, button actions |
| [`xy_plotter.c`](xy_plotter.c) / [`xy_plotter.h`](xy_plotter.h) | Coordinates, timer ISR, dual-axis motion, homing, bin pick/sort paths |
| [`linear_actuator.c`](linear_actuator.c) | Timed hook up/down control |
| [`uart_com.c`](uart_com.c) | Peer UART setup, interrupt receive slot, transmit helpers |
| [`rfid.c`](rfid.c) / [`nfc.c`](nfc.c) | RC522 SPI register access and NTAG21x selection/read/write |
| [`loadcell.c`](loadcell.c) | HX711 sampling, tare, and calibration helpers |
| [`scripts.c`](scripts.c) | Incomplete experimental fetch/return helpers; not used by the active loop |
| [`pinHeaders.h`](pinHeaders.h) | RC522 and HX711 pin aliases |
| [`bsps/TARGET_APP_KIT_XMC47_RELAX_V1/`](bsps/TARGET_APP_KIT_XMC47_RELAX_V1/) | XMC4700 board support and generated peripheral configuration |
| [`deps/assetlocks.json`](deps/assetlocks.json) | Pinned ModusToolbox dependency versions |

## Current status and limitations

- **Limit-switch polarity needs verification.** `home()` configures P0.2/P0.1 as pull-up inputs and the comment describes a switch to ground (pressed = low), but `limit_pressed()` currently treats a **high** reading as pressed. Confirm the wiring and fix the condition before relying on homing. The initial `home()` result and later homing results in pick/sort paths are not checked by `main.c`.
- **No motion envelope is enforced.** `cartesian_move()` trusts its requested coordinates, and the position values are estimates based on commanded steps. Calibrate the mechanics and verify clearance around every bin.
- **The return handshake has no timeout.** After reading a tag, the main loop waits indefinitely for one UART byte. The receive driver retains only one unread byte.
- **Inventory is assumed at startup.** All bins begin marked present; there is no persistent state or sensor confirmation of occupancy.
- **Load-cell support is preparatory.** HX711 functions exist, but the active loop leaves tare, calibration, and weight reads commented out. `scripts.c` contains unfinished helpers and is not called from `main.c`.
- **Buttons are polled by level.** Holding a button can retrigger its action after the previous motion finishes. P15.12 invokes the fixed `sort_part(3)` test path.

The repository grew from Infineon's XMC empty-application template. The project-specific behavior is in the source files above; the board support files retain their own upstream license notices.
