#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RCCore/RCRaceBot.h"
#include "RCCore/RCWatch.h"
#include "RCUI/RCRaceFeed.h"
#include "RCRaceActor.generated.h"

class ARCBurst;
class ARCGameMode;
class ARCLevelActor;
class ARCPawn;
class FRCDuelInput;
class ULocalPlayer;
class USceneComponent;

// Carrera de 2 a 4 en el mismo recorrido, con la pantalla dividida: las reglas son de rc::Race; aquí van los ratones, las cámaras, los anillos y los avisos.
// Cada vista es un jugador local de Unreal, pero los controles los lee FRCDuelInput, igual que en la Plaza Mayor.
UCLASS()
class ARCRaceActor : public AActor
{
	GENERATED_BODY()

public:
	ARCRaceActor();
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	// Hay una ruta medida para la máquina en Content/Data/Rutas: solo en esos lugares se corre
	static bool HasRoute(const FString& LevelId);

	// Empieza de cero; sirve también para la revancha. First es el ratón de la primera vista; Skins, el índice de RCNames::MouseId por jugador.
	// People: cuántas personas corren; van delante en la lista y solo ellas tienen vista (0 = prueba sola: una vista por ratón)
	bool Begin(ARCGameMode* InGame, ARCLevelActor* InLevel, ARCBurst* InBurst, ARCPawn* First, const TSharedPtr<FRCDuelInput>& InInput, const FString& LevelId, const TArray<int32>& Skins, bool bEasy, int32 People);
	void Step(double Dt);
	void Frame(double Dt);                      // una vez por cuadro, después de los pasos: avisos y sonidos
	void UpdateVisuals(double Dt, double Time);

	int32 Count() const { return Race ? Race->Count() : 0; }
	bool IsDone() const { return Race && Race->bDone; }
	bool IsBot(int32 Player) const;
	double WorldTime() const { return Race ? Race->Sims[0]->T : 0; } // el reloj de las piezas móviles
	const rc::Race* Rules() const { return Race.Get(); }
	// Velocidad y carga más altas entre las personas, para el sonido continuo
	float TopSpeed() const;
	float TopCharge() const;                    // negativo = nadie carga
	void Fill(rcui::RaceView& Out) const;       // todo menos nombres y controles
#if RC_PRUEBAS
	FString WatchReport() const;
#endif

private:
	void Layout() const;
	bool Project(int32 View, const FVector& At, rcui::Vec2& Out) const;

	UPROPERTY() TObjectPtr<USceneComponent> Root;
	UPROPERTY() TObjectPtr<ARCGameMode> Game;
	UPROPERTY() TObjectPtr<ARCLevelActor> Level;
	UPROPERTY() TObjectPtr<ARCBurst> Burst;
	UPROPERTY() TArray<TObjectPtr<ARCPawn>> Mice; // uno por corredor, los de las personas primero; el primero es el del juego
	UPROPERTY() TArray<TObjectPtr<ULocalPlayer>> Extra; // los que crea la carrera: se quitan al salir
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Rings;
	TSharedPtr<FRCDuelInput> Input;
	TUniquePtr<rc::Race> Race;
	std::vector<rc::RaceBot> Bots; // no TArray: guardan std::function, que no se puede mover copiando bytes
	FRCRaceFeed Feed;
	FRandomStream Random;
	int32 Views = 1;
	double Confetti = 0;
	double Home[4] = {}; // segundos desde que llegó cada uno: la cámara da la vuelta a su alrededor
	bool bWon = false;
	int32 Beep = 0, Greeted = 0;
#if RC_PRUEBAS
	rc::Watch Watches[4]; // uno por ratón
#endif
};
