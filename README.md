# Pico Button Semaphore

A button interrupt wakes a Zephyr RTOS thread through a semaphore on a
Raspberry Pi Pico. Each press toggles the on-board LED and prints a line over
USB.

- `button_isr` runs on every falling edge and only gives the semaphore.
- `button_thread` sleeps until the semaphore is given, waits 30 ms for the
  contacts to settle, then checks that the button is still held down.

Built with Zephyr 3.7.2 and Zephyr SDK 0.16.9.

## Wiring

| Button | Pico |
|---|---|
| One side | GP15 (pin 20) |
| Other side | GND (pin 18) |

No resistor is needed, since the internal pull-up is enabled. A jumper wire
touched between the two pins works too. To use another pin, change it in
`app.overlay`.

## Build

From a Zephyr workspace with the Python virtual environment active:

```bash
west build -p always -b rpi_pico -d build .
```

If this folder is outside the workspace, set `ZEPHYR_BASE` to your Zephyr
source directory first.

## Flash

1. Hold BOOTSEL while plugging in the USB cable.
2. Release the button once the `RPI-RP2` drive shows up.
3. Copy the firmware:

```bash
cp build/zephyr/zephyr.uf2 /media/$USER/RPI-RP2/
```

## Output

Open the USB serial port:

```bash
picocom /dev/ttyACM0
```

One line is printed per press, in this format:

```
[button] press #<presses>, interrupts: <total>
```

The interrupt total can be higher than the number of presses, because contact
bounce triggers extra interrupts that the thread filters out.

## License

Apache-2.0
