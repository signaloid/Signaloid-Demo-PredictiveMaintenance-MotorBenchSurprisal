# Tools

## `generate-motor-stream.py`

Writes the synthetic motor stream that the demo replays,
[`inputs/motor-stream.csv`](../inputs/README.md). It needs Python 3.9 or later
and only the standard library.

Run it from the repository root:

```sh
make stream
```

or, to write the stream somewhere else:

```sh
python3 tools/generate-motor-stream.py [output-csv]
```

The seed is fixed, so the output is the same on every run and matches the
committed file. The script also prints the reading where the winding at rated
current first runs 10 K hotter than when healthy. With the committed seed that
is reading 2737, which the benchmarking runs in `signaloid.yaml` evaluate
with `-n 2737`.

### The model

One 30 kW induction motor drives a pump. A monitor logs the stator current, the
winding temperature, and the overall vibration velocity every 10 minutes, for 28
days. The load changes from one reading to the next and drives all three
channels.

The motor runs healthy for 7 days. Then dirt builds up on the cooling fins, and
the thermal resistance from the winding to the air grows linearly, by 25% at
the last reading. The winding runs hotter for the same current. Each channel
stays inside its healthy range for a long time. Only the relation between
current and temperature changes, which is what the demo detects.

The constants at the top of the script set the motor ratings, the noise on
each channel, the start of the fouling, and how far it grows. Change them and
run `make stream` to make a different stream.
