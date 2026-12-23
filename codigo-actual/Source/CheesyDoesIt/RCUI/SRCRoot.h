#pragma once

#include "CoreMinimal.h"
#include "UObject/WeakObjectPtrTemplates.h"
#include "Widgets/SCompoundWidget.h"

class ARCGameMode;
class SButton;
enum class ERCMode : uint8;

// Toda la interfaz del juego: marcador, menú principal, pausa, ajustes y final. Solo Slate, sin assets.
class SRCRoot : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SRCRoot) {}
		SLATE_ARGUMENT(TWeakObjectPtr<ARCGameMode>, Game)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	// Lleva el foco (teclado y mando) al botón principal de la pantalla que toca
	void FocusFirst(ERCMode Mode);
	// Parte del ancho de pantalla que tapa el menú
	double MenuFraction() const;
	bool InSettings() const { return bSettings; }

	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;

private:
	enum class EKind : uint8 { Option, Main };
	struct FGraphics { int32 Resolution = 0, Window = 0, Quality = 3; bool bVSync = true; };

	TSharedRef<SWidget> BuildHud();
	TSharedRef<SWidget> BuildMessage();
	TSharedRef<SWidget> BuildDuelHud(); // marcador de la partida entre amigos
	TSharedRef<SWidget> BuildDuelEnd();
	TSharedRef<SWidget> BuildMenu();
	TSharedRef<SWidget> BuildPause();
	TSharedRef<SWidget> BuildEnd();
	TSharedRef<SWidget> BuildSettings();

	TSharedRef<SWidget> Button(const TAttribute<FText>& Label, TFunction<void()> Action, EKind Kind = EKind::Option, TSharedPtr<SButton>* OutButton = nullptr);
	TSharedRef<SWidget> Choice(TFunction<FText()> Label, TFunction<FText()> Hint, TFunction<bool()> Selected, TFunction<void()> Action);
	TSharedRef<SWidget> Grid(const TArray<TSharedRef<SWidget>>& Items, int32 Columns);
	TSharedRef<SWidget> Section(const FText& Title, const TSharedRef<SWidget>& Content);
	TSharedRef<SWidget> Stepper(const FText& Label, TFunction<FText()> Current, TFunction<void(int32)> Change, TSharedPtr<SButton>* OutButton = nullptr);
	TSharedRef<SWidget> Dialog(const TSharedRef<SWidget>& Content);
	TSharedRef<SWidget> Focusable(const TSharedRef<SButton>& Target);
	TSharedRef<SWidget> StatRow(const FText& Label, TFunction<FText()> Current);

	bool InMode(ERCMode Mode) const;
	bool InDuel() const;
	void OpenSettings();
	void CloseSettings();
	void ReadGraphics();
	void ApplyGraphics();
	float UiScale() const;

	TWeakObjectPtr<ARCGameMode> Game;
	TSharedPtr<SButton> PlayButton, ResumeButton, NextButton, RematchButton, SettingsButton;
	TWeakPtr<SButton> PendingFocus;
	int32 PendingFrames = 0;
	bool bSettings = false;
	TArray<FIntPoint> Resolutions;
	FGraphics Graphics;
};
