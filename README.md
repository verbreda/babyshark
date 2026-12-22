# BabyShark

[![CI](https://github.com/verbreda/babyshark/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/verbreda/babyshark/actions/workflows/ci.yml)

BabyShark is a text-based GUI network monitoring and debug tool. It is designed
to be used on embedded Linux systems where a display manager is not supported
or X11 forwarding is too much of a pain or insecure. It fills the gap between
a full featured Wireshark and an overly complicated command line tool like tshark
or tcpdump.

The primary goal of BabyShark is to monitor specific packet "streams" (same
interface, source and destination MAC, IP address, transport protocol and port,
VLAN, and PCP value).

BabyShark supports the following features:

* VLAN-tagged Ethernet frame monitoring
* IPv4 and IPv6 monitoring (narrow columns abbreviate long IPv6 addresses)
* TCP/UDP, ICMP/ICMPv6, IGMP, PTP, and LLDP decoding
* Raw packet hex view
* ARP, IGMP, and ICMP detail pages
* Supports both wired and wireless (WiFi) Ethernet
* Supports bluetooth monitoring
* Test packet generation / transmittal
  * Packet definitions stored in XML file
* NCurses color themes (the default theme is `dark`)
* Per-stream data totals and wire bandwidth statistics.

## Documentation

The [project wiki](https://github.com/verbreda/babyshark/wiki) covers
installation and usage, the keyboard reference, `babyshark.xml` configuration
and themes, packet generation, supported protocols, build and test workflows,
CI/releases, and the source architecture.

## Reporting issues

Bugs and feature requests are tracked in
[GitHub Issues](https://github.com/verbreda/babyshark/issues). The historical
SourceForge tickets were migrated there and carry the `sourceforge` label.
See [CONTRIBUTING.md](CONTRIBUTING.md) for build and test guidance, and
[SECURITY.md](SECURITY.md) to report a vulnerability privately.

## Building from source

The following prerequisites must be installed:

* cmake (>= 3.16)
* g++ (C++17 support)
* libc6-dev
* libpcap-dev (>= 1.5)
* libncurses-dev (>= 6.0)
* xxd
* binutils (`objdump`)
* dpkg-dev and file (for the Debian package)

The `pcap_iface_mgr` library is vendored as the `third_party/pcap_iface_mgr`
git submodule. Clone with `git clone --recurse-submodules`, or initialize it in
an existing checkout with:

```bash
git submodule update --init --recursive
```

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

Runtime dependencies are calculated from the linked binary with
`dpkg-shlibdeps`, so `dpkg` verifies the actual `libc6`, `libstdc++6`,
`libpcap` and ncurses requirements before installing. A generated `preinst`
also checks the target's glibc version against the binary's ELF symbol
requirements and fails with a clear message if it is too old. This happens
for every package built from this project, including CI release artifacts;
no per-release metadata edits are needed.

## Building with unit tests

The following additional prerequisites are required for the unit-test build:

* `gcovr` (optional, for the HTML/XML coverage targets)
* `lcov` (optional, for the LCOV coverage target)
* GoogleTest: either the vendored `googletest-src` submodule or a system
  GoogleTest installation. CMake prefers the vendored copy and falls back to
  `find_package(GTest)`.

From the root of the cloned directory, initialize the submodules:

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

Each GoogleTest case is registered with CTest individually, so CTest reports
and selects them per case (`ctest -R TestBuild`, `ctest -N` to list them).

The test executable can also be run directly. The optional argument selects
the pcap directory:

```bash
./parsers/parser_tests
./parsers/parser_tests ../../parsers/tests/pcaps
```

## Continuous integration and delivery

`.github/workflows/ci.yml` runs on every push, pull request, or manual
workflow dispatch. It initializes the submodules (`googletest-src` and
`third_party/pcap_iface_mgr`), installs the build dependencies, and runs these
jobs:

* **Build (Debug and Release)** with warnings treated as errors. The Release
  job also builds the Debian package and keeps it as an artifact.
* **Parser tests** using `ctest`, with Cobertura coverage from `gcovr`.
* **ASan/UBSan parser tests** in a sanitizer build. This job is allowed to
  fail so a sanitizer finding is visible without blocking packaging.

The pipeline also writes the coverage summary to the job summary page
and uploads `coverage.xml`, the coverage text summary, and the last test log.
Superseded runs on the same branch are cancelled automatically.

Pushing a tag such as `v3.1.0` runs `.github/workflows/release.yml`, which
repeats the parser tests, builds the Release binary and Debian package, and
attaches the package to a GitHub Release.

Since this program requires root (sudo) access to open raw sockets, gdb needs to
be run as root when debugging. One way to enable this without entering a password
every time is to enable it with visudo. Run `sudo visudo` and add the following
line:

```bash
<username> ALL=(root) NOPASSWD:/usr/bin/gdb
```
