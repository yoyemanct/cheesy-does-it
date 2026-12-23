#pragma once

#include "CoreMinimal.h"
#include "Brushes/SlateColorBrush.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Fonts/SlateFontInfo.h"
#include "Styling/SlateTypes.h"

// Colores, pinceles y letras de la interfaz (los mismos tonos del prototipo).
struct FRCStyle
{
	static const FRCStyle& Get();
	static FSlateFontInfo Font(int32 Size, bool bTitle = false);
	static FSlateFontInfo OutlinedFont(int32 Size);

	FLinearColor Wax, Wax2, Deep, Cheese, Cream, Green, Red;
	FSlateColorBrush White, WaxPanel;
	FSlateRoundedBoxBrush Pill, Card, Focus, Dot; // Dot: blanco y redondo, se tiñe desde fuera
	FButtonStyle Option, Main, Plain; // Plain es blanco: se tiñe desde fuera

private:
	FRCStyle();
};
