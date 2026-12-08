[<img src="https://assets.signaloid.io/add-to-signaloid-cloud-logo-dark-latest.png#gh-dark-mode-only" alt="[Add to signaloid.io]" height="30">](https://signaloid.io/repositories?connect=https://github.com/signaloid/Signaloid-Demo-PredictiveMaintenance-MotorBenchSurprisal#gh-dark-mode-only)
[<img src="https://assets.signaloid.io/add-to-signaloid-cloud-logo-light-latest.png#gh-light-mode-only" alt="[Add to signaloid.io]" height="30">](https://signaloid.io/repositories?connect=https://github.com/signaloid/Signaloid-Demo-PredictiveMaintenance-MotorBenchSurprisal#gh-light-mode-only)

# Motor Bench Surprisal

How unusual a motor's latest reading is compared with its healthy first day, and
how sure we can be of that, without assuming a distribution for the readings.

## Overview

A motor gives plenty of healthy readings and hardly ever any of it failing. A
model of failure cannot be learned from data that contains none. A model of
normal can. This application learns what normal looks like from the first day
of readings. It then scores every later reading by its surprisal, the number of
bits it takes to say how unlikely the reading is under the healthy day. A high
surprisal says the reading is unusual. It does not say that a fault is coming, or
which one.

The healthy day is only 144 readings, so the score is uncertain. Another healthy
day would give another score. The application gives the distribution of the
score from a non-parametric bootstrap of the healthy day. The status quo gets it
by resampling the healthy day thousands of times. On the Signaloid Cloud Compute
Engine the same code runs once and returns the whole distribution.

## The model

### The motor

The stream in `inputs/motor-stream.csv` is synthetic. It is written by
[`tools/generate-motor-stream.py`](tools/generate-motor-stream.py) with a fixed
seed. It describes one 30 kW induction motor driving a pump. A monitor logs three
channels every 10 minutes for 28 days, 4032 readings. Reading
$`t = 1, 2, \ldots, 4032`$ is taken on day $`d_t = (t - 1) / 144`$, counted from
commissioning. The program prints the same reading numbers.

The load $`\lambda_t \sim \mathrm{Beta}(5, 2)`$ changes from one reading to the
next and drives all three channels.

```math
I_t = \sqrt{I_0^2 + \lambda_t^2 \left(I_N^2 - I_0^2\right)} + \varepsilon_t
```

```math
T_t = A_t + \Delta T_N \left( a + (1 - a) \frac{I_t^2}{I_N^2} \right) \left(1 + g(t)\right) + \eta_t
```

```math
v_t = v_0 \left(1 + b \lambda_t\right) e^{\sigma Z_t}
```

Here $`I_t`$ is the stator current, $`T_t`$ the winding temperature from a sensor
in the winding, and $`v_t`$ the overall vibration velocity. The magnetizing current
$`I_0`$ adds in quadrature to the part that grows with the load. Part $`a`$ of the
losses does not depend on the load, and the rest grows with the square of the
current. The rise above the ambient air $`A_t`$ is the losses times the thermal
resistance. $`\varepsilon_t`$, $`\eta_t`$ and $`Z_t`$ are independent normal noise.
The readings are rounded to 0.1 A, 0.1 °C and 0.01 mm/s.

After a week, dirt builds up on the cooling fins and the thermal resistance grows.

```math
g(t) = \begin{cases} 0 & d_t < d_0 \\ g_E \dfrac{d_t - d_0}{28 - d_0} & \text{otherwise} \end{cases}
```

| Symbol | Value | Meaning |
|---|---|---|
| $`I_N`$ | 55 A | Rated current |
| $`I_0`$ | 19 A | Magnetizing current |
| $`\varepsilon_t`$ | sd 0.4 A | Current noise |
| $`\Delta T_N`$ | 70 K | Winding rise at rated current, with clean fins |
| $`a`$ | 0.3 | Share of the losses that does not depend on the load |
| $`A_t`$ | mean 25 °C, sd 1.5 °C | Ambient air |
| $`\eta_t`$ | sd 0.3 °C | Temperature noise |
| $`v_0`$ | 1.1 mm/s | Vibration at no load |
| $`b`$ | 0.4 | Growth of the vibration with the load |
| $`\sigma`$ | 0.10 | Vibration variation, on a log scale |
| $`d_0`$ | 7 days | Fouling starts |
| $`g_E`$ | 0.25 | Growth of the thermal resistance by day 28 |

At rated current the winding runs $`\Delta T_N\, g(t)`$ hotter than when healthy.
That is 10 K at reading 2737, on day 19. By a common rule of thumb, 10 K more
halves the life of the insulation[^montsinger].

The fault hides from any one channel. Even in the last week, 70% of the readings
have all three channels inside the range of the healthy day. Only the relation
between current and temperature changes.

### What we measure, and why

The surprisal of a reading $`x`$ is $`S(x) = -\log_2 f(x)`$, where $`f`$ is the
density of healthy readings. Here $`f`$ is estimated from the healthy day,
readings $`x_1, \ldots, x_n`$ with $`n = 144`$, by a kernel density estimate over
the three channels jointly.

```math
\hat f(x) = \frac{1}{n} \sum_{i=1}^{n} K_H(x - x_i) \qquad K_H(u) = \frac{\exp\left(-\tfrac{1}{2} u^\top H^{-1} u\right)}{(2\pi)^{3/2} \sqrt{\det H}} \qquad H = h^2 \hat\Sigma
```

$`\hat\Sigma`$ is the covariance of the healthy day and $`h = n^{-1/7}`$ is Scott's
rule for three channels[^scott]. Shaping the kernel by $`\hat\Sigma`$ is the same as
whitening the readings first. It lets the kernel follow the direction in which
temperature rises with current, which is the direction the fault leaves. Without
it, a kernel per channel sees almost nothing. The table gives the median surprisal
of the readings in each week.

| Days since commissioning | Median surprisal, whitened | Median surprisal, kernel per channel |
|---|---|---|
| 1 to 7, healthy | 6.5 bits | 7.9 bits |
| 7 to 14 | 7.3 bits | 8.1 bits |
| 14 to 21 | 17.3 bits | 8.6 bits |
| 21 to 28 | 45.1 bits | 9.6 bits |

$`H`$ is fixed at the end of the first day. The application gives the surprisal and
its uncertainty. It does not decide when to raise an alarm.

### The uncertainty

The healthy day is one sample of healthy operation. The surprisal is usually
reported as a single number. When an uncertainty is wanted without assuming a
distribution, the standard tool is the bootstrap[^bootstrap].

For a reading $`x`$, each healthy reading gives one kernel weight
$`w_i = K_H(x - x_i)`$, and $`\hat f(x)`$ is their mean. Resampling the healthy day
with replacement resamples the weights. So the bootstrap surprisal is

```math
S^*(x) = -\log_2 \left( \frac{1}{n} \sum_{j=1}^{n} W_j \right), \qquad W_1, \ldots, W_n \overset{\text{iid}}{\sim} \text{uniform on } \{w_1, \ldots, w_n\}
```

with $`H`$ kept as fitted. The output is the distribution of $`S^*(x)`$. The table
shows three readings from reading 2737 on, where the winding at rated current
first runs 10 K hotter than when healthy. The last column counts how many
healthy readings carry the density, as $`(\sum w_i)^2 / \sum w_i^2`$.

| Reading | Surprisal | Bootstrap mean | Bootstrap sd | Skewness | Readings carrying the density |
|---|---|---|---|---|---|
| 2737 | 14.16 | 14.45 | 1.03 | +1.16 | 3.1 |
| 2738 | 19.38 | 20.60 | 3.39 | +2.60 | 1.9 |
| 2740 | 21.45 | 24.24 | 4.38 | +0.55 | 1.0 |

Far from the healthy day the shape of the distribution has a plain cause, and it
matters for reading the output. There the density rests on the one or two healthy
readings nearest to it. At reading 2740 that is one reading, number 100. The number
of times a resample draws it is close to Poisson with mean 1.

| Times reading 100 is drawn | Share of resamples | Mean of $`S^*`$ |
|---|---|---|
| 0 | 36% | 29.9 bits |
| 1 | 37% | 21.5 bits |
| 2 | 18% | 20.5 bits |
| 3 | 6% | 19.9 bits |

Drawn once, a resample gives the single-number surprisal. Drawn twice, the density
doubles and the surprisal drops by 1 bit. Left out, the surprisal jumps by about 8.5
bits. In the last week the density rests on fewer than two healthy readings at 81%
of the readings. So there the distribution says how much the score depends on single
healthy readings. It is not a smooth band.

### The implementation

Both arms compute the weights once per reading as plain numbers. To keep a reading
far from the healthy day from underflowing, the weights are scaled so the largest
is 1, and the log of the scale is added back at the end. Both arms then evaluate
the same formula and differ in how they form the sum.

| | Monte Carlo, the status quo | UxHw® |
|---|---|---|
| A draw $`W_j`$ | One weight, picked at random | All weights, from one `UxHwDoubleDistFromSamples` call |
| The sum of 144 draws | 144 picks, added | 8 additions of independent copies, by doubling |
| One evaluation gives | One sample of $`S^*`$ | The distribution of $`S^*`$ |
| Evaluations | $`N`$ | 1 |

**Monte Carlo**, in [`src/kernel-monte-carlo.c`](src/kernel-monte-carlo.c),
resamples the healthy day. Natively each call of `UxHwDoubleDistFromSamples`
returns one weight picked at random.

```c
for (size_t ii = 0; ii < kMbReferenceLength; ii++)
{
	sum += UxHwDoubleDistFromSamples(weights, kMbReferenceLength);
}
```

**UxHw**, in [`src/kernel-uxhw.c`](src/kernel-uxhw.c), builds the sum as a
distribution. Adding two independent values convolves their distributions, so
`sumOfIndependentDraws` doubles one draw to 2, 4, up to 128 draws, and adds the
copies for 16 and 128.

```c
const double meanWeight = sumOfIndependentDraws(weights->weight) / (double) kMbReferenceLength;

return mbSurprisalInBits(weights->logScale, meanWeight);
```

The kernel density is in [`src/mb-reference.c`](src/mb-reference.c).

## Getting started

Clone with the submodules.
```sh
git clone --recursive git@github.com:signaloid/Signaloid-Demo-PredictiveMaintenance-MotorBenchSurprisal.git
```

If the submodule directories are empty, run `git submodule update --init`.

## Running on Signaloid Cloud Developer Platform

You need a Signaloid account, which you can get [here](https://get.signaloid.io).
Click the "add to signaloid.io" button at the top of this README to connect the
repository. The application runs from inside `inputs/`, so it finds the stream
by name.

## Running locally

The native build needs GNU Make, a C compiler and the GNU Scientific Library.

```sh
make local-build                  # builds demo-native-mc
make local-run                    # replays the stream, Monte Carlo
make local-run NOW=2737           # evaluated at reading 2737 only
make stream                       # regenerates inputs/motor-stream.csv
```

Run natively with `-M`, as `make local-run` does. Without it the native build runs
the UxHw kernel. Its doubling needs `UxHwDoubleGetIndependentCopy` to return an
independent copy, which only Signaloid hardware does. Natively it returns the same
value, so the result is wrong. The same holds for `-o`, which is only allowed
without `-M`.

In Monte Carlo mode `data.out` holds the total execution time in µs of all
evaluated readings on the first line, and the samples of the last evaluated reading
after it.

## Command-line options

| Short | Long | Type | Default | Description |
|---|---|---|---|---|
| `-S` | `--select-output` | int | 1 | 0 is the surprisal. It is the only output, so 1, all outputs, selects it too |
| `-n` | `--now` | int | | Replay the stream up to this reading and evaluate only there. Without it every reading from 145 on is evaluated. |
| `-i` | `--input` | string | `motor-stream.csv` | Stream file with the header `timestamp,current_a,winding_temperature_c,vibration_mm_s` |
| `-M` | `--multiple-executions` | int | 1 | Monte Carlo replicates per evaluated reading, for local execution |
| `-T` | `--time` | flag | false | Print the kernel time |
| `-j` | `--json` | flag | false | JSON output for the last evaluated reading, without the table |
| `-o` | `--output` | string | | Write the output to a CSV file |
| `-h` | `--help` | flag | false | Show the help |

On the Signaloid platform `-M` is not needed. A distribution-enabled execution
gives the whole distribution in one run.

## Output types

The application prints one row per reading. The row holds the reading's three
channels, its surprisal as one number, and the mean of $`S^*`$. The last evaluated
reading is then printed in full.

- `-S 0`, the surprisal $`S^*`$ in bits.


## Possible real data set replacements

Any stream with the same header can be replayed with `-i`. Each of these needs one
step first.

| Data set | What it has | Step |
|---|---|---|
| [UCI, condition monitoring of hydraulic systems](https://archive.ics.uci.edu/dataset/447/condition+monitoring+of+hydraulic+systems) | 2205 cycles of 60 s with motor power, four temperatures and vibration in mm/s. Each cycle is labeled with the cooler's condition, 100%, 20% or 3%. CC BY 4.0. | Write one row per cycle with the mean motor power, a temperature and the vibration. Take the healthy day from cycles at full cooler efficiency. |
| [Paderborn University, electric motor temperature](https://www.kaggle.com/datasets/wkirgsn/electric-motor-temperature) | 185 hours of a permanent magnet synchronous motor on a test bench, at 2 Hz. Currents, voltages, speed, torque, and stator and rotor temperatures. No vibration. CC BY-SA 4.0. | Write the current magnitude from `i_d` and `i_q`, and a stator temperature. With no vibration, the vibration column must also be removed from the reader in `src/mb-stream.c` and the table in `src/main.c`. |

## Limitations

- The data is synthetic, and its readings are independent given the load. Real
  readings are correlated in time, which the bootstrap ignores. The winding
  temperature is also treated as settled at every reading, with no thermal lag.
- The bootstrap can be much narrower than the true law where the healthy day has
  few readings, as at reading 2737.
- Far from the healthy day the density rests on one or two healthy readings, even
  with three channels. That happens at 1404 of the 3888 evaluated readings. More
  channels make it worse.
- For a reading far enough from the healthy day, every weight but the largest
  can underflow to zero. A resample that misses the largest then has an infinite
  surprisal. This does not happen on this stream, where the smallest weight is
  about 1e-70.
- $`H`$ is fixed on the first day. Its own uncertainty is not carried.
- A high surprisal says a reading is unusual, not that the motor is failing.

---

## References

[^montsinger]: The rule goes back to Montsinger, V. M. 1930. Loading Transformers by Temperature. Transactions of the American Institute of Electrical Engineers 49(2).

[^scott]: Scott, D. W. 1992. Multivariate Density Estimation. Theory, Practice, and Visualization. Wiley.

[^bootstrap]: Efron, B. 1979. Bootstrap Methods. Another Look at the Jackknife. The Annals of Statistics 7(1), 1-26.
