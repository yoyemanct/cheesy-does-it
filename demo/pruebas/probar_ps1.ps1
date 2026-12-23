# Comprueba empaquetar.ps1 y probar_paquete.ps1 sin Unreal: que se puedan leer y qué orden daría cada combinación.
# Uso: pwsh probar_ps1.ps1 <carpeta del proyecto>
param([string]$Proyecto)
$mal=0; function Mira($ok,$que){ if($ok){"bien  $que"}else{$script:mal++; "FALLA $que"} }
foreach($n in 'empaquetar','probar_paquete'){ $e=$null; [Management.Automation.Language.Parser]::ParseFile("$Proyecto/Tests/$n.ps1",[ref]$null,[ref]$e)|Out-Null; Mira (-not $e) "$n.ps1 se lee sin errores $e" }
$t=Get-Content -Raw "$Proyecto/Tests/empaquetar.ps1"
$corte=$t.IndexOf('$env:TEMP='); $t=$t.Substring(0,$corte).Replace('& "$PSScriptRoot\un_unreal.ps1"','$LASTEXITCODE=0')+'; "$d|$($mas -join ''~'')|$($mas.Count)"'
$t=$t.Replace('$PSScriptRoot','"F:/CheesyDoesIt/Juego/Tests"'); $b=[scriptblock]::Create($t)
$casos=@(
 @(@{},'F:\CheesyDoesIt\PaqueteFinal||0'),
 @(@{Destino='F:\X'},'F:\X||0'),
 @(@{Pruebas=$true},'*\Saved\PaquetePruebas|-ubtargs=-ProjectDefine:RC_PAQUETE_PRUEBAS=1|1'),
 @(@{Demo=$true},'F:\CheesyDoesIt\PaqueteDemo|-ubtargs=-ProjectDefine:RC_DEMO=1|1'),
 @(@{Demo=$true;Destino='F:\X'},'F:\X|-ubtargs=-ProjectDefine:RC_DEMO=1|1'),
 @(@{Demo=$true;Pruebas=$true},'*\Saved\PaquetePruebasDemo|-ubtargs=-ProjectDefine:RC_PAQUETE_PRUEBAS=1 -ProjectDefine:RC_DEMO=1|1'))
foreach($c in $casos){ $a=$c[0]; $r=& $b @a; Mira ($r -like $c[1]) "$(($a.Keys|Sort-Object) -join ' + ') -> $r" }
"fallas: $mal"; exit $mal
