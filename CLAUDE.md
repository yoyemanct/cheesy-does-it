# Cheesy Does It (Unreal 5.9, C++)
Lee `docs/metodo.md` (método y criterios) y `docs/contrato-datos.md` (datos, ejes y mallas) antes de cambiar algo. Decisiones en `docs/decisiones.md`.
- `Source/CheesyDoesIt/RCCore`: física en C++ puro, 120 Hz fijos, metros y ejes del prototipo. `RCGame` la conecta a Unreal. `RCUI` es Slate.
- Motor: `F:\UE_5.9`. No escribir ahí.
- Commit antes de cada tanda de cambios en el editor. Un solo agente maneja el editor.
- **Un solo Unreal a la vez** (regla del autor, 22-12-2026), contando editor, juego y pruebas. Antes de cada arranque, `Tests/un_unreal.ps1`; si hay uno que no abriste tú, espera y avisa. Cierra lo tuyo al terminar, también si falla. Lo que no necesite imagen va con `-nullrhi -unattended`.
- Arte, nombre y niveles propios. Nada de recursos externos sin licencia comercial anotada.
