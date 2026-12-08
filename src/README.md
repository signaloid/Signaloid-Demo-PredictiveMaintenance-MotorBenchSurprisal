# Source code

## main.c
Argument handling, the replay loop over the stream, the per-reading table and
the final output.

## kernel.c/h
`kernel.h` declares the output index and `KernelParameters`, the healthy
reference and the reading to evaluate. `kernel.c` computes the kernel weights of
the reading once and passes them to the UxHw or the Monte Carlo kernel.

## kernel-uxhw.c/h
The UxHw kernel. It evaluates once. The sum of 144 independent draws from
`UxHwDoubleDistFromSamples` is built by repeated doubling with
`UxHwDoubleGetIndependentCopy`.

## kernel-monte-carlo.c/h
The Monte Carlo kernel. It loops over the iterations and stores one bootstrap
replicate per iteration.

## mb-reference.c/h
The healthy reference, fixed at the end of the first day. The whitening, the
kernel width and the kernel weights of a reading.

## mb-stream.c/h
Reading the stream one row at a time. Keeps the latest reading and a copy of the
first day.

## utilities.c/h
These contain utility methods for parsing, setting, and reporting
the usage of demo-specific command-line arguments of C/C++ demo applications.
These methods call similar methods from `common.c` for handling
command-line arguments common to all of our C/C++ demo applications.

## common.c/h
These contain utility methods for parsing, setting, and reporting
the usage of command-line arguments common to all of our C/C++ demo applications,
as well as other methods that we commonly use across our
C/C++ demo applications, e.g., standard methods for I/O handling. These
source files are symlinks to the original files contained in the repository
[Signaloid-Demo-CommonUtilityRoutines](https://github.com/signaloid/Signaloid-Demo-CommonUtilityRoutines)
which is included as a submodule in `submodules/common`.

## uxhw.c/h
These contain methods that implement the probabilistic versions of the methods
in the UxHw API (e.g., `UxHwDoubleGaussDist`) and uses the GNU Scientific Library (GSL)
random number generators to achieve that. This allows building our C/C++ demo applications
natively (i.e., on conventional architectures) and running native Monte Carlo evaluations
of our C/C++ demo applications without modifying the source code.
These source files are symlinks to the original files and are contained in the repository
[Signaloid-Demo-UxHwCompatibilityForNativeExecution](https://github.com/signaloid/Signaloid-Demo-UxHwCompatibilityForNativeExecution)
which is included as a submodule in `submodules/compat`.

## config.mk
Signaloid cores use this file to identify the source codes they will use when
building the C/C++ demo application.

# To Build Natively on Non-Signaloid Platforms
From the repository root, run:
```
make local-build
```
This builds the executable `demo-native-mc`. See the top-level `README.md`
for the prerequisites and for how to run it from `inputs/`.
