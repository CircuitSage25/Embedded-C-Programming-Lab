# ATmega328P interrupt and GPIO laboratory

An AVR program filters noisy button input without busy-waiting. A simavr harness runs the compiled firmware and checks transitions on the microcontroller pins.

[Firmware](src/main.c) · [Virtual board](tests/board.c) · [Test log](results/summary.txt) · [CI](https://github.com/CircuitSage25/Embedded-C-Programming-Lab/actions/workflows/verify.yml)

## Architecture

```mermaid
flowchart LR
A[PD2 button] --> B[INT0 change interrupt]
B --> C[Restart qualification]
D[Timer1 compare every millisecond] --> C
C --> E[PB5 toggles on qualified press]
D --> F[PB1 tick and PB2 heartbeat]
B --> G[PB0 interrupt marker]
```

Timer1 runs in CTC mode. A 16 MHz clock divided by 64 gives 250 counts per millisecond, so OCR1A is 249. INT0 responds to both edges of the active-low PD2 input. Each change restarts qualification. Five matching timer samples accept a new level. The main loop sleeps in idle mode between interrupts.

| Pin | Role |
|---|---|
| PD2 | Input with pull-up. Drive low to press. |
| PB0 | Toggles on each external interrupt |
| PB1 | Toggles at every Timer1 compare |
| PB2 | Toggles every ten ticks |
| PB5 | Toggles once per accepted press |

Writing a one to a PINB bit toggles only the selected output. This avoids a read-modify-write on the other three output bits.

## Reproduce the experiment

On Ubuntu 24.04 with Python 3.12, run these commands from the repository root.

```sh
sudo apt-get update
sudo apt-get install -y python3 gcc make gcc-avr avr-libc libsimavr-dev libelf-dev
make check
```

The build cross-compiles an ELF and Intel HEX file for the ATmega328P, runs the ELF under simavr and checks the observed pins. The host executable links against libsimavr.

## Verification results

The harness checks direction registers, the pull-up, 10 input interrupt edges, 44 timer ticks and 4 heartbeat transitions. It verifies each interval within 32 CPU cycles of 16,000 and checks the LED against the timer edge timestamps. Compiling a temporary one-sample variant demonstrates that the harness catches a false press.

A local avr-gcc 14.2 build used 402 bytes of text, 2 bytes of initialized data and 3 bytes of BSS. `avr-size` reports the sizes for your build. [The test harness](tests/board.c) drives actual simulated pins rather than calling interrupt handlers directly.

The second simavr run tests the exact debounce threshold. Four low samples are rejected, five are accepted and four high samples cannot rearm a held press. A 200 µs release between ticks resets qualification through INT0. Inspect this run in `build/boundary.vcd`.

<details>
<summary>Measured regression output</summary>

```text
IRQ edges 10, timer ticks 44, heartbeat edges 4, LED transitions 2
PASS 16 MHz ATmega328P, GPIO, 1 ms timer and external interrupt
PASS short tap rejected, LED toggled at ticks 12 and 33, final LED low
PASS four vs five samples, release rearming and 200 us bounce
PASS LED transitions at ticks 12, 32 and 45 over 48 timer ticks
```

</details>

## Simulation Results (Required)

Reject the 2.2–3.7 ms tap. After bouncing stops at 7.2 ms, toggle the LED at tick 12. Ignore a brief release, accept a stable release and toggle again at tick 33.

![Expected behavior from the reference model](results/simulation.png)

## Simulation Results (Observed)

The simavr trace shows two LED transitions. At 12.3 ms PB5 is high. It returns low following tick 33. The native capture includes the small instruction and interrupt delays omitted from the ideal plot.

![Native GTKWave capture of simavr pin changes](results/gtkwave.png)

### Inspect the traces

Install `gtkwave` and `python3-matplotlib` for the optional visual tools. `make wave` regenerates `build/trace.vcd` and opens the [saved signal layout](results/view.gtkw). `make required` redraws `build/required.png` from the independent expectation. Scripts live in [scripts](scripts/check.py), saved evidence in [results](results/summary.txt) and disposable outputs in `build/`. Use `make clean` to remove only the disposable outputs.

## Limits and next experiment

The target is modeled at 16 MHz in simavr 1.6. No physical MCU, switch or oscilloscope was used. The test excludes power consumption and analog input noise. Next, compare captured pin timing with a real board.

## Interview questions

Why is the compare register one less than the count? What makes a release valid? Why are the shared ISR variables volatile?

## References

[ATmega328P documentation](https://www.microchip.com/en-us/product/ATmega328P) · [simavr](https://github.com/buserror/simavr)

[Related design](https://github.com/CircuitSage25/FPGA-Digital-System-Design) · [Engineering portfolio](https://github.com/CircuitSage25/ECE-Engineering-Portfolio) · [MIT license](LICENSE)
