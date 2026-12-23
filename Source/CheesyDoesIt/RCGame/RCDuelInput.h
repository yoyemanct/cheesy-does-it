#pragma once

#include "CoreMinimal.h"
#include "Framework/Application/IInputProcessor.h"
#include "InputCoreTypes.h"
#include "RCCore/RCSim.h"
#include "RCUI/Core/RCUICore.h"

// Controles de la partida en una pantalla: dos lugares en el teclado y hasta cuatro mandos, leídos antes que la interfaz.
// Así no hacen falta varios jugadores locales de Unreal ni pantalla dividida.
class FRCDuelInput : public IInputProcessor
{
public:
	enum class EState : uint8 { Off, Playing, Paused };

	static constexpr int32 MaxSeats = 4;

	// Empieza una partida: suelta todo, reparte los mandos conocidos y deja los lugares sin dueño
	void Begin(int32 InSeats);
	// Reparto que viene de la sala, después de Begin: un control por lugar. -1 = WASD y Espacio, -2 = flechas y Enter, 0 o más = mando, Machine = nadie
	static constexpr int32 Machine = rcui::Machine;
	void Assign(const TArray<int32>& Devices);
	void SetState(EState InState);
	// En la carrera nadie entra a medias: los puestos de la máquina no tienen vista
	void CloseSeats() { bOpen = false; }
	// Palanca relativa a la pantalla: X a la derecha, Z hacia la cámara
	void Read(int32 Seat, double& OutX, double& OutZ, bool& bOutJump) const;
	// Lo mismo con cámara detrás de la rueda, para la carrera: avanzar, frenar, girar, saltar y equilibrio (Q y E, N y M, LB y RB)
	rc::Input ReadWheel(int32 Seat) const;
	// Pidió volver a su último control (F, Retroceso o X); verdadero una sola vez por pulsación
	bool TakeRetry(int32 Seat);
	// Alguien ya usó los controles de ese lugar en esta partida
	bool Taken(int32 Seat) const { return bTaken[Seat]; }

	TFunction<void()> OnStart; // botón Start de cualquier mando, en juego o en pausa

	virtual void Tick(const float DeltaTime, FSlateApplication& SlateApp, TSharedRef<ICursor> Cursor) override {}
	virtual bool HandleKeyDownEvent(FSlateApplication& SlateApp, const FKeyEvent& Event) override;
	virtual bool HandleKeyUpEvent(FSlateApplication& SlateApp, const FKeyEvent& Event) override;
	virtual bool HandleAnalogInputEvent(FSlateApplication& SlateApp, const FAnalogInputEvent& Event) override;
	virtual const TCHAR* GetDebugName() const override { return TEXT("RCDuelInput"); }

private:
	struct FPad { int32 Device = 0; int32 Seat = -1; float X = 0, Y = 0; TSet<FKey> Down; };
	FPad& Pad(int32 Device);
	void Join(FPad& Item);
	void Release();
	int32 KeySeat(const FKey& Key) const;

	TArray<FPad> Pads;
	TSet<FKey> Keys;
	bool bTaken[MaxSeats] = {};
	bool bRetry[MaxSeats] = {};
	bool bOpen = true;
	int32 Seats = 0;
	int32 LeftSeat = 0, RightSeat = 1; // lugar de cada mitad del teclado; -1 = ninguno
	EState State = EState::Off;
};