# Abre el juego empaquetado en ventana, pulsa donde se le diga y fotografía la ventana. Shipping no acepta guiones.
# -Clics 'x,y' medidos sobre una pantalla de 1280x720; -Mantener: tecla que deja apretada 3 s antes de la foto final. -Escape: pulsa Escape después y fotografía. Si el paquete no tenía partida guardada, quita la que cree la prueba.
param([string]$Salida='paquete',[string[]]$Clics=@(),[string]$Mantener='W',[int]$Espera=12,[switch]$Escape,[string]$Exe='F:\CheesyDoesIt\PaqueteFinal\Windows\CheesyDoesIt.exe')
& "$PSScriptRoot\un_unreal.ps1"; if($LASTEXITCODE){exit 1}
Add-Type -AssemblyName System.Drawing
Add-Type @"
using System; using System.Runtime.InteropServices;
public static class W {
 [StructLayout(LayoutKind.Sequential)] public struct R { public int L,T,Rr,B; } [StructLayout(LayoutKind.Sequential)] public struct P { public int X,Y; }
 [DllImport("user32.dll")] public static extern bool SetProcessDPIAware(); [DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr h, out R r);
 [DllImport("user32.dll")] public static extern bool ClientToScreen(IntPtr h, ref P p); [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
 [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow(); [DllImport("user32.dll")] public static extern bool SetWindowPos(IntPtr h, IntPtr a, int x, int y, int w, int t, uint f);
 [DllImport("user32.dll")] public static extern bool SetCursorPos(int x,int y); [DllImport("user32.dll")] public static extern void mouse_event(uint f,int x,int y,uint d,UIntPtr e);
 [DllImport("user32.dll")] public static extern void keybd_event(byte k, byte s, uint f, UIntPtr e); [DllImport("user32.dll")] public static extern uint MapVirtualKey(uint c, uint t); }
"@
[W]::SetProcessDPIAware()|Out-Null; $o="$(Split-Path $PSScriptRoot)\Saved\Pruebas\$Salida"; New-Item -ItemType Directory -Force $o|Out-Null
$sav="$env:LOCALAPPDATA\CheesyDoesIt\Saved\SaveGames\CheesyDoesIt.sav"; $habia=Test-Path $sav; if($habia){Copy-Item $sav "$o\partida_antes.sav" -Force}
$antes=@(Get-Process CheesyDoesIt* -ErrorAction SilentlyContinue).Id; $l=Start-Process $Exe -PassThru -ArgumentList '-windowed','-ResX=1280','-ResY=720'; $g=$null
function Save-Window($n){ $r=New-Object W+R; $p=New-Object W+P; [W]::GetClientRect($h,[ref]$r)|Out-Null; [W]::ClientToScreen($h,[ref]$p)|Out-Null; $im=New-Object Drawing.Bitmap $r.Rr,$r.B; $x=[Drawing.Graphics]::FromImage($im); $x.CopyFromScreen($p.X,$p.Y,0,0,$im.Size); $im.Save("$o\$n.png"); $x.Dispose(); $im.Dispose(); "$n $($r.Rr)x$($r.B) memoria $([int]((Get-Process -Id $g.Id).WorkingSet64/1MB)) MB" }
try{
 $w=[Diagnostics.Stopwatch]::StartNew(); while($w.Elapsed.TotalSeconds -lt 40 -and -not $g){ Start-Sleep -Milliseconds 300; $g=Get-Process CheesyDoesIt* -ErrorAction SilentlyContinue|Where-Object{$_.MainWindowHandle -ne 0 -and $_.Id -notin $antes}|Select-Object -First 1 }
 if(-not $g){'no abrio ventana'; exit 1}; Start-Sleep $Espera; $g=Get-Process -Id $g.Id; $h=$g.MainWindowHandle; [W]::SetWindowPos($h,[IntPtr](-1),0,0,0,0,0x43)|Out-Null; [W]::SetForegroundWindow($h)|Out-Null; Save-Window '0_menu'; $n=0
 foreach($c in $Clics){ if([W]::GetForegroundWindow() -ne $h){[W]::SetForegroundWindow($h)|Out-Null; Start-Sleep -Milliseconds 300}; if([W]::GetForegroundWindow() -ne $h){'la ventana no esta delante: no pulso nada'; break}
  $p=New-Object W+P; [W]::ClientToScreen($h,[ref]$p)|Out-Null; $r=New-Object W+R; [W]::GetClientRect($h,[ref]$r)|Out-Null; $e=$r.B/720; $q=$c.Split(','); [W]::SetCursorPos($p.X+[int]($e*$q[0]),$p.Y+[int]($e*$q[1]))|Out-Null; Start-Sleep -Milliseconds 250; [W]::mouse_event(2,0,0,0,[UIntPtr]::Zero); Start-Sleep -Milliseconds 80; [W]::mouse_event(4,0,0,0,[UIntPtr]::Zero); Start-Sleep 4; $n++; Save-Window "$n`_clic" }
 if($Mantener -and [W]::GetForegroundWindow() -eq $h){ $k=[byte][char]$Mantener; $s=[byte][W]::MapVirtualKey($k,0); [W]::keybd_event($k,$s,0,[UIntPtr]::Zero); Start-Sleep 3; Save-Window 'final'; [W]::keybd_event($k,$s,2,[UIntPtr]::Zero) }
 if($Escape -and [W]::GetForegroundWindow() -eq $h){ $s=[byte][W]::MapVirtualKey(27,0); [W]::keybd_event(27,$s,0,[UIntPtr]::Zero); Start-Sleep -Milliseconds 120; [W]::keybd_event(27,$s,2,[UIntPtr]::Zero); Start-Sleep 1; Save-Window 'pausa' }
 "sigue abierto: $(-not $g.HasExited)"
}finally{ foreach($q in @($g,$l)){ if($q -and -not $q.HasExited){ Stop-Process -Id $q.Id -Force; $q.WaitForExit(8000)|Out-Null } }
 if($habia){Copy-Item "$o\partida_antes.sav" $sav -Force}elseif(Test-Path $sav){Remove-Item $sav}; "partida guardada que habia antes: $habia" }