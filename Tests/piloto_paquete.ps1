# Recorre el paquete de pruebas (empaquetar.ps1 -Pruebas) con el piloto. Resultados en Saved\Pruebas\<Salida>\resumen.txt
# Ej.: piloto_paquete.ps1 paquete_paris '-RCScript=F:/.../carpeta' ; piloto_paquete.ps1 paquete_duelo '-RCDuel=4','-RCDuelShots=10/30'
param([string]$Salida,[string[]]$Extra,[int]$Segundos=420,[string]$Exe='',[int]$Ancho=1920,[int]$Alto=1080)
$j=Split-Path $PSScriptRoot; if(-not $Exe){$Exe="$j\Saved\PaquetePruebas\Windows\CheesyDoesIt.exe"}
& "$PSScriptRoot\un_unreal.ps1"; if($LASTEXITCODE){exit 1}
$o="$j\Saved\Pruebas\$Salida"; if(Test-Path $o){Move-Item $o "$o`_$(Get-Date -Format yyyyMMdd_HHmmss)"}; New-Item -ItemType Directory $o | Out-Null; $u=$o.Replace('\','/')
$w=[Diagnostics.Stopwatch]::StartNew(); $p=Start-Process $Exe -PassThru -ArgumentList (@('-windowed',"-ResX=$Ancho","-ResY=$Alto",'-ForceRes','-nosplash',"-RCScriptOut=$u","-RCCaptureDir=$u",'-ExecCmds="r.VSync 0,t.MaxFPS 0"')+$Extra)
$hijo=$null; try{ while(-not $p.HasExited -and $w.Elapsed.TotalSeconds -lt $Segundos){ Start-Sleep 1; if(-not $hijo){$hijo=Get-Process 'CheesyDoesIt-Win64-Shipping' -ErrorAction SilentlyContinue | Where-Object {$_.StartTime -ge $p.StartTime} | Select-Object -First 1} }; if(-not $p.HasExited){'no termino a tiempo'} }
finally{ foreach($q in @($hijo,$p)){ if($q -and -not $q.HasExited){Stop-Process -Id $q.Id -Force -ErrorAction SilentlyContinue} } }
"$([int]$w.Elapsed.TotalSeconds) s, salida $($p.ExitCode)"; Get-Content "$o\resumen.txt" -Encoding utf8 -ErrorAction SilentlyContinue; Get-ChildItem $o -Filter *.png | ForEach-Object Name