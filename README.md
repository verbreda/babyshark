# BabyShark

[![CI](https://github.com/verbreda/babyshark/actions/workflows/ci.yml/badge.svg?branch=ai_developed)](https://github.com/verbreda/babyshark/actions/workflows/ci.yml)

BabyShark is a text-based GUI network monitoring and debug tool. It is designed
to be used on embedded linux systems where a display manager is not supported
or X11 forwarding is too much of a pain or insecure. It fills the gap between
a full featured WireShark and an overly complicated command line tool like TShark
or TCPDump.

The primary goal of BabyShark is to monitor specific packet "streams" (same source, destination MAC, IP, and UDP port, VLAN, and PCP value).

BabyShark supports the following features:

* VLAN-tagged Ethernet frame monitoring
* IPv4 monitoring
* Raw packet hex view
* ARP monitoring
* Supports both wired and wireless (WiFi) Ethernet
* Supports bluetooth monitoring
* Test packet generation / transmittal
  * Packet definitions stored in XML file
* NCurses colorization
* Per-stream data totals and wire bandwidth statistics.


## Building from source

The following prerequisites must be installed:

* cmake (>= 3.13)
* g++ (C++17 support)
* libc6-dev
* libpcap-dev (>= 1.0)
* libncurses-dev (>= 6.0)
* xxd
* dpkg-dev (for the Debian package)

Run the `build_all.sh` script to build both the Debug and Release versions as
well as the `.deb` installer. The package is written to `build/release` with a
name like `babyshark_<version>_<arch>.deb`.

To build manually:

```bash
mkdir -p build/release
cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release
cmake --build build/release --parallel
cpack --config build/release/CPackConfig.cmake -G DEB
```

### CMake options

| Option | Default | Purpose |
| --- | --- | --- |
| `BABYSHARK_WEXTRA` | `OFF` | Enable `-Wextra` warnings. |
| `BABYSHARK_WERROR` | `OFF` | Treat compiler warnings as errors. |
| `BABYSHARK_SANITIZE` | `OFF` | Build with AddressSanitizer and UBSan. |
| `BABYSHARK_DEB_SETCAP` | `ON` | Include the Debian `postinst` that grants capture capabilities. |

The Debian package grants `cap_net_raw` and `cap_net_admin` to the installed
binary in its `postinst` so capture works without root. Configure with
`-DBABYSHARK_DEB_SETCAP=OFF` to omit that step. A plain `cmake --install`
does not change capabilities.

### Installing the Debian package

```bash
sudo dpkg -i build/release/babyshark_*.deb
```

The package installs to `/usr/sbin/babyshark`. Install `libcap2-bin` on the
target if it is not already present so the maintainer script can apply the
capture capabilities.

## Building with unit tests

The following additional prerequisites are required for the unit-test build:

* `gcovr` (optional, for the HTML/XML coverage targets)
* `lcov` (optional, for the LCOV coverage target)
* GoogleTest: either the vendored `googletest-src` submodule or a system
  GoogleTest installation. CMake prefers the vendored copy and falls back to
  `find_package(GTest)`.

From the root of the cloned directory, initialize the submodule:

```bash
git submodule update --init --recursive
```

Create a test build and run the tests:

```bash
mkdir -p build/tests
cd build/tests
cmake -DCMAKE_BUILD_TYPE=tests ../..
cmake --build . -j
ctest --output-on-failure
```

The test executable can also be run directly. The optional argument selects
the pcap directory:

```bash
./parsers/parser_tests
./parsers/parser_tests ../../parsers/tests/pcaps
```

## Continuous integration and delivery

Two equivalent pipelines are checked in:

* `.github/workflows/ci.yml` for GitHub Actions (the primary pipeline).
* `.gitlab-ci.yml` for GitLab CI/CD.

Both initialize the `googletest-src` submodule, install the build
dependencies, and run these jobs on every push and pull request:

* **Build (Debug and Release)** with warnings treated as errors. The Release
  job also builds the Debian package and keeps it as an artifact.
* **Parser tests** using `ctest`, with Cobertura coverage from `gcovr`.
* **ASan/UBSan parser tests** in a sanitizer build. This job is allowed to
  fail so a sanitizer finding is visible without blocking packaging.

The GitHub pipeline also writes the coverage summary to the job summary page
and uploads `coverage.xml`, the coverage text summary, and the last test log.
Superseded runs on the same branch are cancelled automatically.

Pushing a tag such as `v3.0.0` runs `.github/workflows/release.yml`, which
repeats the parser tests, builds the Release binary and Debian package, and
attaches the package to a GitHub Release.


Since this program requires root (sudo) access to open raw sockets, gdb needs to 
be run as root when debugging. One way to enable this without entering a password
every time is to enable it with visudo. Run `sudo visudo` and add the following
line:

```bash

<username> ALL=(root) NOPASSWD:/usr/bin/gdb

```