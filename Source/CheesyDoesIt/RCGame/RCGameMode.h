#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "RCCore/RCWatch.h"
#include "RCCore/RCScript.h"
#include "RCCore/RCSim.h"
#include "RCGame/RCAudioSubsystem.h"
#include "RCUI/Core/RCUICore.h"
#include "RCGameMode.generated.h"

class ARCBurst;
class ARCDuelActor;
class ARCEnvironment;
class ARCVals;
class ARCLevelActor;
class ARCMenuScene;
class ARCPawn;
class ARCRaceActor;
class FRCDuelInput;
class SRCRoot;
class URCSaveGame;

enum class ERCMode : uint8 { Menu, Play, Pause, End };

// Identificadores internos (archivos y mallas) y textos visibles, por índice
namespace RCNames
{
	constexpr int32 LevelCount = 12, WheelCount = 4, MouseCount = 4;
	const TCHAR* LevelId(int32 Index);
	const TCHAR* WheelId(int32 Index);
	const TCHAR* MouseId(int32 Index);
	bool LevelShown(int32 Index); // INTERFAZ: sale en el menú
	FText LevelName(int32 Index);
	FText LevelHint(int32 Index);
	FText WheelName(int32 Index);
	FText WheelHint(int32 Index);
	FText MouseName(int32 Index);
	FText Time(double Seconds);
}

// Gancho para sonidos, efectos o Blueprint. Strength: fuerza en m/s, o carga del salto de 0 a 1. Location en cm.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FRCGameEventSignature, ERCSound, Event, float, Strength, FVector, Location);

// Lleva la partida: avanza la física a paso fijo, reparte los eventos y cambia entre menú, juego, pausa y final.
UCLASS()
class ARCGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ARCGameMode();
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(BlueprintAssignable) FRCGameEventSignature OnGameEvent;

	// --- acciones ---
	void StartRun();
	void StartDuel(int32 Players); // partida de 2 a 4 en la Plaza Mayor
	void Restart();
	void Retry();
	void PauseRun();
	void Resume();
	void ToMenu();
	void NextLevel();
	void Quit();
	void ChooseLevel(int32 Index);
	void ChooseWheel(int32 Index);
	void ChooseMouse(int32 Index);
	void ChooseEasy(bool bEasy);
	void ChangeVolume(int32 Which, int32 Steps); // 0 general, 1 música, 2 efectos; pasos de 10 %
	void TurnMenuCamera(double Amount);
	void ButtonSound();
	// INTERFAZ: ayudas
	void ChooseLanguage(const FString& Code);
	void ChooseMeter(int32 Value);
	void ChooseShake(bool bOn);
	void ChooseHints(bool bOn);
	// INTERFAZ: «Con amigos», en la Plaza Mayor
	bool HasFriends() const { return true; }
	bool HasBots() const { return true; } // la máquina ocupa los puestos vacíos
	void StartFriends(const std::vector<rcui::Seat>& Line); // en orden de jugador; State Free = máquina
	void Rematch() { StartRun(); }
	// CARRERA: 2 a 4 en el mismo recorrido, con la pantalla dividida
	bool CanRace(int32 LevelIndex) const;
	bool HasRaceBots() const { return true; }
	void StartRace(const std::vector<rcui::Seat>& Line, int32 LevelIndex);
	void FillRace(rcui::RaceView& Out) const;
	void FillDuel(rcui::DuelView& Out) const; // bActive = true durante la partida, su pausa y su final

	// --- lo que lee la interfaz ---
	ERCMode GetMode() const { return Mode; }
	const URCSaveGame* GetSave() const { return Save; }
	const rc::Sim* GetSim() const { return Sim.Get(); }
	int32 BitsTaken() const;
	int32 BitsTotal() const;
	double BestTime(int32 LevelIndex) const; // negativo si no hay
	double PreviousBest() const { return OldBest; }
	bool IsRecord() const { return bRecord; }
	FText Message() const { return MessageText; }
	float MessageOpacity() const { return static_cast<float>(FMath::Clamp(MessageTime * 4.0, 0.0, 1.0)); }
	float FadeOpacity() const { return Fade; }
	// Centro del anillo de carga como fracción de la pantalla; falso si no toca dibujarlo
	// [cueva] lección que toca donde está el ratón; vacío si ninguna
	FString Lesson() const;
	bool HasLessons() const;
	bool ChargeRing(FVector2D& OutFraction, float& OutCharge) const;
	const ARCDuelActor* GetDuel() const { return Duel; } // nulo si se juega solo
	// Dónde va el número de un jugador, como fracción de la pantalla
	bool DuelTag(int32 Player, FVector2D& OutFraction) const;

	// --- lo que usa la partida ---
	void Notify(ERCSound Event, double Strength, const FVector& Location);
	void Say(const FText& Text, double Seconds);

protected:
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	bool Prepare();
	void LoadLevel();
	void BuildRig();
	void NewRun();
	void MouseHome();
	void SetMode(ERCMode NewMode);
	void HandleEvents();
	void MouseSounds(double RealDt);
	void UpdateAudio(double RealDt);
	void TuneGraphics();
	void DuelTick(double RealDt);
	void RaceTick(double RealDt);
	void BeginRace(); // también la revancha: repite lugar y reparto
	void EndRace();
	void DuelStartButton();
	bool MenuStage() const; // INTERFAZ: el ratón está en la azotea del menú y no en la salida del nivel
	void Finish();
	void UpdateLost(double Dt);
	void SaveNow();
	FString SaveSlot() const;
	FString BestKey(int32 LevelIndex) const;
	void OnAppActive(bool bActive);

	UPROPERTY() TObjectPtr<ARCLevelActor> LevelActor;
	UPROPERTY() TObjectPtr<ARCEnvironment> Environment;
	UPROPERTY() TObjectPtr<ARCVals> Vals;
	UPROPERTY() TObjectPtr<ARCBurst> Burst;
	UPROPERTY() TObjectPtr<ARCPawn> Pawn;
	UPROPERTY() TObjectPtr<URCSaveGame> Save;
	UPROPERTY() TObjectPtr<ARCDuelActor> Duel;
	UPROPERTY() TObjectPtr<ARCRaceActor> Race;
	UPROPERTY() TObjectPtr<ARCMenuScene> MenuScene;
	TArray<int32> DuelMice, DuelDevices; // INTERFAZ: ratón y control de cada lugar, según la sala; vacíos = reparto automático
	// Referencias duras para que el empaquetado incluya las formas básicas del motor
	UPROPERTY() TArray<TObjectPtr<UObject>> CookReferences;

	TUniquePtr<rc::Sim> Sim;
	TSharedPtr<SRCRoot> Interface;
	TSharedPtr<FRCDuelInput> DuelInput;
	FDelegateHandle AppActiveHandle;
	ERCMode Mode = ERCMode::Menu;
	bool bReady = false;
	double Clock = 0, Accumulator = 0, ConfettiTime = 0, FinishIn = -1;
	double LostIn = 0; // cuenta atrás para volver solo tras caer a un tejado sin salida
	int32 LostFalls = 0;
	FText MessageText;
	double MessageTime = 0;
	float Fade = 0.f, FadeTarget = 0.f;
	bool bRecord = false;
	double OldBest = -1;
	bool bWasBack = false, bAirJump = false, bAirSqueak = false;
	double SqueakWait = 0;

#if RC_PRUEBAS
	// Recorrido automático para revisar imágenes y medir fps: -RCCapture=0|1 [-RCCaptureDir=carpeta]
	void CaptureTick(double RealDt);
	void CaptureShot(const FString& Name);
	int32 CaptureStep = -1; // -1 = apagado
	double CaptureTime = 0;
	bool bCaptureShot = false;
	rc::Input CaptureInput;
	FString CaptureDir;
	TArray<double> CaptureFrames;

	// Partidas por guion: -RCScript=archivo o carpeta [-RCScriptOut=carpeta] [-RCSpeed=1]. Ver RCCore/RCScript.h
	void ScriptStart();
	void ScriptFrame(double RealDt);
	void ScriptEnd();
	bool bUnattended = false; // prueba automática: ni guarda la partida ni se pausa al perder el foco
	TArray<FString> ScriptFiles;
	int32 ScriptIndex = -1;
	TUniquePtr<rc::Script> Script;
	FString ScriptOut;
	std::string ScriptRows;
	int64 ScriptStep = 0, ScriptFrameIndex = 0;
	double ScriptSpeed = 1, ScriptAfter = 0, ScriptSettle = 0;
	bool bScriptPhoto = false;
	// Compara luces en un solo arranque: -RCLightSweep=archivo con una línea "nombre clave=valor,..." por variante.
	// Fotografía cada una en el menú y en la salida, y anota sus fps.
	void LightSweep(double RealDt);
	TArray<FString> SweepLines;
	int32 SweepIndex = -1;
	double SweepTime = 0;
	bool bSweepShot = false;
	// Prueba de la pausa: -RCPauseAt=T pausa 2 s, sigue pulsando el botón y reintenta
	// Partidas solas: -RCDuel=2..4 [-RCDuelGames=3] [-RCSpeed=1] [-RCDuelShots=5/12] ; -RCDuelKeys prueba teclado, mandos simulados, pausa y revancha
	void DuelTest(double RealDt);
	void DuelKeys(double RealDt);
	// Carreras solas: -RCCarrera=2..4 [-RCCarreras=3] [-RCCarreraLugar=paris] [-RCCarreraFotos=2/20/40]; anota fps, llegadas y vigilancia
	void RaceTest(double RealDt);
	int32 RacePlayers = 0, RaceGames = 1, RacePlayed = 0;
	double RaceSettle = 0, RaceAfter = 0;
	TArray<double> RaceShots;
	// Recorre la interfaz por el camino real de las teclas: -RCUi=archivo [-RCCaptureDir=carpeta]. Una orden por línea:
	// 'espera s', 'foto nombre', 'tecla Nombre', 'baja Nombre', 'sube Nombre', 'mando 1|2 Nombre', 'palanca 1|2 x y', 'estado texto', 'meta', 'gana jugador'
	void UiTest(double RealDt);
	TArray<FString> UiLines;
	int32 UiIndex = 0;
	double UiWait = 4;
	int32 DuelPlayers = 0, DuelGames = 1, DuelPlayed = 0, DuelStage = -1;
	double DuelTime = 0, DuelSettle = 0, DuelAfter = 0;
	rc::Respawn DuelFrom[4]; // solo para comparar posiciones
	TArray<double> DuelShots;
	TArray<FString> DuelLights; // -RCDuelLights=archivo: una variante de luz por foto
	// Solo para medir la pantalla dividida: -RCVistas=2..4 con -RCScript. Cada vista tiene su ratón con su física y su piloto (-RCVistasGuion=archivo),
	// en el mismo mundo; salen con 4, 8 y 12 s de retraso. No repetir posiciones de otro: las cestas y el globo ya no están ahí
	void SplitStart();
	void SplitStep();
	void SplitFrame(double Dt);
	void SplitEnd();
	struct FSplitMouse
	{
		ARCPawn* Pawn = nullptr; // lo mantiene vivo el nivel
		TUniquePtr<rc::Sim> Sim;
		TUniquePtr<rc::Script> Script;
	};
	TArray<FSplitMouse> Others;
	rc::Watch Watches[4]; // uno por ratón
	int32 SplitViews = 1;
	double SplitPhoto = -1; // -RCVistasFoto=T
	void PauseTest(double RealDt);
	double PauseAt = -1, PauseTime = 0;
	int32 PauseStep = 0;
#endif
};
