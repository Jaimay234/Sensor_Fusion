# Sensor Fusion

Estimating tilt angle by fusing accelerometer and gyroscope data with a complementary filter.

The filter is developed in two stages:

1. **Desktop (`Filter_Tests/`)**: Python and C++ versions that run on CSV recordings from a phone's IMU.
2. **Embedded (`Embedded/`)**: the same filter written for an ESP32 with an MPU6050. **Not yet tested on hardware.**

All results below come from the phone recordings.

## Why fuse the two sensors?

| Sensor | Good at | Bad at |
|---|---|---|
| Accelerometer | Absolute angle from gravity, no drift | Noisy, and wrong whenever the device is accelerating |
| Gyroscope | Smooth, fast response to rotation | Errors accumulate as it is integrated |

The complementary filter trusts the gyroscope over short time spans and uses the accelerometer to correct it over longer ones.

## How it works

Each sample goes through three steps:

```
predicted = angle + gyro_rate * dt                   # integrate the gyroscope
measured  = atan2(accel_y, accel_z)                  # angle from gravity
angle     = A * predicted + (1 - A) * measured       # blend the two
```

`A` is the filter weight, set to `0.9`. A larger `A` trusts the gyroscope more and gives a smoother output. A smaller `A` follows the accelerometer more closely.

At the recordings' sample period of about 10 ms, `A = 0.9` gives a time constant of `A * dt / (1 - A)`, or about 90 ms.

## Results

Each recording starts flat, rotates to one position, returns to flat, rotates to a second position, and returns to flat. The three plots in each row share the same y-axis range.

### 90° test

The phone is rotated from flat to vertical in each direction.

| Accelerometer only | Gyroscope only | Filtered |
|---|---|---|
| ![Accelerometer angle, 90 degree test](images/Acceleration_Angle.png) | ![Gyroscope angle, 90 degree test](images/Gyro_Angle.png) | ![Filtered angle, 90 degree test](images/Filtered_Angle.png) |

Average angle while the phone is held still:

| Position | Accelerometer | Gyroscope | Filtered |
|---|---|---|---|
| Flat (start) | 1.9° | 1.9° | 1.9° |
| First vertical | -89.9° | -83.0° | -89.9° |
| Flat | 1.7° | 8.4° | 1.7° |
| Second vertical | 89.9° | 93.7° | 89.9° |
| Flat (end) | 1.7° | 6.8° | 1.7° |

The gyroscope picks up about 7° of error during the first rotation and never recovers, because nothing corrects it. The accelerometer stays accurate at rest but spikes during each movement. The filtered angle avoids the gyroscope's offset and most of the spikes.

### 53° test

The phone is propped at about 53°. With no ruler available, the angle was set using the phone's length as the hypotenuse and a Pokémon card as the adjacent side.

| Accelerometer only | Gyroscope only | Filtered |
|---|---|---|
| ![Accelerometer angle, 53 degree test](images/Accel_angle_53.png) | ![Gyroscope angle, 53 degree test](images/Gyro_Angle_53.png) | ![Filtered angle, 53 degree test](images/Filtered_Angle_53.png) |

| Position | Accelerometer | Gyroscope | Filtered |
|---|---|---|---|
| Flat (start) | 1.9° | 1.9° | 1.9° |
| First tilt | 55.7° | 55.6° | 55.7° |
| Flat | 1.9° | 1.7° | 1.9° |
| Second tilt (past vertical) | -123.0° | -123.3° | -123.0° |
| Flat (end) | 1.9° | 1.9° | 1.9° |

The first tilt is 53.8° from the flat reading, close to the 53° target. The gyroscope drifts far less here than in the 90° test, so its error depends on the motion and can't be removed with one fixed offset.

### Python vs C++

Both versions were run on the 53° recording. They start about 0.03 rad apart because Python starts from the first accelerometer reading and C++ starts from 0. They agree to within 0.0001 rad after about 0.55 s, so the filter recovers quickly from a wrong starting angle.

## Repository structure

```
Sensor_Fusion/
├── images/                         # Plots used in this README
├── Filter_Tests/                   # Desktop versions
│   ├── main.py                     # Filter and plots
│   ├── main.cpp                    # C++ port
│   ├── Accel_*.csv, Gyro_*.csv     # Recordings: 53, orthog (90°) and flat
│   ├── accel_data.csv, gyro_data.csv   # First recording
│   └── output_py.txt, output_cpp.txt   # Filter output from each version
└── Embedded/
    └── Embedded_Sensor_fusion/     # PlatformIO project
        ├── platformio.ini
        └── src/main.cpp            # MPU6050 driver and filter
```

### Branches

| Branch | Contents |
|---|---|
| `main` | Current version of everything |
| `orthog_test` | Python filter set up for the 90° recording |
| `degree_test_53` | Python filter set up for the 53° recording |
| `C_filter` | C++ port and ESP32 version, merged into `main` |

## Running the desktop versions

Run these from `Filter_Tests/`, since the CSV paths are relative.

**Python**

```bash
pip install numpy matplotlib
cd Filter_Tests
python main.py
```

This opens the three plots and writes `output_py.txt`.

**C++**

```bash
cd Filter_Tests
g++ -O2 -o filter main.cpp
./filter
```

This writes `output_cpp.txt`.

Both use the 53° recording by default. To reproduce the 90° plots, switch to the `orthog_test` branch and run `python main.py` from the repository root.

## Running on the ESP32

> **Status:** this code has not been tested on hardware yet. The wiring and steps below are the intended setup.

**Hardware:** an ESP32 dev board and an MPU6050 breakout, connected over I2C.

| MPU6050 | ESP32 |
|---|---|
| VCC | 3V3 |
| GND | GND |
| SDA | GPIO 21 |
| SCL | GPIO 22 |
| AD0 | GND (address `0x68`) |

**Build and upload** with [PlatformIO](https://platformio.org/):

```bash
cd Embedded/Embedded_Sensor_fusion
pio run --target upload
pio device monitor
```

The firmware talks to the MPU6050 registers directly through `Wire`, without a sensor library. The gyroscope is set to ±500 °/s and the accelerometer to ±4 g.

It filters two axes and prints both every 0.5 s, in degrees, at 115200 baud:

| Name in code | Rotation about | Accelerometer angle |
|---|---|---|
| Pitch | X axis | `atan2(accel_Y, accel_Z)` |
| Roll | Y axis | `atan2(-accel_X, accel_Z)` |

## Known limitations

- **Loop rate affects the filter on the ESP32.** `A` is fixed but the loop is not timed, so the time constant will change with loop speed and may not match the desktop tests.
- **Angles near ±180° are not handled.** `atan2` wraps there, and blending across the jump gives a wrong angle.
- **The recording is hardcoded.** File names are set in both desktop versions, and `main.py` also hardcodes the sample count.
- **Samples are paired by row, not by timestamp.** The two sensors start up to 51 ms apart in the recordings.

## Next steps

- [ ] Test the ESP32 version with a soldered MPU6050
- [ ] Log sensor readings and filtered angles from the ESP32 to a file, so hardware runs can be plotted and compared with the desktop versions
- [ ] Try a more sophisticated filter, possibly a Kalman (or Mahony) filter, and compare it with the complementary filter on the same recordings
