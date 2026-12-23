"""Saca de RCGameMode.cpp y RCDemo.cpp el código de verdad que carga, guarda y elige lugar, lo compila con un motor mínimo
y comprueba el paso de la demo al juego completo. Uso: python probar.py <Source/CheesyDoesIt> <carpeta temporal>"""
import re, subprocess, sys, os
src, out = sys.argv[1], sys.argv[2]
game = open(src + '/RCGame/RCGameMode.cpp', encoding='utf-8').read()
def body(name):
    at = game.index(name); return game[at:game.index('\n}\n', at) + 3]
load = game[game.index('	Save = Cast<URCSaveGame>'):game.index('	Save->WheelIndex = FMath::Clamp')]
names = game[game.index('	bool LevelShown(int32 Index)'):game.index('	FText LevelName(int32 Index)')]
ids = re.search(r'	const TCHAR\* LevelId\(int32 Index\).*?\n	}\n', game, re.S).group(0)
one = '\n'.join(l for l in game.split('\n') if l.startswith(('bool ARCGameMode::CanPlay', 'bool ARCGameMode::CanRace')))
demo = re.sub(r'#include.*', '', open(src + '/RCGame/RCDemo.cpp', encoding='utf-8').read())
head = re.sub(r'#include.*|#pragma once', '', open(src + '/RCGame/RCDemo.h', encoding='utf-8').read())
os.makedirs(out, exist_ok=True)
code = open(os.path.dirname(os.path.abspath(__file__)) + '/motor.h', encoding='utf-8').read() + head + demo + \
  'namespace RCNames { constexpr int32 LevelCount = ' + re.search(r'LevelCount = (\d+)', open(src + '/RCGame/RCGameMode.h', encoding='utf-8').read()).group(1) + ';\n' + ids + names + '}\n' + \
  'void ARCGameMode::Load() {\n' + load + '}\n' + one + '\n' + body('void ARCGameMode::ChooseLevel') + body('void ARCGameMode::NextLevel') + body('FString ARCGameMode::SaveSlot') + body('void ARCGameMode::SaveNow') + \
  open(os.path.dirname(os.path.abspath(__file__)) + '/prueba.inl', encoding='utf-8').read()
open(out + '/g.cpp', 'w', encoding='utf-8').write(code)
bad = 0
for real in (0, 1):  # con -RCDemo en una versión de pruebas, y con la demo compilada
    subprocess.run(['g++', '-std=c++20', '-Wall', '-Wextra', '-Werror', '-Wno-unused-parameter', f'-DRC_DEMO={real}', f'-DRC_PRUEBAS={1 - real}', '-DUE_BUILD_SHIPPING=1', out + '/g.cpp', '-o', f'{out}/g{real}'], check=True)
    disk = f'{out}/disco{real}'; subprocess.run(['rm', '-rf', disk]); os.makedirs(disk)
subprocess.run(['g++', '-std=c++20', '-DRC_DEMO=0', '-DRC_PRUEBAS=0', '-DUE_BUILD_SHIPPING=1', out + '/g.cpp', '-o', out + '/completo'], check=True)
def run(exe, disk, *a):
    r = subprocess.run([out + '/' + exe, disk, *a], capture_output=True, text=True); print('  ', exe, *a, '->', r.stdout.strip(), r.stderr.strip()); return r.stdout.strip()
def check(ok, what):
    global bad; bad += not ok; print('bien ' if ok else 'FALLA', what)
for exe, flag in (('g1', []), ('g0', ['-RCDemo'])):
    d = out + '/disco' + exe[1]
    r = run(exe, d, 'record', *flag); check(r.startswith('paris'), 'la demo parte con París detrás del menú y guarda un tiempo')
    r = run('completo', d, 'ver'); check('paris=58.3' in r, 'el juego completo sin partida propia sigue la de la demo')
    r = run('completo', d, 'china'); check(r.startswith('china'), 'el juego completo abre China y guarda en su propio archivo')
    check(sorted(os.listdir(d)) == ['CheesyDoesIt', 'CheesyDoesItDemo'], 'dos archivos distintos')
    before = open(d + '/CheesyDoesIt').read()
    r = run(exe, d, 'recorrer', *flag); check(r.split() [0] in ('paris', 'cueva') and 'china' not in r and 'cielo' not in r and 'nubes' not in r, 'la demo no puede abrir ni recorrer un lugar cerrado: ' + r)
    check(open(d + '/CheesyDoesIt').read() == before, 'la demo no toca la partida del juego completo')
    r = run('completo', d, 'ver'); check(r.startswith('china') and 'paris=58.3' in r, 'el juego completo conserva la suya')
    check(run(exe, d, 'carreras', *flag) == 'paris', 'en la demo solo se corre en París')
    check(len(run('completo', d, 'carreras').split()) == 10, 'en el juego completo se corre en los diez lugares')
print('fallas:', bad); sys.exit(bad > 0)
