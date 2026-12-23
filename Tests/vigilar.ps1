# Vigila la física en todos los niveles, fuera del motor (cerca de un minuto). Falla si un ratón flota, atraviesa algo o sube sin motivo.
$raiz=Split-Path $PSScriptRoot; $o="$raiz\Saved\Guiones\obj"; $src="$raiz\Source\CheesyDoesIt"
& "$PSScriptRoot\simular.ps1" '11_*' | Out-Null; & "$PSScriptRoot\partidas.ps1" 1 | Out-Null   # dejan los niveles en texto y las rutas del compilador
Get-Content "$o\madrid.txt" | Where-Object {$_ -match '^(floor|box|cyl)'} | ForEach-Object { if($_ -match '^floor'){$_}else{"$_ -1"} } | Out-File "$o\plaza.txt" -Encoding ascii
$vc=(Get-Item 'F:\DevTools\BuildTools\VC\Tools\MSVC\14.50*'|Select-Object -Last 1).FullName
& "$vc\bin\Hostx64\x64\cl.exe" /nologo /utf-8 /std:c++20 /O2 /fp:precise /EHsc /W3 "/I$src" "/I$PSScriptRoot" "/Fo$o\" "/Fe$o\vigilar.exe" "$PSScriptRoot\vigilar.cpp" "$src\RCCore\RCSim.cpp" "$src\RCCore\RCScript.cpp" "$src\RCCore\RCWatch.cpp" "$src\RCCore\RCDuel.cpp" "$src\RCCore\RCDuelBot.cpp" | Where-Object {$_ -match 'error|warning'}
if($LASTEXITCODE){exit 1}
& "$o\vigilar.exe" $o "$PSScriptRoot\guiones_vistas\paris_compartido.txt" "$PSScriptRoot\guiones_vistas\paris_atajo_compartido.txt" (Get-ChildItem "$PSScriptRoot\guiones\*.txt").FullName