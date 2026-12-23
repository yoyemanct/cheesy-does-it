# Regla del autor: un solo Unreal a la vez. Sale con 1 si ya hay un editor o un juego abierto
$p=@(Get-CimInstance Win32_Process | Where-Object {$_.Name -match '^(UnrealEditor|CheesyDoesIt)'})
if($p.Count){ 'Ya hay un Unreal abierto; no arranco otro:'; $p | ForEach-Object {"$($_.ProcessId) $($_.Name) $($_.CreationDate) $($_.CommandLine)"}; exit 1 }
exit 0
