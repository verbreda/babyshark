# BabyShark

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

The following prerequites must be installed:

* cmake
* g++
* libc6-dev
* libpcap-dev (>=1.0)
* libncurses-dev (>=6.0)
* xxd

Run the `build_all.sh` script to build both the debug and release versions as well as the .deb installer.

The Debian package grants `cap_net_raw` and `cap_net_admin` to the installed
binary in its `postinst` so capture works without root. Configure with
`-DBABYSHARK_DEB_SETCAP=OFF` to omit that step. A plain `cmake --install`
does not change capabilities.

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


Since this program requires root (sudo) access to open raw sockets, gdb needs to 
be run as root when debugging. One way to enable this without entering a password
every time is to enable it with visudo. Run `sudo visudo` and add the following
line:

```bash

<username> ALL=(root) NOPASSWD:/usr/bin/gdb

```