#!/bin/sh
# Prueba de paridad JS / C++. Uso: run.sh <carpeta del prototipo> <three.cjs>
set -e
D=$(cd "$(dirname "$0")" && pwd); O=$(mktemp -d); trap 'rm -rf "$O"' EXIT
node "$D/gen_trace.cjs" "$1" "$2" "$O"
g++ -std=c++20 -O2 -Wall -Wextra -Wshadow -I"$D/../Source/CheesyDoesIt" "$D/parity.cpp" "$D"/../Source/CheesyDoesIt/RCCore/*.cpp -o "$O/parity"
"$O/parity" "$O"
