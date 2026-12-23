# Abre el editor una sola vez para varios guiones de Python. Ej.: editor.ps1 import_assets,create_vals_materials,import_audio
param([string[]]$Guiones,[string]$Log='editor',[int]$Segundos=540)
$j=Split-Path $PSScriptRoot; & "$PSScriptRoot\un_unreal.ps1"; if($LASTEXITCODE){exit 1}
$env:TEMP='F:\DevTools\tmp'; $env:TMP=$env:TEMP; Set-Item 'env:UE-LocalDataCachePath' 'F:\DevTools\UE_DDC'; Set-Item 'env:UE-ZenDataPath' 'F:\DevTools\UE_Zen'
$todo="$env:TEMP\editor_todo.py"; $l="import runpy, traceback, unreal`n"
foreach($g in $Guiones){$r="$j\Content\Python\$g.py".Replace('\','/'); $l+="try:`n    runpy.run_path(r'$r', run_name='__main__')`n    unreal.log('[RC] listo $g')`nexcept BaseException:`n    unreal.log_error('[RC] FALLA ${g}: ' + traceback.format_exc())`n"}
[IO.File]::WriteAllText($todo,$l,(New-Object Text.UTF8Encoding $false)); $w=[Diagnostics.Stopwatch]::StartNew()
$p=Start-Process F:\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe -PassThru -WindowStyle Hidden -ArgumentList "$j\CheesyDoesIt.uproject","-ExecutePythonScript=$todo",'-unattended','-nosplash','-notraceserver',"-abslog=$j\Saved\Logs\$Log.log"
try{ if(-not $p.WaitForExit($Segundos*1000)){'no termino a tiempo'} }finally{ if(-not $p.HasExited){Stop-Process -Id $p.Id -Force} }
Select-String "$j\Saved\Logs\$Log.log" -Pattern '\[RC\]|LogPython: (Error|Warning)|Failed to compile|LogInterchange.*(Error|Warning)' | % {$_.Line -replace '^\[[^\]]*\]\[[^\]]*\]',''} | select -Unique -First 60
"$([int]$w.Elapsed.TotalSeconds) s"
