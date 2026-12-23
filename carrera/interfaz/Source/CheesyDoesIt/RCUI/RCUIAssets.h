#pragma once

#include "CoreMinimal.h"
#include "Fonts/SlateFontInfo.h"
#include "RCUI/Core/RCUICore.h"
#include "Styling/SlateBrush.h"

// Letras (Content/UI/Fonts/*.ttf) e imágenes (Content/UI/*.png) de la interfaz. Se leen sueltas: no hay que importarlas en el editor.
struct FRCUIAssets
{
	static FRCUIAssets& Get();

	const FSlateFontInfo& Font(rcui::EFont Font, float Pixels, float Outline);
	const FSlateBrush* Image(const std::string& Name); // nulo si falta el archivo
	const FSlateBrush* Box(float Radius);              // blanco: el color lo da quien dibuja
	const std::string& Text(rcui::EText Id); // en UTF-8 y en el idioma elegido

private:
	void Refresh(); // al cambiar de idioma cambian los textos y puede cambiar la letra

	std::vector<std::string> Words;
	int32 Version = 0;
	TMap<uint32, FSlateFontInfo> Fonts;
	TMap<FString, TSharedPtr<FSlateBrush>> Images;
	TMap<int32, TSharedPtr<FSlateBrush>> Boxes;
};
