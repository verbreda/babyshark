#!/usr/bin/env bash
# AI-assisted: portions of this script were generated or modified with AI
# assistance (OpenCode / Big Pickle) and reviewed by the maintainer.
# Licensed under the MIT License; see LICENSE and AI_USAGE.md.

set -euo pipefail

SCRIPT=$(realpath "$0")
SCRIPTPATH=$(dirname "$SCRIPT")
ROOT=$(realpath "${SCRIPTPATH}/..")

cppcheck "${ROOT}/src" "${ROOT}/parsers/src" "${ROOT}/pages/src" \
    -I/usr/include \
    -I/usr/include/x86_64-linux-gnu \
    -I/usr/include/c++/12 \
    -I/usr/include/linux \
    -I"${ROOT}/src" \
    -I"${ROOT}/parsers/src" \
    -I"${ROOT}/pages/src" \
    -DVERSION=\"3.0\" \
    --enable=style,performance,warning,portability,missingInclude \
    --suppressions-list="${SCRIPTPATH}/cppcheck_suppress.txt" \
    --error-exitcode=2
