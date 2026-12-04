#!/usr/bin/env bash
# Checks that a Windows exe built with `make STATIC=1` only needs DLLs that
# ship with Windows, so it runs on a machine without MSYS2.

set -euo pipefail

EXE=${1:?usage: check-static-exe.sh path/to/game.exe}

dlls=$(objdump -p "$EXE" | sed -n 's/.*DLL Name: //p' | tr -d '\r' | sort -u)

echo "DLLs imported by $EXE:"
echo "$dlls" | sed 's/^/  /'

# Runtime DLLs that come from the MSYS2/MinGW toolchain, not from Windows.
bad=$(echo "$dlls" | grep -iE '^(libstdc\+\+|libgcc_s|libwinpthread|libncurses|libtinfo|msys-)' || true)

if [ -n "$bad" ]; then
  echo "FAIL: not fully static, still needs:"
  echo "$bad" | sed 's/^/  /'
  exit 1
fi

echo "PASS: only Windows system DLLs"
