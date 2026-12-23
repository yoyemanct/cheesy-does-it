#!/bin/sh
# Paridad JS / C++ de los tres recorridos del cielo. Uso: run_cielo.sh <carpeta escenarios/cielo> <three.cjs>
set -e
D=$(cd "$(dirname "$0")" && pwd); O=$(mktemp -d); trap 'rm -rf "$O"' EXIT
node "$D/gen_trace_cielo.cjs" "$1" "$2" "$O"
g++ -std=c++20 -O2 -Wall -Wextra -Wshadow -I"$D/../Source/CheesyDoesIt" "$D/parity.cpp" "$D"/../Source/CheesyDoesIt/RCCore/*.cpp -o "$O/parity"
"$O/parity" "$O"
