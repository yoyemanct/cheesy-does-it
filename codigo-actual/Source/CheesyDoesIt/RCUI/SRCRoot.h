#pragma once

#include "CoreMinimal.h"
#include "RCUI/Core/RCUICore.h"
#include "UObject/WeakObjectPtrTemplates.h"
#include "Widgets/SLeafWidget.h"

class ARCGameMode;
class FRCInputWatch;
enum class ERCMode : uint8;

// Puente entre el juego y la interfaz (RCUI/Core): junta los datos, pinta la lista de dibujos y reparte teclas y mouse.
class SRCRoot : public SLeafWidget, private rcui::Host
{
public:
	SLATE_BEGIN_ARGS(SRCRoot) {}
		SLATE_ARGUMENT(TWeakObjectPtr<ARCGameMode>, Game)
	SLATE_END_ARGS()

	virtual ~SRCRoot() override;
	void Construct(const FArguments& InArgs);
	// El juego entró en Menú, Pausa o Final: abre esa pantalla y toma el teclado y el mando
	void FocusFirst(ERCMode Mode);
	// Parte del ancho de pantalla que tapa el menú
	double MenuFraction() const;
	bool InSettings() const; // los ajustes abiertos desde la pausa: Start no los cierra

	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override;
	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply OnKeyUp(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply OnAnalogValueChanged(const FGeometry& MyGeometry, const FAnalogInputEvent& InAnalogInputEvent) override;
	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;

	// Lo llama FRCInputWatch antes que nadie: qué dispositivo se está usando
	void SawDevice(bool bInPad) { bPad = bInPad; }
	// Teclas de la sala de amigos, con su dispositivo. Verdadero si se la quedó.
	bool LobbyKeyDown(const FKeyEvent& Event);

private:
	// rcui::Host
	virtual std::string Text(rcui::EText Id) const override;
	virtual rcui::Vec2 Measure(rcui::EFont Font, float Size, const std::string& S) const override;
	virtual void Sound() override;
	virtual void PlayLevel(int GameIndex) override;
	virtual void Resume() override;
	virtual void LastCheck() override;
	virtual void StartOver() override;
	virtual void ToMenu() override;
	virtual void Quit() override;
	virtual void SetWheel(int Index) override;
	virtual void SetMouse(int Index) override;
	virtual void SetEasy(bool bEasy) override;
	virtual void SetMeter(int Value) override;
	virtual void SetShake(bool bOn) override;
	virtual void SetHints(bool bOn) override;
	virtual void ChangeLanguage(int Dir) override;
	virtual void ChangeVolume(int Which, int Step) override;
	virtual void ReadGraphics() override;
	virtual void ChangeGraphics(int Which, int Step) override;
	virtual void ApplyGraphics() override;
	virtual void StartFriends(const std::vector<rcui::Seat>& Line) override;
	virtual void StartRace(const std::vector<rcui::Seat>& Line, int GameIndex) override;
	virtual void Rematch() override;
	virtual void TurnCamera(double Pixels) override;

	struct FGraphics { int32 Resolution = 0, Window = 0, Quality = 3; bool bVSync = true; };

	void FillModel();
	void FillRun();
	bool Playing() const;
	rcui::Vec2 ToCanvas(const FGeometry& Geometry, const FPointerEvent& Event) const;
	static float ScaleFor(const FGeometry& Geometry);

	TWeakObjectPtr<ARCGameMode> Game;
	TUniquePtr<rcui::UI> Core;
	rcui::Model Model;
	const std::vector<rcui::Cmd>* Commands = nullptr;
	TSharedPtr<FRCInputWatch> Watch;
	bool bPad = false;
	int32 PendingFrames = 0;
	TArray<FIntPoint> Resolutions;
	FGraphics Graphics;
	bool bPointerSeen = false; // ya llegó un primer aviso del puntero
};
