# Contributing to BabyShark

Thanks for helping improve BabyShark. The project is maintained on GitHub.

## Reporting bugs and requesting features

- Bug and feature tracker: <https://github.com/verbreda/babyshark/issues>
- Security problems: do **not** open a public issue; see
  [SECURITY.md](SECURITY.md).

Use the Bug or Feature template so reports include the version, platform, and
reproduction steps.

## Building and testing

Prerequisites and full instructions are in the [README](README.md) and the
[wiki](https://github.com/verbreda/babyshark/wiki/Building-and-Testing).

```bash
# Initialize the googletest-src and third_party/pcap_iface_mgr submodules
git submodule update --init --recursive

# Debug build
cmake -S . -B build/debug -DCMAKE_BUILD_TYPE=Debug
cmake --build build/debug --parallel

# Tests (28 GoogleTest cases, one CTest entry per case)
cmake -S . -B build/tests -DCMAKE_BUILD_TYPE=tests
cmake --build build/tests --parallel
ctest --test-dir build/tests --output-on-failure

# Strict Release build and Debian package
cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release -DBABYSHARK_WERROR=ON
cmake --build build/release --parallel
cpack --config build/release/CPackConfig.cmake -G DEB
```

Static analysis: `./scripts/run_cppcheck.sh`.

## Code style

- C++17, 4-space indentation, opening braces on their own line, and the naming
  conventions already used in the surrounding code.
- Keep `-Wall -Wextra -Werror` clean.
- Prefer `const` correctness and fixed-size types from `<cstdint>`.
- Parser changes belong in `parsers/src/` with tests in `parsers/tests/`.

## Commits and pull requests

- Write an imperative summary line, optionally prefixed by area
  (`parsers: reject truncated IPv6 headers`).
- Reference issues with `Closes #N` in the pull request description.
- Keep changes focused; split unrelated work.
- AI-assisted changes must be disclosed in the commit summary with
  `(AI-assisted)` and recorded in `AI_USAGE.md`.
- Keep user-facing documentation current: `README.md`, `INSTALL`, `help.txt`,
  and the [wiki](https://github.com/verbreda/babyshark/wiki).

## License

BabyShark is MIT licensed. By contributing you agree that your changes are
provided under the same license.
