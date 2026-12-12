# FANET Simulation with AODV and AODV-ETX in ns-3.38

This repository contains the ns-3.38 code used in a thesis comparing standard
AODV and AODV-ETX in a flying ad hoc network (FANET). The experiments vary the
number of UAVs, their speed, and the offered traffic load. The results include
packet delivery ratio (PDR), delay, throughput, routing overhead, Route Error
(RERR) count, route lifetime, and connectivity ratio.

## Repository layout

| Path | Contents |
| --- | --- |
| [`src/aodv-etx/`](src/aodv-etx/) | AODV-ETX implementation. |
| [`src/aodv/`](src/aodv/) | Standard AODV used as the baseline. |
| [`scratch/aodv-etx-fanet.cc`](scratch/aodv-etx-fanet.cc) | FANET simulation and its parameters. |
| [`program/`](program/) | Scripts for running scenarios, processing results, and generating plots. |
| [`results/ALL_SUMMARY.csv`](results/ALL_SUMMARY.csv) | One row of summary metrics per scenario label and protocol. |
| [`results/graphs/`](results/graphs/) | Overall, scenario-group, and per-run plots. |

## Building the simulator

On Linux, install Bash, Python 3, CMake, a C++ compiler such as GCC, and either
Ninja or Make. From the root of this repository, run

```bash
./ns3 configure
./ns3 build
```

## Running the experiments

The following command runs scenario `T13K1` with 5 UAVs, an average speed of
10 m/s, and an offered load of 16 kbps per flow.

```bash
./program/jalankan_skenario.sh 5 10 16 T13K1
```

The script runs 50 repetitions for each protocol, for a total of 100 runs
per scenario label. To run all 15 labels (1,500 runs), use

```bash
./program/run_all_15skenario.sh
```

The scripts write raw outputs and per-scenario CSV summaries to `results/`
and update `results/ALL_SUMMARY.csv`. Run the full batch to regenerate the
summary for all 15 labels.

## Generating plots

The repository includes the generated plots and the combined CSV summary.
To regenerate the plots, install the Python packages `matplotlib`, `numpy`,
and `pandas`, then run

```bash
python3 program/plot_graphs.py
```

The summary plots can be generated from `ALL_SUMMARY.csv`. The per-run plots
in `results/graphs/per_seed/` require the per-scenario CSV files produced by
the experiment scripts. [`.gitignore`](.gitignore) excludes those CSV files
and the raw simulation outputs.

## License and ns-3 documentation

See [LICENSE](LICENSE) for the license and [AUTHORS](AUTHORS) for ns-3
attribution. The original ns-3 README follows.

---

## The Network Simulator, Version 3


[![codecov](https://codecov.io/gh/nsnam/ns-3-dev-git/branch/master/graph/badge.svg)](https://codecov.io/gh/nsnam/ns-3-dev-git/branch/master/)
[![Gitlab CI](https://gitlab.com/nsnam/ns-3-dev/badges/master/pipeline.svg)](https://gitlab.com/nsnam/ns-3-dev/-/pipelines)
[![Github CI](https://github.com/nsnam/ns-3-dev-git/actions/workflows/per_commit.yml/badge.svg)](https://github.com/nsnam/ns-3-dev-git/actions)


## Table of Contents

1) [An overview](#an-open-source-project)
2) [Building ns-3](#building-ns-3)
3) [Running ns-3](#running-ns-3)
4) [Getting access to the ns-3 documentation](#getting-access-to-the-ns-3-documentation)
5) [Working with the development version of ns-3](#working-with-the-development-version-of-ns-3)

> **NOTE**: Much more substantial information about ns-3 can be found at
<https://www.nsnam.org>

## An Open Source project

ns-3 is a free open source project aiming to build a discrete-event
network simulator targeted for simulation research and education.
This is a collaborative project; we hope that
the missing pieces of the models we have not yet implemented
will be contributed by the community in an open collaboration
process.

The process of contributing to the ns-3 project varies with
the people involved, the amount of time they can invest
and the type of model they want to work on, but the current
process that the project tries to follow is described here:
<https://www.nsnam.org/developers/contributing-code/>

This README excerpts some details from a more extensive
tutorial that is maintained at:
<https://www.nsnam.org/documentation/latest/>

## Building ns-3

The code for the framework and the default models provided
by ns-3 is built as a set of libraries. User simulations
are expected to be written as simple programs that make
use of these ns-3 libraries.

To build the set of default libraries and the example
programs included in this package, you need to use the
tool 'ns3'. Detailed information on how to use ns3 is
included in the file doc/build.txt

However, the real quick and dirty way to get started is to
type the command

```shell
./ns3 configure --enable-examples
```

followed by

```shell
./ns3
```

in the directory which contains this README file. The files
built will be copied in the build/ directory.

The current codebase is expected to build and run on the
set of platforms listed in the [release notes](RELEASE_NOTES.md)
file.

Other platforms may or may not work: we welcome patches to
improve the portability of the code to these other platforms.

## Running ns-3

On recent Linux systems, once you have built ns-3 (with examples
enabled), it should be easy to run the sample programs with the
following command, such as:

```shell
./ns3 run simple-global-routing
```

That program should generate a `simple-global-routing.tr` text
trace file and a set of `simple-global-routing-xx-xx.pcap` binary
pcap trace files, which can be read by `tcpdump -tt -r filename.pcap`
The program source can be found in the examples/routing directory.

## Getting access to the ns-3 documentation

Once you have verified that your build of ns-3 works by running
the simple-point-to-point example as outlined in 3) above, it is
quite likely that you will want to get started on reading
some ns-3 documentation.

All of that documentation should always be available from
the ns-3 website: <https://www.nsnam.org/documentation/>.

This documentation includes:

- a tutorial
- a reference manual
- models in the ns-3 model library
- a wiki for user-contributed tips: <https://www.nsnam.org/wiki/>
- API documentation generated using doxygen: this is
  a reference manual, most likely not very well suited
  as introductory text:
  <https://www.nsnam.org/doxygen/index.html>

## Working with the development version of ns-3

If you want to download and use the development version of ns-3, you
need to use the tool `git`. A quick and dirty cheat sheet is included
in the manual, but reading through the git
tutorials found in the Internet is usually a good idea if you are not
familiar with it.

If you have successfully installed git, you can get
a copy of the development version with the following command:

```shell
git clone https://gitlab.com/nsnam/ns-3-dev.git
```

However, we recommend to follow the Gitlab guidelines for starters,
that includes creating a Gitlab account, forking the ns-3-dev project
under the new account's name, and then cloning the forked repository.
You can find more information in the [manual](https://www.nsnam.org/docs/manual/html/working-with-git.html).
