# Paquete Shipping en F:\CheesyDoesIt\PaqueteFinal (unos minutos). Registro en Saved\Logs\paquete.log
$j=Split-Path $PSScriptRoot; & "$PSScriptRoot\un_unreal.ps1"; if($LASTEXITCODE){exit 1}
$env:TEMP='F:\DevTools\tmp'; $env:TMP=$env:TEMP; Set-Item 'env:UE-LocalDataCachePath' 'F:\DevTools\UE_DDC'; Set-Item 'env:UE-ZenDataPath' 'F:\DevTools\UE_Zen'
$w=[Diagnostics.Stopwatch]::StartNew()
& F:\UE_5.9\Engine\Build\BatchFiles\RunUAT.bat BuildCookRun "-project=$j\CheesyDoesIt.uproject" -noP4 -platform=Win64 -clientconfig=Shipping -build -cook -stage -pak -archive -archivedirectory=F:\CheesyDoesIt\PaqueteFinal -nodebuginfo -utf8output -unattended > "$j\Saved\Logs\paquete.log"
"salida $LASTEXITCODE, $([int]$w.Elapsed.TotalSeconds) s"
Select-String "$j\Saved\Logs\paquete.log" -Pattern 'BUILD SUCCESSFUL|BUILD FAILED|error C|Error:|Failure' | Select-Object -First 15 | ForEach-Object Line
$x=Get-ChildItem F:\CheesyDoesIt\PaqueteFinal -Recurse -File; "$([int](($x|Measure-Object Length -Sum).Sum/1MB)) MB, $($x.Count) archivos"