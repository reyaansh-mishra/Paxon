#!/usr/bin/env bash
set -uo pipefail

# Global list of dirs to build. Edit me. Built top to bottom.
DIRS=(
    "EarlyBoot"
    "LibFS"
)

ROOT="$(pwd)"
FAILED=()

while ((${#DIRS[@]} > 0)); do
    # shift from the front
    dir="${DIRS[0]}"
    DIRS=("${DIRS[@]:1}")

    echo "==> [$dir]"
    if [[ ! -d "$ROOT/$dir" ]]; then
        echo "    skip: not a directory" >&2
        FAILED+=("$dir (missing)")
        continue
    fi

    # subshell so the cd doesn't leak
    if ! (cd "$ROOT/$dir" && ./build.sh); then
        echo "    build failed" >&2
        FAILED+=("$dir")
    fi
done

if ((${#FAILED[@]} > 0)); then
    echo
    echo "Failed: ${FAILED[*]}" >&2
    exit 1
fi

echo "All builds OK."
