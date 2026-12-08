# Inputs

The application runs from inside this folder, on the Signaloid Cloud and with
`make local-run`. So it opens its stream by file name only.

## The motor stream, `motor-stream.csv`

One reading of three channels every 10 minutes for 28 days, 4032 rows.

| Column | Meaning |
|---|---|
| `timestamp` | ISO 8601, 10 minutes apart |
| `current_a` | Stator current in A, logged at 0.1 A |
| `winding_temperature_c` | Winding temperature in degrees C, logged at 0.1 degrees C |
| `vibration_mm_s` | Overall vibration velocity in mm/s, logged at 0.01 mm/s |

The data is synthetic. It is one 30 kW induction motor driving a pump. The motor
runs healthy for a week. Then the cooling fins foul and the winding runs hotter
for the same current. `tools/generate-motor-stream.py` writes it with a fixed
seed, and `make stream` regenerates it.

Any other file with the same header can be replayed with `-i`. The root
[README](../README.md) lists real data sets that could be converted to this
format.
