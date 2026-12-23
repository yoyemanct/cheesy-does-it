# Mide desde fuera el juego empaquetado (Shipping no deja registro): segundos hasta el menu, tirones y puertos abiertos.
# Mira la ventana unas 40 veces por segundo; un tiron es el rato mas largo sin que cambie la imagen, que siempre tiene algo en movimiento.
param([string]$Exe='F:\CheesyDoesIt\PaqueteFinal\Windows\CheesyDoesIt.exe',[int]$Veces=2,[string[]]$Extra=@(),[string]$Foto='')
Add-Type -AssemblyName System.Drawing,System.Windows.Forms
Add-Type @'
using System; using System.Runtime.InteropServices;
public static class V {
 [StructLayout(LayoutKind.Sequential)] public struct R { public int L,T,Rr,B; }
 [StructLayout(LayoutKind.Sequential)] public struct P { public int X,Y; }
 [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
 [DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr h, out R r);
 [DllImport("user32.dll")] public static extern bool ClientToScreen(IntPtr h, ref P p);
 [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
 [DllImport("user32.dll")] public static extern bool SetWindowPos(IntPtr h, IntPtr a, int x, int y, int w, int t, uint f);
}
'@
[V]::SetProcessDPIAware() | Out-Null
$chico=New-Object Drawing.Bitmap 64,36,([Drawing.Imaging.PixelFormat]::Format24bppRgb)
function Read-Window($h,$bmp){ $r=New-Object V+R; $p=New-Object V+P; [V]::GetClientRect($h,[ref]$r)|Out-Null; [V]::ClientToScreen($h,[ref]$p)|Out-Null; if($r.Rr -lt 100){return $null}
 # franja con el raton y el fondo, sin reducir: 200x120 en el centro de la parte derecha
 $g=[Drawing.Graphics]::FromImage($bmp); $g.CopyFromScreen($p.X+[int]($r.Rr*.62),$p.Y+[int]($r.B*.18),0,0,$bmp.Size); $g.Dispose()
 $q=New-Object Drawing.Bitmap 1,1; $g=[Drawing.Graphics]::FromImage($q); $g.CopyFromScreen($p.X+[int]($r.Rr*.01),$p.Y+[int]($r.B*.5),0,0,$q.Size); $g.Dispose(); $c=$q.GetPixel(0,0); $q.Dispose()
 $d=$bmp.LockBits((New-Object Drawing.Rectangle 0,0,$bmp.Width,$bmp.Height),'ReadOnly','Format24bppRgb'); $b=New-Object byte[] ($d.Stride*$bmp.Height); [Runtime.InteropServices.Marshal]::Copy($d.Scan0,$b,0,$b.Length); $bmp.UnlockBits($d)
 @{Rojo=($c.R -gt 130 -and $c.G -lt 70 -and $c.B -lt 70); Huella=[BitConverter]::ToString([Security.Cryptography.MD5]::Create().ComputeHash($b))} }
for($v=1;$v -le $Veces;$v++){
 & "$PSScriptRoot\un_unreal.ps1"; if($LASTEXITCODE){exit 1}
 $antes=@(Get-Process CheesyDoesIt* -ErrorAction SilentlyContinue).Id
 $w=[Diagnostics.Stopwatch]::StartNew(); $lanz=Start-Process $Exe -PassThru -ArgumentList (@('-windowed','-ResX=1600','-ResY=900')+$Extra); $juego=$null; $ventana=$menu=0; $bmp=New-Object Drawing.Bitmap 200,120,([Drawing.Imaging.PixelFormat]::Format24bppRgb)
 try{
  while($w.Elapsed.TotalSeconds -lt 60 -and -not $menu){
   $juego=Get-Process CheesyDoesIt* -ErrorAction SilentlyContinue | Where-Object {$_.MainWindowHandle -ne 0 -and $_.Id -notin $antes} | Select-Object -First 1
   if($juego){ $h=$juego.MainWindowHandle; if(-not $ventana){$ventana=$w.Elapsed.TotalSeconds; [V]::SetWindowPos($h,[IntPtr](-1),0,0,0,0,0x43)|Out-Null}; $m=Read-Window $h $bmp; if($m -and $m.Rojo){$menu=$w.Elapsed.TotalSeconds} }
   Start-Sleep -Milliseconds 20 }
  if(-not $menu){"vez ${v}: no aparecio el menu en 60 s"; continue}
  $res=@{}; foreach($fase in 'menu','jugar'){
   if($fase -eq 'jugar'){ [V]::SetForegroundWindow($h)|Out-Null; Start-Sleep -Milliseconds 200; [Windows.Forms.SendKeys]::SendWait('{ENTER}') }
   $ini=$w.Elapsed.TotalSeconds; $ult=$ini; $hu=''; $peor=0.0; $n=0; $cam=0
   while($w.Elapsed.TotalSeconds -lt $ini+8){ $m=Read-Window $h $bmp; $ah=$w.Elapsed.TotalSeconds; $n++; if($m.Huella -ne $hu){ if($hu){$peor=[Math]::Max($peor,$ah-$ult)}; $hu=$m.Huella; $ult=$ah; $cam++ }; Start-Sleep -Milliseconds 5 }
   $peor=[Math]::Max($peor,$w.Elapsed.TotalSeconds-$ult); $res[$fase]="tiron peor $([int]($peor*1000)) ms ($cam cambios en $n miradas, menu rojo=$($m.Rojo))" }
  if($Foto){ $r=New-Object V+R; $p=New-Object V+P; [V]::GetClientRect($h,[ref]$r)|Out-Null; [V]::ClientToScreen($h,[ref]$p)|Out-Null; $im=New-Object Drawing.Bitmap $r.Rr,$r.B; $g=[Drawing.Graphics]::FromImage($im); $g.CopyFromScreen($p.X,$p.Y,0,0,$im.Size); $im.Save("$Foto$v.png"); $g.Dispose(); $im.Dispose() }
  $ids=@($juego.Id,$lanz.Id); $tcp=@(Get-NetTCPConnection -State Listen -ErrorAction SilentlyContinue | Where-Object {$_.OwningProcess -in $ids}); $udp=@(Get-NetUDPEndpoint -ErrorAction SilentlyContinue | Where-Object {$_.OwningProcess -in $ids}); $p85=@(Get-NetTCPConnection -LocalPort 1985 -State Listen -ErrorAction SilentlyContinue)
  "vez ${v}: ventana {0:n1} s, menu {1:n1} s" -f $ventana,$menu; "  menu: $($res.menu)"; "  jugar: $($res.jugar)"; "  puertos: TCP del juego $($tcp.Count) [$($tcp.LocalPort -join ',')], UDP $($udp.Count) [$($udp.LocalPort -join ',')]; 1985 abierto por alguien: $($p85.Count)"
 } finally { foreach($q in @($juego,$lanz)){ if($q -and -not $q.HasExited){ Stop-Process -Id $q.Id -Force -ErrorAction SilentlyContinue; $q.WaitForExit(8000)|Out-Null } } }
}
