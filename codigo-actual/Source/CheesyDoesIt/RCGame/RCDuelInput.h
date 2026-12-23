#pragma once

#include "CoreMinimal.h"
#include "Framework/Application/IInputProcessor.h"
#include "InputCoreTypes.h"

// Controles de la partida en una pantalla: dos lugares en el teclado y hasta cuatro mandos, leídos antes que la interfaz.
// Así no hacen falta varios jugadores locales de Unreal ni pantalla dividida.
class FRCDuelInput : public IInputProcessor
{
public:
	enum class EState : uint8 { Off, Playing, Paused };

	static constexpr int32 MaxSeats = 4;

	// Empieza una partida: suelta todo, reparte los mandos conocidos y deja los lugares sin dueño
	void Begin(int32 InSeats);
	void SetState(EState InState);
	// Palanca relativa a la pantalla: X a la derecha, Z hacia la cámara
	void Read(int32 Seat, double& OutX, double& OutZ, bool& bOutJump) const;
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
	static int32 KeySeat(const FKey& Key);

	TArray<FPad> Pads;
	TSet<FKey> Keys;
	bool bTaken[MaxSeats] = {};
	int32 Seats = 0;
	EState State = EState::Off;
};