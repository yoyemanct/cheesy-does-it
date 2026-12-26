param($Archivo,$Nivel=2,$Id='paris')
$j='F:\CheesyDoesIt\Juego'; $f=$j.Replace('\','/'); & "$j\Tests\un_unreal.ps1"; if($LASTEXITCODE){exit 1}
$p=Start-Process F:\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe -PassThru -ArgumentList "$j\CheesyDoesIt.uproject",'-game','-windowed','-ResX=1600','-ResY=900','-nosplash',"-RCLightSweep=$f/Saved/Pruebas/$Archivo.txt","-RCLevel=$Nivel","-RCCaptureDir=$f/Saved/Pruebas/$Archivo","-abslog=$j\Saved\Logs\$Archivo.log",'-ExecCmds="r.VSync 0,t.MaxFPS 0"'
try{if(-not $p.WaitForExit(120000)){'no termino'}}finally{if(-not $p.HasExited){Stop-Process -Id $p.Id -Force}}
Select-String "$j\Saved\Logs\$Archivo.log" -Pattern '\[Captura\]' | ForEach-Object {$_.Line -replace '^.*\[Captura\] ','' -replace ' cuadros.*',''}
Add-Type -AssemblyName System.Drawing; $n=Get-Content "$j\Saved\Pruebas\$Archivo.txt" | ForEach-Object {$_.Split(' ')[0]}
$m=New-Object Drawing.Bitmap 1600,(450*[Math]::Ceiling($n.Count/2)); $g=[Drawing.Graphics]::FromImage($m); $q=0
foreach($k in $n){foreach($v in 'menu','salida'){ $im=[Drawing.Image]::FromFile("$j\Saved\Pruebas\$Archivo\${Id}_${v}_$k.png"); $x=400*($q%4); $y=450*[Math]::Floor($q/4); $s=if($v -eq 'menu'){New-Object Drawing.Rectangle 533,0,800,900}else{New-Object Drawing.Rectangle 400,0,800,900}; $g.DrawImage($im,(New-Object Drawing.Rectangle $x,$y,400,450),$s,'Pixel'); $g.DrawString($k,(New-Object Drawing.Font 'Arial',18),[Drawing.Brushes]::White,$x+5,$y+5); $im.Dispose(); $q++}}
$m.Save("$j\Saved\Pruebas\$Archivo.png"); $g.Dispose(); $m.Dispose()
