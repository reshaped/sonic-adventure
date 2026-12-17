#!/usr/bin/env bash
# One region per build directory. The workflow clears it between steps.
set -euo pipefail
export REGION="${2:?expected a region}"
jobs=$(nproc)

case "$1" in
    check)
        export RETRY_WIBO_TIMEOUT=1
        out=$(make -np help)
        printf '%s\n' "$out" | grep -E '^(REGION_DEFINES|CHAIN|COMPILERS_MK|CONFIG) :='
        grep -Fxq "CONFIG := config/$REGION" <<< "$out"
        grep -Eq "^CHAIN := $REGION( |$)" <<< "$out"
        make build/1st_read/src/system/sbinit.bin
        awk '$2 == "build/1st_read/src/system/sbinit.bin"' "config/$REGION/SHA256SUMS" | sha256sum -c --quiet -
        make -j"$jobs" check
        make -j"$jobs" lint
        if [[ "$REGION" == jp ]]; then
            make build/gdi build/prskit
        fi
        ;;
    gcc)
        make -j"$jobs" dc-stubs SH_ELF=tools/sh-elf
        make -j"$jobs" dc-stubs SH_ELF=tools/sh-elf AICAFLOW="$PWD/tools/AICAflow"
        ;;
    *)
        echo "expected check or gcc" >&2
        exit 2
        ;;
esac
