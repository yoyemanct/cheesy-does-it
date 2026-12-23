#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RCCore/RCDuelBot.h"
#include "RCCore/RCWatch.h"
#include "RCDuelActor.generated.h"

class ARCBurst;
class ARCGameMode;
class ARCLevelActor;
class ARCPawn;
class FRCDuelInput;
class USceneComponent;

// Partida de 2 a 4 en una pantalla: las reglas son de rc::Duel; aquí van los ratones, los anillos, los arcos y los avisos.
// Un lugar cuyos controles nadie ha tocado lo juega el simulado, y pasa a la persona en cuanto pulsa algo.
UCLASS()
class ARCDuelActor : public AActor
{
	GENERATED_BODY()

public:
	ARCDuelActor();
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	static constexpr int32 MaxPlayers = 4;
	static FLinearColor PlayerColor(int32 Player);

	// Empieza de cero; sirve también para la revancha
	void Begin(ARCGameMode* InGame, ARCLevelActor* InLevel, ARCBurst* InBurst, const TSharedPtr<FRCDuelInput>& InInput, int32 Players, const TArray<int32>& Skins = {}); // Skins: índice de RCNames::MouseId por jugador
	void Step(double Dt);
	void UpdateVisuals(double Dt, double Time);
	// Cámara fija: solo se aleja en pantallas angostas
	void PlaceCamera(ARCPawn* Viewer, double Dt, double Time);

	int32 Count() const { return Duel ? Duel->Count() : 0; }
	int32 Points(int32 Player) const { return Duel ? Duel->Points[Player] : 0; }
	bool IsDouble(int32 Player) const;
	bool IsBot(int32 Player) const;
	bool IsDone() const { return Duel && Duel->bDone; }
	bool AnyoneCharging() const; // solo cuentan las personas
	float TopCharge() const;
	FVector TagPosition(int32 Player) const;
	const rc::Duel* Rules() const { return Duel.Get(); }
#if RC_PRUEBAS
	FString WatchReport() const;
	void TestWin(int32 Player); // deja a ese jugador con la partida ganada, para ver la pantalla final
#endif

private:
	void HandleEvents();

	UPROPERTY() TObjectPtr<USceneComponent> Root;
	UPROPERTY() TObjectPtr<ARCGameMode> Game;
	UPROPERTY() TObjectPtr<ARCLevelActor> Level;
	UPROPERTY() TObjectPtr<ARCBurst> Burst;
	UPROPERTY() TArray<TObjectPtr<ARCPawn>> Mice;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Rings;
	TSharedPtr<FRCDuelInput> Input;
	TUniquePtr<rc::Duel> Duel;
	TArray<rc::DuelBot> Bots;
	FRandomStream Random;
	double Confetti = 0, Shake = 0;
#if RC_PRUEBAS
	rc::Watch Watches[MaxPlayers]; // uno por ratón
#endif

	int32 Greeted = 0, PointThisRound = 0; // un bit por jugador
};