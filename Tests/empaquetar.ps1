# Paquete Shipping en F:\CheesyDoesIt\PaqueteFinal (unos minutos). Registro en Saved\Logs\paquete.log
# -Pruebas: mismo Shipping pero con el piloto de guiones, en Saved\PaquetePruebas. No es para entregar.
# -Destino: otra carpeta para el paquete final, para no pisar el que ya hay
param([switch]$Pruebas,[string]$Destino='F:\CheesyDoesIt\PaqueteFinal')
$j=Split-Path $PSScriptRoot; $d=if($Pruebas){"$j\Saved\PaquetePruebas"}else{$Destino}; [string[]]$mas=if($Pruebas){@('-ubtargs=-ProjectDefine:RC_PAQUETE_PRUEBAS=1')}else{@()}; & "$PSScriptRoot\un_unreal.ps1"; if($LASTEXITCODE){exit 1}
$env:TEMP='F:\DevTools\tmp'; $env:TMP=$env:TEMP; Set-Item 'env:UE-LocalDataCachePath' 'F:\DevTools\UE_DDC'; Set-Item 'env:UE-ZenDataPath' 'F:\DevTools\UE_Zen'
$w=[Diagnostics.Stopwatch]::StartNew()
& F:\UE_5.9\Engine\Build\BatchFiles\RunUAT.bat BuildCookRun "-project=$j\CheesyDoesIt.uproject" -noP4 -platform=Win64 -clientconfig=Shipping -build -cook -stage -pak -archive "-archivedirectory=$d" @mas "-AdditionalCookerOptions=-notraceserver" -nodebuginfo -utf8output -unattended > "$j\Saved\Logs\paquete.log"
"salida $LASTEXITCODE, $([int]$w.Elapsed.TotalSeconds) s"
Select-String "$j\Saved\Logs\paquete.log" -Pattern 'BUILD SUCCESSFUL|BUILD FAILED|error C|Error:|Failure' | Select-Object -First 15 | ForEach-Object Line
$x=Get-ChildItem $d -Recurse -File; "$([int](($x|Measure-Object Length -Sum).Sum/1MB)) MB, $($x.Count) archivos"