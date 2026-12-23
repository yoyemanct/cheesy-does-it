# Compila partidas.cpp y juega muchas partidas de simulados fuera del motor. Ej.: partidas.ps1 200
param([int]$Partidas=200)
$raiz=Split-Path $PSScriptRoot; $o="$raiz\Saved\Guiones\obj"; New-Item -ItemType Directory -Force $o|Out-Null; $inv=[Globalization.CultureInfo]::InvariantCulture; function N($x){ ([double]$x).ToString('R',$inv) }
$J=Get-Content "$raiz\Content\Data\madrid.json" -Raw|ConvertFrom-Json; $l=@("floor $(N $J.floor) $(N $J.drop)")
$l+=foreach($c in $J.cols){ if($c.t -eq 'b'){"box $(N $c.x0) $(N $c.x1) $(N $c.z0) $(N $c.z1) $(N $c.y0) $(N $c.y1) $(N $c.bot) 0"}elseif($c.t -eq 'c'){"cyl $(N $c.cx) $(N $c.cz) $(N $c.r) $(N $c.y0) $(N $c.y1) $(N $c.bot) 0"}else{throw "pieza $($c.t)"} }
$l+=foreach($s in $J.starts){"spawn $(N $s.x) $(N $s.y) $(N $s.z) $(N $s.yaw)"}; $l+=foreach($a in $J.arches){"arch $(N $a.x) $(N $a.y) $(N $a.z) $(N $a.r)"}; $l|Out-File "$o\madrid.txt" -Encoding ascii
$vc=(Get-Item 'F:\DevTools\BuildTools\VC\Tools\MSVC\14.50*'|Select-Object -Last 1).FullName; $k='F:\Windows Kits\10'; $v=(Get-ChildItem "$k\Include"|Select-Object -Last 1).Name
$env:INCLUDE="$vc\include;$k\Include\$v\ucrt;$k\Include\$v\shared;$k\Include\$v\um"; $env:LIB="$vc\lib\x64;$k\Lib\$v\ucrt\x64;$k\Lib\$v\um\x64"; $env:TEMP='F:\DevTools\tmp'; $env:TMP=$env:TEMP; $src="$raiz\Source\CheesyDoesIt"
& "$vc\bin\Hostx64\x64\cl.exe" /nologo /utf-8 /std:c++20 /O2 /fp:precise /EHsc /W3 "/I$src" "/Fo$o\" "/Fe$o\partidas.exe" "$PSScriptRoot\partidas.cpp" "$src\RCCore\RCSim.cpp" "$src\RCCore\RCDuel.cpp" "$src\RCCore\RCBump.cpp" "$src\RCCore\RCDuelBot.cpp" | Where-Object {$_ -match 'error|warning'}
if($LASTEXITCODE){exit 1}; & "$o\partidas.exe" "$o\madrid.txt" $Partidas