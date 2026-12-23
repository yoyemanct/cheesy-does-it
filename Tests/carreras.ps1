# Compila carreras.cpp y juega muchas carreras fuera del motor. Ej.: carreras.ps1 puerto 40 4 1 r ; antes, simular.ps1 deja los niveles en texto
param([string]$Lugar='paris',[int]$Cuantas=20,[int]$Corredores=4,[int]$Semilla=1,[string]$Modo='r')
$raiz=Split-Path $PSScriptRoot; $o="$raiz\Saved\Guiones\obj"; $src="$raiz\Source\CheesyDoesIt"
$vc=(Get-Item 'F:\DevTools\BuildTools\VC\Tools\MSVC\14.50*'|Select-Object -Last 1).FullName; $k='F:\Windows Kits\10'; $v=(Get-ChildItem "$k\Include"|Select-Object -Last 1).Name
$env:INCLUDE="$vc\include;$k\Include\$v\ucrt;$k\Include\$v\shared;$k\Include\$v\um"; $env:LIB="$vc\lib\x64;$k\Lib\$v\ucrt\x64;$k\Lib\$v\um\x64"; $env:TEMP='F:\DevTools\tmp'; $env:TMP=$env:TEMP
$c=(Get-ChildItem "$src\RCCore\*.cpp" | Where-Object Name -ne RCVals.cpp).FullName
& "$vc\bin\Hostx64\x64\cl.exe" /nologo /utf-8 /std:c++20 /O2 /fp:precise /EHsc /W3 "/I$src" "/I$PSScriptRoot" "/Fo$o\" "/Fe$o\carreras.exe" "$PSScriptRoot\carreras.cpp" $c | Where-Object {$_ -match 'error|warning'}
if($LASTEXITCODE){exit 1}; & "$o\carreras.exe" "$o\$Lugar.txt" "$raiz\Content\Data\Rutas\$Lugar.txt" $Cuantas $Corredores $Semilla $Modo