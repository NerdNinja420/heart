#pragma once
#include <stdint.h>

/*
 * Runtime services provided by startup.o for RP2350 Hazard3 (RV32IMAC).
 *
 * startup.o is linked into every project ahead of its own objects, so anything
 * declared here is already in the image - there is no library to add to LDFLAGS,
 * only this header to include. --gc-sections drops whatever a project does not
 * call.
 */

/*
 * clk_sys frequency. startup.c parks clk_ref and clk_sys on the 12 MHz crystal
 * with no PLL in the path, so mcycle advances 12 000 000 times a second. Change
 * both together if a PLL is ever introduced.
 */
#define CLK_SYS_HZ 12000000u

/*
 * Hazard3 comes out of reset with the hardware performance counters switched
 * off - mcountinhibit.CY is set and mcycle reads a constant 0. _start_c() clears
 * it before calling main(), so cycles() and delay_ms() work with no setup.
 *
 * Exposed because the bit survives nothing: a debugger's `monitor reset halt`,
 * or any other path that resets the core without re-running _start_c, leaves the
 * counter inhibited again.
 */
void cycle_counter_enable(void);

/*
 * Low half of mcycle. The counter is 64-bit, split across mcycle/mcycleh on
 * RV32, but the low word alone is enough for interval timing: unsigned
 * subtraction stays correct across the wrap that happens every 2^32 / 12 MHz =
 * 358 s, as long as the interval measured is shorter than that.
 */
uint32_t cycles(void);

/*
 * Busy-wait. Spins on mcycle with the core awake; interrupts are not required
 * and are not enabled by startup.c. Accurate to a few cycles of loop overhead.
 * The argument is bounded by the same 358 s wrap - anything near that is a bug.
 */
void delay_ms(uint32_t ms);
