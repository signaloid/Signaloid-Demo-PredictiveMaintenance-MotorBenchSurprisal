#   Copyright (c) 2026, Signaloid.
#
#   Permission is hereby granted, free of charge, to any person obtaining a copy
#   of this software and associated documentation files (the "Software"), to deal
#   in the Software without restriction, including without limitation the rights
#   to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
#   copies of the Software, and to permit persons to whom the Software is
#   furnished to do so, subject to the following conditions:
#
#   The above copyright notice and this permission notice shall be included in all
#   copies or substantial portions of the Software.
#
#   THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
#   IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
#   FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
#   AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
#   LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
#   OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
#   SOFTWARE.

"""
Generate the synthetic motor stream this demo replays.

One 30 kW induction motor driving a pump. A monitor logs three channels
every 10 minutes. The stator current, the winding temperature from a sensor
in the winding, and the overall vibration velocity. The load changes from
one reading to the next and drives all three channels.

The motor runs healthy for a week. Then dirt builds up on the cooling fins,
so the thermal resistance from the winding to the air grows. The winding
runs hotter for the same current. Each channel stays inside its healthy
range for a long time. Only the relation between current and temperature
changes.

Run as

    python3 tools/generate-motor-stream.py [output-csv]

The default output is inputs/motor-stream.csv. The seed is fixed, so the
file is reproducible.
"""

import csv
import math
import random
import sys
from datetime import datetime, timedelta

SEED = 60034
START = datetime(2026, 4, 6, 0, 0)
DAYS = 28
READINGS_PER_DAY = 144
READING_INTERVAL = timedelta(minutes=10)

LOAD_BETA_ALPHA = 5.0
LOAD_BETA_BETA = 2.0

RATED_CURRENT_A = 55.0
NO_LOAD_CURRENT_A = 19.0
CURRENT_NOISE_A = 0.4

AMBIENT_MEAN_C = 25.0
AMBIENT_SPREAD_C = 1.5
RATED_RISE_K = 70.0
FIXED_LOSS_SHARE = 0.3
TEMPERATURE_NOISE_C = 0.3

VIBRATION_BASE_MM_S = 1.1
VIBRATION_LOAD_GAIN = 0.4
VIBRATION_LOG_SPREAD = 0.10

FOULING_ONSET_DAY = 7.0
FINAL_THERMAL_RESISTANCE_GROWTH = 0.25

#
#   A common rule of thumb says that every 10 K of extra winding temperature
#   halves the life of the insulation.
#
FAULT_EXCESS_K = 10.0

#
#   The excess reaches FAULT_EXCESS_K exactly on a reading. Floating point
#   may land a hair below it, so the comparison allows this much.
#
EXCESS_TOLERANCE_K = 1e-9

DEFAULT_OUTPUT = "inputs/motor-stream.csv"
HEADER = (
    "timestamp",
    "current_a",
    "winding_temperature_c",
    "vibration_mm_s",
)


def thermal_resistance_growth(day: float) -> float:
    """
    How much the thermal resistance has grown on a given day.

    Args:
        day: Days since commissioning.

    Returns:
        The relative growth. Zero while the fins are clean, then linear
        up to FINAL_THERMAL_RESISTANCE_GROWTH on the last day.
    """
    if day < FOULING_ONSET_DAY:
        return 0.0

    return FINAL_THERMAL_RESISTANCE_GROWTH * (day - FOULING_ONSET_DAY) / (
        DAYS - FOULING_ONSET_DAY
    )


def rated_load_excess(day: float) -> float:
    """
    How much hotter the winding runs at rated current than when healthy.

    Args:
        day: Days since commissioning.

    Returns:
        The excess in K.
    """
    return RATED_RISE_K * thermal_resistance_growth(day)


def stator_current(load: float) -> float:
    """
    The noise-free stator current at a load.

    Args:
        load: Mechanical load as a fraction of rated load.

    Returns:
        The current in A. The magnetizing current adds in quadrature to
        the part that grows with the load.
    """
    active_rated_a = math.sqrt(RATED_CURRENT_A**2 - NO_LOAD_CURRENT_A**2)

    return math.sqrt(NO_LOAD_CURRENT_A**2 + (load * active_rated_a) ** 2)


def reading(
    generator: random.Random, day: float
) -> tuple[float, float, float]:
    """
    One logged reading.

    Args:
        generator: The seeded random source.
        day: Days since commissioning.

    Returns:
        The current in A, the winding temperature in degrees C and the
        vibration velocity in mm/s, rounded to the monitor's resolution.
    """
    load = generator.betavariate(LOAD_BETA_ALPHA, LOAD_BETA_BETA)
    current = stator_current(load) + generator.gauss(0.0, CURRENT_NOISE_A)

    #
    #   Part of the losses does not depend on the load. The rest grows with
    #   the square of the current. The rise is the losses times the thermal
    #   resistance, which grows as the fins foul.
    #
    losses = FIXED_LOSS_SHARE + (1.0 - FIXED_LOSS_SHARE) * (
        current / RATED_CURRENT_A
    ) ** 2
    rise = (
        RATED_RISE_K * losses * (1.0 + thermal_resistance_growth(day))
    )
    ambient = generator.gauss(AMBIENT_MEAN_C, AMBIENT_SPREAD_C)
    temperature = (
        ambient + rise + generator.gauss(0.0, TEMPERATURE_NOISE_C)
    )

    vibration = (
        VIBRATION_BASE_MM_S
        * (1.0 + VIBRATION_LOAD_GAIN * load)
        * math.exp(generator.gauss(0.0, VIBRATION_LOG_SPREAD))
    )

    return (round(current, 1), round(temperature, 1), round(vibration, 2))


def main() -> int:
    """
    Write the stream and report the reading where the fault reaches FAULT_EXCESS_K.

    Returns:
        Zero on success.
    """
    output_path = sys.argv[1] if len(sys.argv) > 1 else DEFAULT_OUTPUT
    generator = random.Random(SEED)
    reading_count = DAYS * READINGS_PER_DAY
    fault_reading = 0

    with open(output_path, "w", newline="") as handle:
        writer = csv.writer(handle, lineterminator="\n")
        writer.writerow(HEADER)

        for index in range(reading_count):
            day = index / READINGS_PER_DAY
            current, temperature, vibration = reading(generator, day)
            timestamp = START + index * READING_INTERVAL

            writer.writerow(
                [
                    timestamp.strftime("%Y-%m-%dT%H:%M"),
                    f"{current:.1f}",
                    f"{temperature:.1f}",
                    f"{vibration:.2f}",
                ]
            )

            if (fault_reading == 0) and (
                rated_load_excess(day)
                >= FAULT_EXCESS_K - EXCESS_TOLERANCE_K
            ):
                fault_reading = index + 1

    #
    #   signaloid.yaml evaluates at this reading.
    #
    print(f"wrote {reading_count} readings to {output_path}")
    print(
        f"winding at rated current first {FAULT_EXCESS_K:.0f} K above "
        f"healthy at reading {fault_reading}"
    )

    return 0


if __name__ == "__main__":
    sys.exit(main())
