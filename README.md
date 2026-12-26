# LSM6DS0 driver for STM32F103 (Blue Pill)

A small C driver for the ST LSM6DS0 accelerometer and gyroscope, using STM32 HAL over I2C. The example in `main.c` prints acceleration and rotation rate over UART every 100 ms.

## Wiring

| LSM6DS0 module | Blue Pill |
|---|---|
| 3V3 | 3.3 V |
| GND | GND |
| SCL | PB6 (I2C1) |
| SDA | PB7 (I2C1) |
| CS | 3.3 V (selects I2C mode) |
| SDO | GND for address `0x6A`, 3.3 V for `0x6B` |

SCL and SDA need pull-up resistors to 3.3 V (4.7 kΩ is typical). Many modules already include them.

For serial output, connect **PA9** (USART1 TX) to RX on a 3.3 V USB-serial adapter, and connect the grounds.

## Build and flash

You need `arm-none-eabi-gcc` and `make`.

```sh
make
```

Flash with an ST-Link, using STM32CubeProgrammer or `st-flash`:

```sh
st-flash write build/LSM6DS0.bin 0x08000000
```

Then open a serial monitor at 115200 baud, 8N1.

## Example output

Board lying flat and still:

```
ACCEL (g)  X:    0.00  Y:    0.04  Z:    1.03  |  GYRO (deg/s)  X:    0.26  Y:   -0.52  Z:    0.36
```

- **ACCEL** includes gravity, so the axis pointing up reads about +1 g.
- **GYRO** is the rotation rate around each axis, and is close to 0 when still.

## Using the driver

Copy `Core/Inc/lsm6ds0.h` and `Core/Src/lsm6ds0.c` into your project and add `Core/Src/lsm6ds0.c` to `C_SOURCES` in the `Makefile`. The driver expects `hi2c1` to be declared in `i2c.h`, as CubeMX generates it.

```c
#include "lsm6ds0.h"

/* after MX_I2C1_Init() */
HAL_Delay(50);                    /* sensor boot time */
int ready = lsm6ds0_init();

/* in the main loop */
lsm6ds0_data_t d;
if (ready && lsm6ds0_read(&d)) {
    /* d.acc_mg[0..2]    = X, Y, Z in mg   (1000 = 1 g)     */
    /* d.gyro_mdps[0..2] = X, Y, Z in mdps (1000 = 1 deg/s) */
}
```

| Function | Description |
|---|---|
| `int lsm6ds0_init(void)` | Finds the sensor at `0x6A` or `0x6B` and configures it. Returns 1 on success, 0 on failure. |
| `int lsm6ds0_read(lsm6ds0_data_t *out)` | Reads all six axes. Returns 1 on success, 0 on failure. |
| `uint8_t lsm6ds0_id(void)` | Returns the last `WHO_AM_I` value read, or 0 if there was no answer. |

## Sensor settings

| | Range | Output rate | Sensitivity |
|---|---|---|---|
| Accelerometer | ±2 g | 119 Hz | 0.061 mg/LSB |
| Gyroscope | ±245 deg/s | 119 Hz | 8.75 mdps/LSB |

The driver also recognises the LSM6DSL and LSM6DSO, which use different registers, and runs them at 104 Hz. Support for those two is untested.

| Chip | `WHO_AM_I` |
|---|---|
| LSM6DS0 | `0x68` |
| LSM6DSL | `0x6A` |
| LSM6DSO | `0x6C` |

## Troubleshooting

| Problem | Check |
|---|---|
| `IMU not ready, last id=0x00` | CS is at 3.3 V, SDA and SCL aren't swapped, and the pull-ups are present |
| `IMU not ready` with another ID | If the ID is in the table above, look for a loose wire. If not, the chip isn't supported. |
| `undefined reference to lsm6ds0_init` | `Core/Src/lsm6ds0.c` is listed in `C_SOURCES`. Check again after regenerating code in CubeMX. |
| No serial output | PA9 goes to the adapter's RX, the grounds are connected, and the baud rate matches CubeMX |

## Known limitations

- There is no gyro calibration yet, so expect a small offset at rest (about 0.3 to 0.5 deg/s on the test board).
- Rotation faster than the gyro range saturates at about 287 deg/s.
- Ranges and output rates are fixed in `lsm6ds0_init()`.
- I2C reads are blocking. Interrupts and DMA are not used.
