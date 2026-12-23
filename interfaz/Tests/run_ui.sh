#!/bin/sh
# Prueba la interfaz sin el motor. Necesita g++ (C++20); para las fotos, node con playwright.
# Uso: run_ui.sh [carpeta_salida] [Source/CheesyDoesIt con el juego ya parcheado]
set -e
here=$(cd "$(dirname "$0")" && pwd); src=$here/../Source/CheesyDoesIt; out=${1:-/tmp/ui}; mkdir -p "$out/json"
g++ -std=c++20 -O1 -g -fsanitize=address,undefined -Wall -Wextra -Wno-unused-parameter -Wshadow -I"$src" "$here/ui_test.cpp" "$src/RCUI/Core/RCUICore.cpp" "$src/RCUI/Core/RCUILang.cpp" -o "$out/ui_test"
"$out/ui_test" "$here/letras.txt" "$out/json" "$here/../Content/UI/Textos/textos.tsv"
if [ -n "$2" ]; then for f in SRCRoot RCUIAssets RCLang; do g++ -std=c++20 -fsyntax-only -Wall -Wextra -Wshadow -Wno-unused-parameter -Wno-reorder -I"$here/motor-simulado" -I"$src" -I"$2" "$src/RCUI/$f.cpp"; done; echo "puente: tipos correctos contra el motor simulado"; fi
if [ -n "$PW" ]; then node "$here/foto.cjs" "$out/json" "$here/../Content/UI" "$out/fotos"; fi
