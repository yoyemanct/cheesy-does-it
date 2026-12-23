# Corre guiones en el motor sin abrir el editor. Ej.: motor.ps1 Tests\guiones_fotos fotos -Ancho 1920 -Alto 1080 ; motor.ps1 <carpeta> fisica -SinImagen
param([string]$Guion='',[string]$Salida='motor',[int]$Ancho=1920,[int]$Alto=1080,[switch]$SinImagen,[string[]]$Extra=@(),[int]$Segundos=240)
$j=Split-Path $PSScriptRoot; & "$PSScriptRoot\un_unreal.ps1"; if($LASTEXITCODE){exit 1}
$env:TEMP='F:\DevTools\tmp'; $env:TMP=$env:TEMP; Set-Item 'env:UE-LocalDataCachePath' 'F:\DevTools\UE_DDC'; Set-Item 'env:UE-ZenDataPath' 'F:\DevTools\UE_Zen'
$f={param($x) $x.Replace('\','/')}; $o="$j\Saved\Pruebas\$Salida"; New-Item -ItemType Directory -Force $o | Out-Null; $log="$j\Saved\Logs\$Salida.log"
$a=@("$j\CheesyDoesIt.uproject",'-game','-nosplash','-notraceserver',"-abslog=$log","-RCScriptOut=$(& $f $o)","-RCCaptureDir=$(& $f $o)")
if($Guion){$a+="-RCScript=$(& $f (Resolve-Path $Guion).Path)"}
if($SinImagen){$a+='-nullrhi','-unattended','-nosound'}else{$a+='-windowed',"-ResX=$Ancho","-ResY=$Alto",'-ForceRes','-ExecCmds="r.VSync 0,t.MaxFPS 0,DisableAllScreenMessages"'}
$w=[Diagnostics.Stopwatch]::StartNew(); $p=Start-Process F:\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe -PassThru -ArgumentList ($a+$Extra)
try{ if(-not $p.WaitForExit($Segundos*1000)){'no termino a tiempo'} }finally{ if(-not $p.HasExited){Stop-Process -Id $p.Id -Force} }
Select-String $log -Pattern '\[Guion\]|\[Captura\]|LogCheesyDoesIt: (Warning|Error)|Fatal|Failed to compile' | ForEach-Object {$_.Line -replace '^\[[^\]]*\]\[[^\]]*\]',''} | Select-Object -Unique -First 60
"$([int]$w.Elapsed.TotalSeconds) s"