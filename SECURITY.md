# Security policy

## Supported versions

| Version | Supported |
| --- | --- |
| 3.1.x | Yes |
| 3.0.x and older | No |

## Reporting a vulnerability

Please do not open a public issue for security problems.

- Email <david@verbree.org>.
- GitHub: use **Security → Report a vulnerability** to open a private advisory.

Include the affected version (`babyshark --version`), platform and glibc
version, reproduction steps, and impact.

You can expect an acknowledgement within 7 days and an assessment within 30
days. Please allow time for a fix before public disclosure.

## Scope

Security-relevant areas include:

- packet parsers and the capture path (`parsers/`, `src/data.cpp`,
  `third_party/pcap_iface_mgr`)
- privilege handling (`cap_net_raw`, `cap_net_admin`, Debian maintainer scripts)
- the build and packaging scripts (`CMakeLists.txt`, `scripts/`)
