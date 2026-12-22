# Graba el audio del juego en varias partidas, una tras otra y sin ventana, y lo mide. Salida en -Out (por defecto Saved\Audio)
param([string]$Out='', [string[]]$Solo=@(), [string]$Exe='F:\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe', [string]$Python='python')
$J=Split-Path $PSScriptRoot; if(-not $Out){$Out="$J\Saved\Audio"}; New-Item -ItemType Directory -Force $Out | Out-Null
$env:TEMP='F:\DevTools\tmp'; $env:TMP=$env:TEMP
[Environment]::SetEnvironmentVariable('UE-LocalDataCachePath','F:\DevTools\UE_DDC','Process'); [Environment]::SetEnvironmentVariable('UE-ZenDataPath','F:\DevTools\UE_Zen','Process')
$g="$J\Tests\guiones"; $a="$J\Tests\guiones_audio"
$pruebas=[ordered]@{
 partida=@("$g\5_ruta_queso.txt")
 musica=@("$a\quieto_largo.txt",'-RCVol=1/1/0')
 rueda=@("$a\quieto_corto.txt",'-RCVol=1/0/1','-RCRollMax')
 efectos=@("$a\efectos",'-RCVol=1/0/1')
 pausa=@("$a\quieto_medio.txt",'-RCVol=1/1/1','-RCPauseAt=4')
}
foreach($n in $pruebas.Keys){ if($Solo.Count -and $n -notin $Solo){continue}
 $x=$pruebas[$n]; $arg=@(); if($Exe -like '*UnrealEditor*'){$arg+="$J\CheesyDoesIt.uproject",'-game'}
 $arg+=if($n -eq 'pausa'){'-windowed','-ResX=640','-ResY=360'}else{'-nullrhi','-unattended'} # el botón de la pausa necesita ventana y foco
 $arg+='-nosplash',"-RCScript=$($x[0].Replace('\','/'))","-RCScriptOut=$("$Out\$n".Replace('\','/'))","-RCAudioOut=$("$Out\$n.wav".Replace('\','/'))",'-ini:Engine:[Audio]:UnfocusedVolumeMultiplier=1.0',"-abslog=$Out\$n.log"
 if($x.Count -gt 1){$arg+=$x[1..($x.Count-1)]}
 & "$PSScriptRoot\un_unreal.ps1"; if($LASTEXITCODE){exit 1}
 $p=Start-Process $Exe -PassThru -ArgumentList $arg
 try{ if(-not $p.WaitForExit(120000)){"$n NO TERMINO"} } finally{ if(-not $p.HasExited){Stop-Process -Id $p.Id -Force} } }
$hechas=@($pruebas.Keys | Where-Object {-not $Solo.Count -or $_ -in $Solo})
$q=foreach($n in $hechas){ $m=@("$PSScriptRoot\medir_audio.py","$Out\$n.wav"); if($n -eq 'musica'){$m+='--bucle',"$J\SourceAssets\Audio\S_Musica.wav",'0.38'}
 Start-Process $Python -PassThru -NoNewWindow -ArgumentList $m -RedirectStandardOutput "$Out\$n.medida" }
$q | Wait-Process -Timeout 120; foreach($n in $hechas){Get-Content "$Out\$n.medida"}
