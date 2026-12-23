# Compila simular.cpp y corre todos los guiones de Tests\guiones fuera del motor. Salida en Saved\Guiones\fuera
param([string]$Filtro='*')
$raiz=Split-Path $PSScriptRoot; $o="$raiz\Saved\Guiones"; New-Item -ItemType Directory -Force "$o\fuera","$o\obj" | Out-Null
$inv=[Globalization.CultureInfo]::InvariantCulture; function N($x){ ([double]$x).ToString('R',$inv) }
foreach($id in 'nubes','cocina','paris','cielo1','cielo2','cielo3','relojero','cueva','puerto','japon','china','abuela'){ $J=Get-Content "$raiz\Content\Data\$id.json" -Raw | ConvertFrom-Json; $s=$J.start; $g=$J.goal
 $l=@("floor $(N $J.floor) $(N $J.drop)","start $(N $s.x) $(N $s.y) $(N $s.z) $(N $s.yaw)","goal $(N $g.x) $(N $g.y) $(N $g.z) $(N $g.r)")
 $l+=foreach($c in $J.cols){ switch($c.t){ 'b'{"box $(N $c.x0) $(N $c.x1) $(N $c.z0) $(N $c.z1) $(N $c.y0) $(N $c.y1) $(N $c.bot) $([int]$c.lost) $($c.mover)"} 'c'{"cyl $(N $c.cx) $(N $c.cz) $(N $c.r) $(N $c.y0) $(N $c.y1) $(N $c.bot) $([int]$c.lost) $($c.mover)"} 's'{"sph $(N $c.cx) $(N $c.cy) $(N $c.cz) $(N $c.r) $($c.mover)"} } }
 $l+=foreach($m in $J.movers){ switch($m.kind){ 'slide'{"slide $('xyz'.IndexOf($m.axis)) $(N $m.amp) $(N $m.w)"} 'pendulum'{"pend $(N $m.x) $(N $m.y) $(N $m.z) $(N $m.L) $(N $m.amp) $(N $m.w) $(N $m.ph)"} 'pulley'{"pulley $(N $m.range) $(N $m.vmax) $(N $m.acc) $(N $m.wait) $([int]$m.sack)"} 'sink'{"sink $(N $m.amp) $(N $m.ph) $(N $m.beat) $(N $m.cycle) $(N $m.down) $(N $m.ramp)"} 'bellows'{"bellows $(N $m.amp) $(N $m.ph) $(N $m.beat) $(N $m.open) $(N $m.hold) $(N $m.shut)"} 'glide'{"glide $(N $m.x) $(N $m.y) $(N $m.z) $(N $m.ph) $(N $m.beat) $(N $m.cycle) $(N $m.start) $(N $m.open) $(N $m.hold) $(N $m.shut) $([int]$m.back)"} 'sway'{"sway $(N $m.x) $(N $m.y) $(N $m.z) $(N $m.ph) $(N $m.beat) $(N $m.cycle) $(N $m.lag)"} 'pulleyMate'{'mate'} 'balloon'{"balloon $(N $m.range) $(N $m.vmax) $(N $m.acc) $(N $m.wait)"} default{throw "pieza desconocida: $($m.kind)"} } }
 $l+=foreach($c in $J.checks){"check $(N $c.x) $(N $c.y) $(N $c.z) $(N $c.yaw) $(N $c.r)"}; $l+=foreach($b in $J.bits){"bit $(N $b.x) $(N $b.y) $(N $b.z)"}
 $l | Out-File "$o\obj\$id.txt" -Encoding ascii }
$vc=(Get-Item 'F:\DevTools\BuildTools\VC\Tools\MSVC\14.50*' | Select-Object -Last 1).FullName; $k='F:\Windows Kits\10'; $v=(Get-ChildItem "$k\Include" | Select-Object -Last 1).Name
$env:INCLUDE="$vc\include;$k\Include\$v\ucrt;$k\Include\$v\shared;$k\Include\$v\um"; $env:LIB="$vc\lib\x64;$k\Lib\$v\ucrt\x64;$k\Lib\$v\um\x64"
$env:TEMP='F:\DevTools\tmp'; $env:TMP=$env:TEMP; $src="$raiz\Source\CheesyDoesIt"
& "$vc\bin\Hostx64\x64\cl.exe" /nologo /utf-8 /std:c++20 /O2 /fp:precise /EHsc /W3 "/I$src" "/Fo$o\obj\" "/Fe$o\obj\simular.exe" "$PSScriptRoot\simular.cpp" "$src\RCCore\RCSim.cpp" "$src\RCCore\RCScript.cpp" | Where-Object {$_ -match 'error|warning'}
if($LASTEXITCODE){exit 1}
& "$o\obj\simular.exe" "$o\obj" "$o\fuera" (Get-ChildItem "$PSScriptRoot\guiones\$Filtro.txt").FullName