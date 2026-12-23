# Mide París a 1920x1080 con pantalla dividida (1 a 4 vistas): fps y memoria de video. Es solo una medición. Ej.: vistas.ps1 1,2,3,4
param([int[]]$Vistas=@(1,2,3,4))
foreach($v in $Vistas){
  $m=Start-Job { $max=0;$tot=0;$ram=0;$lib=1e9
    while($true){ $p=Get-Process UnrealEditor -ErrorAction SilentlyContinue | Select-Object -First 1
      if($p){ $x=(Get-CimInstance Win32_PerfFormattedData_GPUPerformanceCounters_GPUProcessMemory | Where-Object Name -like "pid_$($p.Id)_*" | Measure-Object DedicatedUsage -Sum).Sum/1MB; if($x -gt $max){$max=$x}
        $t=[int](& nvidia-smi --query-gpu=memory.used --format=csv,noheader,nounits); if($t -gt $tot){$tot=$t}; $r=$p.WorkingSet64/1MB; if($r -gt $ram){$ram=$r}; $l=(Get-CimInstance Win32_OperatingSystem).FreePhysicalMemory/1KB; if($l -lt $lib){$lib=$l}; "$([int]$max) $tot $([int]$ram) $([int]$lib)" }
      Start-Sleep 3 } }
  $r=& "$PSScriptRoot\motor.ps1" "$PSScriptRoot\guiones_vistas\paris_compartido.txt" "vistas_$v" -Segundos 130 -Extra "-RCVistas=$v",'-RCNoUi',"-RCVistasGuion=$("$PSScriptRoot\guiones_vistas\paris_atajo_compartido.txt".Replace('\','/'))"
  $u=Receive-Job $m | Select-Object -Last 1; Stop-Job $m; Remove-Job $m -Force; $a="$u".Split(' ')
  "$v vistas | $(($r|Select-String 'fps=').Line -replace '.*?\[Guion\] ','' | Select-Object -First 1) | memoria de video: juego $($a[0]) MB, toda la tarjeta $($a[1]) MB | RAM: juego $($a[2]) MB, libre $($a[3]) MB"; $r | Select-String 'vigilancia' | ForEach-Object { "   $($_.Line -replace '.*vigilancia ','')" }
}