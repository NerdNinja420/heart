# heart

Spins a heart on an SSD1306 OLED and counts frames over UART, running bare-metal on the RISC-V cores of a
Raspberry Pi Pico 2 W. No SDK, just my own startup code and drivers.

![Spinning heart on the OLED](demo/heart.gif)

## Wiring

| Pin    |                 |
| ------ | --------------- |
| GPIO 0 | UART TX         |
| GPIO 1 | UART RX         |
| GPIO 4 | OLED SDA (0x3C) |
| GPIO 5 | OLED SCL        |

## Build and flash

You need `riscv64-elf-gcc`, `riscv64-elf-newlib`, Raspberry Pi's OpenOCD fork
(`openocd-raspberrypi-git`) and a Debug Probe.

```sh
make
make flash
make monitor
```

probe-rs can't flash the RISC-V cores yet, so flashing goes through OpenOCD, and `tools/dm-reset.tcl` handles
the reset afterwards. The Makefile explains the details.

## License

MIT
