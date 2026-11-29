#!/bin/sh
# Usage: compat/try.sh <dir> <file> [nerrors]  - syntax-check one TU with MinGW.
ROOT=$(cd "$(dirname "$0")/.." && pwd)
cd "$ROOT/$1" && i686-w64-mingw32-g++ -std=gnu++98 -fsyntax-only -fpermissive -w \
  -include "$ROOT/compat/include/watcom_compat.h" -I"$ROOT/compat/include" \
  -DPORT_GAME_TU -DWOLAPI_INTEGRATION -DENGLISH=1 -DWINSOCK_IPX -iquote . -I"$ROOT/win32lib/include" -I"$ROOT/winvq/include" \
  "$2" 2>&1 | grep -E 'error|fatal' | head -${3:-30}
