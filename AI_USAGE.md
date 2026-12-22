# AI-assisted development record

Date of disclosure: 2026-11-29
Last updated: 2026-12-22

## Tools used

* OpenCode coding-agent harness, model `opencode/big-pickle` ("Big Pickle").
* General-purpose and exploration subagents launched by the same harness for
  parallel code changes and post-change audits.
* AI-generated verification harnesses were kept outside the repository under
  `/tmp/opencode/` and are **not** part of this distribution.

The AI tools are not copyright holders. The copyright holder reviewed and
accepted every change listed below; all AI-assisted code is licensed under the
project's MIT License (see `LICENSE`).

## Scope of AI usage

AI was used for both analysis and implementation:

1. Source review and prioritized bug/improvement reports (severity, file:line
   references, concrete fixes).
2. Implementation of fixes across the parser, core, UI, build, script and test
   areas (70 files in the disclosed change set).
3. Follow-up hardening: empty-list guards, capture-filter lifetime and live
   application, poll-based idle capture, `periodUS = 0` as a no-sleep mode,
   terminal restoration on abnormal exit, chart spike clipping, and a runtime
   TX-thread cap based on `hardware_concurrency()`.
4. Added the `--no-color` / `--no-colors` command-line option and centralized
   the ncurses color-state checks in `draw_common`.
5. Added an Ethernet length-field transmit mode: a sequential payload follows
   the Ethernet header with no IPv4/UDP headers, and the EtherType field
   carries the payload length. Persisted in XML and exposed in the Pkts page.
6. Added an IPv4 raw-payload transmit mode with a user-defined protocol other
   than UDP/TCP; the payload follows the IPv4 header directly. Persisted in
   XML with an editable protocol field on the Pkts page.
7. Simplified the Pkts page with a single frame-type selector (Raw Ethernet,
   Raw IPv4, UDP/IPv4) that shows only the fields relevant to the selection.
8. Test/fuzz verification and cleanup of build and packaging scripts.
9. Generation of `TODO.txt` (outstanding-improvements list) and this document.
10. CI pipelines for GitHub Actions (Debug/Release builds,
    Debian packaging, parser tests with Cobertura coverage, and optional
    ASan/UBSan tests), complete CPack/Debian metadata, and the associated
    README, INSTALL and TODO updates.
11. Debian packaging hardening: runtime dependencies are derived from the
    linked binary with `dpkg-shlibdeps`, and a generated `preinst` fails early
    on a target whose glibc is older than the ELF symbol requirements. CI
    verifies the resulting control metadata.
12. Default theme changed to `dark` (selected by name), so a fresh profile
    starts on the dark theme without reordering the built-in theme list.
13. Ctrl+Up and Ctrl+Down now scroll the help view as well as the hex packet
    view, using app-defined key bindings instead of hard-coded ncurses codes.
14. `TCPPortToStr()` now returns `std::string` instead of writing into a
    caller buffer, matching `UDPPortToStr()`.
15. Long IPv6 addresses are abbreviated in the Layer-3 table through
    `IPv6Address::ToAbbrevString()`, which keeps the longest fitting prefix and
    suffix at group boundaries.
16. Remaining cppcheck style/performance advisories were resolved (bounds
    macro, const-correctness, initializer lists, `override`, dead code, and
    casts). The documented analysis command now reports no advisories outside
    the vendored `tinyxml2`.
17. Migrated the SourceForge ticket backlog (26 tickets) to GitHub Issues,
    preserving descriptions, discussion, milestones, state, and the `bug` /
    `documentation` classification. Tickets whose functionality already exists
    were created closed with a resolution note, and the open backlog was
    assigned to the maintainer.
18. Added contributor and security documentation (`CONTRIBUTING.md`,
    `SECURITY.md`, `CODEOWNERS`), plus GitHub issue forms and a
    pull-request template.
19. Vendored `pcap_iface_mgr` as the `third_party/pcap_iface_mgr` git
    submodule (pinned to v0.1.0) and switched CMake to build it from there
    instead of a sibling checkout outside the repository. README, INSTALL and
    CONTRIBUTING document the submodule initialization step.
20. Restored the previous `SIGTERM`/`SIGHUP`/`SIGINT` dispositions on clean
    shutdown, marked the self-pipe descriptors close-on-exec, drained stale
    signal bytes before installing handlers, and rolled back partial installs
    (consistency with `babysharkxml`).
21. Added `workflow_dispatch` to `.github/workflows/ci.yml` so the test and
    packaging pipeline can be started manually from GitHub Actions.
22. Refreshed the repository and wiki documentation for the `pcap_iface_mgr`
    architecture, current CMake/libpcap minimums, both git submodules, manual
    CI runs, signal-handler restoration, and Ctrl+arrow scrolling in the help
    view.

## Files touched by AI

The per-file header notice described below appears in every modified C++
source/header file, in `CMakeLists.txt`, `parsers/CMakeLists.txt`, both shell
scripts under `scripts/`, and the CI workflows under `.github/workflows/`:

* `src/` — port/config/data/stats/address/container/main files.
* `parsers/` — parser implementations, headers, CMake file and
  `tests/parser_tests.cpp`.
* `pages/` — UI pages, chart rendering, ncurses session handling and headers.
* Root/build — `CMakeLists.txt`, `LICENSE`, `README.md`, `INSTALL`,
  `AI_USAGE.md`, `TODO.txt`, `.gitignore`, `.github/workflows/ci.yml`,
  `.github/workflows/release.yml`, `scripts/gen_help_cpp.sh`,
  `scripts/gen_deb_preinst.sh`, `scripts/run_cppcheck.sh` and
  `scripts/postinst`.

The separate GitHub wiki (Home, Installation, Usage, Views and Keys,
Configuration, Packet Generation, Supported Protocols, Building and Testing,
CI and Releases, Architecture, Troubleshooting) was also refreshed by AI in the
same documentation pass.

`help.txt` was also edited by AI (keystroke and documentation corrections), but
it is rendered verbatim in the application's help screen, so no inline comment
was added there; its AI involvement is recorded here instead.

## License-compatibility check

All changed files and all added lines were scanned for foreign license and
attribution markers (`GPL`/`AGPL`/`LGPL`, Apache, MPL, BSD-3-Clause, CC-BY,
Stack Overflow, SPDX identifiers and "adapted from"/"based on" notices). No
such markers were found in AI-generated blocks. New files carry the project's
existing MIT header, and all AI-generated implementations were written from
scratch for this project rather than copied from external sources.

## Verification performed

* Debug, Release and ASan/UBSan builds: 0 errors, 0 warnings.
* Sanitizer fuzz harness: 1,222 pcaps and 66,704 truncated/mutated parses,
  no sanitizer findings.
* 28 parser tests pass with the initialized `googletest-src` submodule under
  both the normal test build and the ASan/UBSan build. Each GoogleTest case is
  registered with CTest individually, so `ctest` reports them per case.
* The generated Debian package was inspected with `dpkg-deb` to confirm its
  metadata, dependencies, generated `preinst` and executable `postinst`.
* cppcheck: 0 errors, 0 warnings, and 0 style/performance advisories outside
  the vendored `tinyxml2`.
* IPv6 abbreviation was checked against long, compressed, and loopback
  addresses; `ctest` passes in the test build.

## How the notice appears in code

Each AI-touched C++ file has a short comment immediately after its MIT license
block:

```cpp
/* AI-assisted: portions of this file were generated or modified with AI
   assistance (OpenCode / Big Pickle) and reviewed by the maintainer. All such
   portions are licensed under the MIT License above. See AI_USAGE.md. */
```

CMake and shell files use equivalent `#` comments after any shebang line.
