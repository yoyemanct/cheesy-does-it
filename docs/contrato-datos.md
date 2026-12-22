# Contract between asset export and Unreal code
Source of truth: /home/user/juego (p2.js art, p3.js levels, p4.js physics Sim, p5.js camera/pose/UI). three.js, metres, Y up, forward -Z, right +X.
Unreal: cm, Z up, forward +X, right +Y. Map: UE.X = -z*100, UE.Y = x*100, UE.Z = y*100. Yaw: same sign (0 = forward, + = turn right).
Physics runs in METRES in the original axes (a literal port of Sim), converted only for rendering.

Project dir: /home/user/unreal/CheesyDoesIt (CheesyDoesIt.uproject, C++ module CheesyDoesIt).
Raw assets: CheesyDoesIt/SourceAssets/ ; import script: CheesyDoesIt/Content/Python/import_assets.py
glTF 2.0 .glb, metres, Y up (Unreal's Interchange importer converts axes and units).

Level data: CheesyDoesIt/Content/Data/{nubes,cocina}.json, metres, original axes:
{ "id","name","floor":-7,"start":{"x","y","z","yaw"},"goal":{"x","y","z","r"},
  "checks":[{"x","y","z","yaw","r"}], "bits":[{"x","y","z"}],
  "cols":[ {"t":"b","x0","x1","z0","z1","y0","y1","bot","lost":bool,"mover":int|-1} | {"t":"c","cx","cz","r","y0","y1","bot","lost","mover"} | {"t":"s","cx","cy","cz","r","mover"} ],
  "movers":[ {"kind":"slide","axis":"x|y|z","amp","w"}   offset = amp*(1-cos(w*t)) on that axis (amp signed)
           | {"kind":"pendulum","x","y","z","L","amp","w","ph"} pivot; angle = sin(w*t+ph)*asin(amp/L) ],
  "moverMeshes":[{"mesh":"SM_...","mover":int,"x","y","z"}], "spinners":[{"mesh","x","y","z","speed","phase"}] }

Static mesh asset paths in Unreal (all origins as noted):
/Game/Meshes/SM_Nubes_Static, SM_Cocina_Static  (whole baked level, origin at world origin, multi-material)
/Game/Meshes/SM_Wheel_queso|chapa|ficha|dona    (origin at wheel centre, axle along X in source = right)
/Game/Meshes/SM_Bit, SM_Cup, SM_Mover_* , SM_Spinner_*
Mouse: separate rigid parts per skin (blanco|canela|gris), pivots at joints, no skeleton:
/Game/Meshes/SM_Mouse_<skin>_<part>, part = hip, body, head, earL, earR, eyeL, eyeR, armL, armR, legL, legR, scarf0_0..3, scarf1_0..3, tail0..8, stars
Hierarchy and rest transforms: Content/Data/mouse.json {"parts":[{"name","parent","pos":[x,y,z],"rot":[x,y,z] euler XYZ rad, original axes}]}
Pose logic: port of poseMouse() in p2.js.
Every collision/visual asset ships with NO engine collision; the game's own Sim does all collision.
Only original art from this repo. No third-party assets, no "ROLLY" name or marks.

## Extensions (added by the asset/data agent; additive, nothing above changes)
1. AXES OF IMPORTED MESHES. import_assets.py guarantees that asset vertices end up in the contract's Unreal axes (X=-z, Y=x, Z=y, cm).
   So C++ places a mesh with the plain mapping and NO extra yaw/scale: wheel axle is local +Y, the mouse faces local +X.
   (Interchange alone maps glTF to X=x, Y=z, Z=y, i.e. 90 deg off; the script corrects it and verifies it against bounds in manifest.json.)
2. ROTATIONS from original axes to Unreal: a rotation of angle a about original axis v becomes angle -a about the mapped axis (handedness flip):
   about +x (right): quat axis (0,1,0) angle -a; about +y (up): axis (0,0,1) angle -a; about +z (back): axis (-1,0,0) angle -a, i.e. (1,0,0) angle +a.
   (angles as in FQuat(axis, angle)). Check: Sim yaw + = right is three's rotation.y = -yaw, giving FQuat(Z,+yaw). mouse.json euler XYZ is three.js order: R = Rx*Ry*Rz (Z applied first).
3. MOVERS. "movers" keeps the original W.movers order. cols hold the REST position (offset 0); collider of a mover = the col whose "mover" is its index.
   Pendulum: a = sin(w*t+ph)*asin(amp/L); sphere cx = x+sin(a)*L, cy = y-cos(a)*L, cz = z; its velocity is only vx = cos(w*t+ph)*w*amp (as in the original, not the exact derivative; vy=vz=0).
   Pendulum mesh: origin at the pivot, rotated by +a about original +z. Slide mesh: origin at its rest position + offset.
4. BOX SLOPES: top height = lerp(y0,y1,clamp((z1-z)/(z1-z0))) , so y1 is the height at the FAR end (z0). y1==y0 when flat. "bot" moves with y0/y1.
5. bits[].y already includes the +0.75 float height. Visual: rotY = t*2+x, y += sin(t*2.4+z)*0.08.
   Cup: at goal x,z; y = goal.y+0.25+sin(t*2)*0.08, rotY = t*1.3. SM_Cup origin is its base.
6. SPINNERS: angle about original +z = t*speed + phase. Blade scale is baked into the mesh, one mesh per size.
7. mouse.json: root "hip" has parent "" (= mouse root: feet at y=0, facing -z). SM_Mouse_<skin>_hip is only a 3 cm fur ball hidden inside the belly, because hip has no geometry of its own.
   "stars" has "visible": false at rest. scarf0_* is the left strip (sd=-1), scarf1_* the right one (sd=+1); index 0 of ears/eyes/arms/legs = L (k=-1).
8. Bodies scaled by poseMouse (body, eyes) use local scale; original scale (x,y,z) -> Unreal (z,x,y).
9. SourceAssets/manifest.json lists every asset with its triangles, bounds (original axes, metres) and Nanite flag; the import script reads it.
10. PACKAGING (for whoever owns Config): Content/Data/*.json are loose files, so stage them (DirectoriesToAlwaysStageAsUFS "Data"), and if meshes are
    loaded by path string, cook them (DirectoriesToAlwaysCook /Game/Meshes, /Game/Materials, /Game/Textures). Plugins needed: PythonScriptPlugin,
    EditorScriptingUtilities, Interchange, InterchangeEditor (editor only).
11. Asset names chosen here: SM_Mover_Plataforma, SM_Mover_Balanza, SM_Mover_Saco (pendulum), SM_Spinner_Aspas_22|24|26|30. Always take them from the JSON.
12. REACTIVE MOVERS (rider-driven, stepped by Sim::StepReactive; ported from level_gadgets.js):
    {"kind":"pulley","range":3,"vmax":2.4,"acc":4.5,"wait":2.5,"sack":true} followed IMMEDIATELY by {"kind":"pulleyMate"}: baskets A and B, vertical, opposite.
    {"kind":"balloon","range":14,"vmax":4.6,"acc":3,"wait":1.6}: waits at its dock, crosses towards -z (forward) when boarded, returns when empty.
    cols hold the REST position. moverMeshes work as for slides (OX/OY/OZ offset). Shared world: fill World::Sims.
