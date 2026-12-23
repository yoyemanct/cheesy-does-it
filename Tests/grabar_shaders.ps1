# Graba la lista de shaders (PSO) jugando todos los lugares en el paquete de pruebas y la deja en Build\Windows\PipelineCaches.
# El siguiente empaquetado la incluye y el juego los prepara al arrancar, así no aparecen tirones la primera vez que se ve algo.
# Repetir cuando entren niveles o materiales nuevos. -SinEmpaquetar usa el paquete de pruebas que ya haya.
# -Carpeta convierte otra vez una grabación de Saved\PSO sin jugar.
param([switch]$SinEmpaquetar,[string]$Carpeta='')
$j=Split-Path $PSScriptRoot; $lib='CheesyDoesIt_PCD3D_SM6'; $sello=Get-Date
if($Carpeta){$x=$Carpeta}else{
if(-not $SinEmpaquetar){ & "$PSScriptRoot\empaquetar.ps1" -Pruebas; if(-not (Select-String "$j\Saved\Logs\paquete.log" -Pattern 'BUILD SUCCESSFUL')){exit 1} }
$log=@('-logpso'); $f={param($x) $x.Replace('\','/')}
$ver={param($n,$m) & "$PSScriptRoot\piloto_paquete.ps1" $n ($log+$m) -Segundos 400}
& $ver 'pso_rutas' @("-RCScript=$(& $f "$PSScriptRoot\guiones_shaders")")
& $ver 'pso_plaza' @('-RCDuel=4','-RCDuelGames=1')
& $ver 'pso_menu' @("-RCUi=$(& $f "$PSScriptRoot\guiones_interfaz\recorrido.txt")")
& $ver 'pso_meta' @("-RCUi=$(& $f "$PSScriptRoot\guiones_interfaz\festejo.txt")")
# lo grabado queda en la carpeta de guardado del juego
$rec=Get-ChildItem "$env:LOCALAPPDATA\CheesyDoesIt\Saved\CollectedPSOs","$j\Saved\PaquetePruebas\Windows\CheesyDoesIt\Saved\CollectedPSOs" -Filter *.rec.upipelinecache -ErrorAction SilentlyContinue | Where-Object {$_.LastWriteTime -gt $sello}
"grabaciones: $(@($rec).Count)"; if(-not $rec){exit 1}
$o="$j\Saved\PSO"; New-Item -ItemType Directory -Force $o | Out-Null; $x="$o\$(Get-Date -Format yyyyMMdd_HHmmss)"; New-Item -ItemType Directory $x | Out-Null; $rec | Copy-Item -Destination $x
}
$shk=Get-ChildItem "$j\Saved\Cooked\Windows" -Recurse -Filter 'ShaderStableInfo-*-PCD3D_SM6.shk'; $shk | ForEach-Object {"claves: $($_.Name) $($_.Length)"; Copy-Item $_.FullName $x}
$sal="$j\Build\Windows\PipelineCaches"; New-Item -ItemType Directory -Force $sal | Out-Null
& "$PSScriptRoot\un_unreal.ps1"; if($LASTEXITCODE){exit 1}
$env:TEMP='F:\DevTools\tmp'; $env:TMP=$env:TEMP; Set-Item 'env:UE-LocalDataCachePath' 'F:\DevTools\UE_DDC'; Set-Item 'env:UE-ZenDataPath' 'F:\DevTools\UE_Zen'
$p=Start-Process F:\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe -PassThru -WindowStyle Hidden -ArgumentList "$j\CheesyDoesIt.uproject",'-run=ShaderPipelineCacheTools','expand',"$x\*.rec.upipelinecache","$x\*.shk","$x\$lib.spc",'-unattended','-nullrhi',"-abslog=$j\Saved\Logs\pso_expand.log"
if(-not $p.WaitForExit(300000)){Stop-Process -Id $p.Id -Force; 'corte'; exit 1}
Select-String "$j\Saved\Logs\pso_expand.log" -Pattern 'LogShaderPipelineCacheTools' | ForEach-Object {$_.Line -replace '^\[[^\]]*\]\[[^\]]*\]',''} | Select-Object -Last 14
if(Test-Path "$x\$lib.spc"){ Copy-Item "$x\$lib.spc" $sal -Force; "lista: $((Get-Item "$sal\$lib.spc").Length) bytes" }else{'no salió la lista'; exit 1}
