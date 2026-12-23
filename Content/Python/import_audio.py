"""Cheesy Does It: importa SourceAssets/Audio/S_*.wav a /Game/Audio. Unreal 5.9.

Desde el editor:  py import_audio.py      Sin editor:  UnrealEditor-Cmd CheesyDoesIt.uproject -run=pythonscript -script=<ruta>
Los mono se importan con sus dos canales iguales: medido en 5.9, Unreal baja los mono 6 dB más que los estéreo y los
efectos quedaban a la mitad de lo que pide docs/sonido.md frente a la música.
Repetible: vuelve a importar solo los .wav cambiados (o todos con RC_FORCE=1) y al final comprueba lo guardado.
"""
import array
import glob
import hashlib
import os
import wave

import unreal

DEST, TAG = "/Game/Audio", "RC_SourceHash"
SRC = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "SourceAssets", "Audio")
TMP = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), "RCImport", "Audio")
EAL = unreal.EditorAssetLibrary


def as_stereo(path, name):
    with wave.open(path) as w:
        if w.getnchannels() == 2:
            return path
        rate, mono = w.getframerate(), array.array("h", w.readframes(w.getnframes()))
    both = array.array("h", bytes(len(mono) * 4))
    both[0::2] = mono
    both[1::2] = mono
    os.makedirs(TMP, exist_ok=True)
    out = os.path.join(TMP, name + ".wav")
    with wave.open(out, "wb") as w:
        w.setnchannels(2)
        w.setsampwidth(2)
        w.setframerate(rate)
        w.writeframes(both.tobytes())
    return out


AMBIENTS = ("S_Agua", "S_Viento", "S_Olas", "S_Cascada", "S_Lluvia", "S_Tetera")


def is_loop(name):
    """En bucle, y siguen corriendo con volumen 0."""
    return name == "S_Rodar" or name in AMBIENTS or name.startswith("S_Musica")


def settings(name):
    loop = is_loop(name)
    return {
        "looping": loop,
        "virtualization_mode": unreal.VirtualizationMode.PLAY_WHEN_SILENT if loop else unreal.VirtualizationMode.DISABLED,
        # los efectos, enteros en memoria: el primer salto no puede llegar tarde
        "loading_behavior": unreal.SoundWaveLoadingBehavior.RETAIN_ON_LOAD if name.startswith("S_Musica") else unreal.SoundWaveLoadingBehavior.FORCE_INLINE,
    }


def main():
    errors, done = [], 0
    files = sorted(glob.glob(os.path.join(SRC, "S_*.wav")))
    if not files:
        raise RuntimeError("no hay .wav en " + SRC)
    for path in files:
        name = os.path.splitext(os.path.basename(path))[0]
        target = DEST + "/" + name
        with open(path, "rb") as f:
            digest = "2:" + hashlib.sha1(f.read()).hexdigest()
        old = EAL.load_asset(target) if EAL.does_asset_exist(target) else None
        if not old or os.environ.get("RC_FORCE") == "1" or str(EAL.get_metadata_tag(old, TAG)) != digest:
            task = unreal.AssetImportTask()
            for k, v in (("filename", as_stereo(path, name)), ("destination_path", DEST), ("destination_name", name),
                         ("replace_existing", True), ("automated", True), ("save", False)):
                task.set_editor_property(k, v)
            unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
            done += 1
        wav = EAL.load_asset(target) if EAL.does_asset_exist(target) else None
        if not isinstance(wav, unreal.SoundWave):
            errors.append(name + ": no se importó")
            continue
        for k, v in settings(name).items():
            wav.set_editor_property(k, v)
        EAL.set_metadata_tag(wav, TAG, digest)
        if not EAL.save_loaded_asset(wav, False):
            errors.append(name + ": no se guardó")
        with wave.open(path) as w:
            seconds = w.getnframes() / w.getframerate()
        got = wav.get_editor_property("duration")
        # en bucle, Unreal puede dar la duración como infinita
        if wav.get_editor_property("num_channels") != 2 or (not is_loop(name) and abs(got - seconds) > 0.01):
            errors.append("%s: dura %.3f s y debía durar %.3f, o no quedó en estéreo" % (name, got, seconds))
        for k, v in settings(name).items():
            if wav.get_editor_property(k) != v:
                errors.append("%s: %s no quedó puesto" % (name, k))
    unreal.log("[RC] audio: %d importados, %d en total, %d errores" % (done, len(files), len(errors)))
    if errors:
        raise RuntimeError("\n  ".join(["import_audio:"] + errors))


main()
