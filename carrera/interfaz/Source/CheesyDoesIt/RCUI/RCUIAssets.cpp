#include "RCUI/RCUIAssets.h"

#include "Brushes/SlateColorBrush.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "CheesyDoesIt.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"
#include "RCUI/RCLang.h"

FRCUIAssets& FRCUIAssets::Get()
{
	// a propósito nunca se libera: Slate puede usarlo hasta el cierre
	static FRCUIAssets* const Assets = new FRCUIAssets();
	return *Assets;
}

const FSlateFontInfo& FRCUIAssets::Font(rcui::EFont Font, float Pixels, float Outline)
{
	Refresh();
	const uint32 Key = static_cast<uint32>(Font) << 24 | static_cast<uint32>(FMath::RoundToInt32(Pixels)) << 8 | static_cast<uint32>(FMath::RoundToInt32(Outline));
	if (const FSlateFontInfo* Found = Fonts.Find(Key)) return *Found;
	// cada idioma dice en la tabla qué letra usa: Chango y Rubik no tienen japonés ni chino
	const std::string Name = Font == rcui::EFont::Title ? RCLang::Find("LetraTitulo", "Chango-Regular.ttf") : Font == rcui::EFont::Bold ? RCLang::Find("LetraNegrita", "Rubik-700.ttf") : RCLang::Find("LetraTexto", "Rubik-500.ttf");
	const FString File(UTF8_TO_TCHAR(Name.c_str()));
	// Slate mide las letras en puntos a 96 ppp: 1 px = 0,75 pt
	FSlateFontInfo Info(FPaths::ProjectContentDir() / TEXT("UI/Fonts") / File, FMath::RoundToFloat(Pixels) * 0.75f);
	if (Outline > 0.f) Info.OutlineSettings = FFontOutlineSettings(FMath::RoundToInt32(Outline), FLinearColor(FColor(0x3b, 0x0f, 0x16)));
	return Fonts.Add(Key, Info);
}

const FSlateBrush* FRCUIAssets::Image(const std::string& Name)
{
	const FString Key(UTF8_TO_TCHAR(Name.c_str()));
	if (const TSharedPtr<FSlateBrush>* Found = Images.Find(Key)) return Found->Get();
	TSharedPtr<FSlateBrush> Brush;
	const FString File = FPaths::ProjectContentDir() / TEXT("UI") / Key + TEXT(".png");
	if (UTexture2D* Texture = FImageUtils::ImportFileAsTexture2D(File))
	{
		Texture->AddToRoot(); // el pincel no la protege del recolector
		Brush = MakeShared<FSlateBrush>();
		Brush->SetResourceObject(Texture);
		Brush->ImageSize = FVector2D(Texture->GetSizeX(), Texture->GetSizeY());
		Brush->DrawAs = ESlateBrushDrawType::Image;
	}
	else if (const size_t Slash = Name.find('/'); Slash != std::string::npos)
	{
		// el dibujo con texto todavía no existe en este idioma: el de español
		if (Image(Name.substr(Slash + 1))) Brush = Images[FString(UTF8_TO_TCHAR(Name.substr(Slash + 1).c_str()))];
	}
	else UE_LOG(LogCheesyDoesIt, Warning, TEXT("[Interfaz] Falta la imagen %s"), *File);
	return Images.Add(Key, Brush).Get(); // también se recuerda la que falta: un solo aviso
}

const FSlateBrush* FRCUIAssets::Box(float Radius)
{
	const int32 Key = FMath::RoundToInt32(Radius * 2.f);
	if (const TSharedPtr<FSlateBrush>* Found = Boxes.Find(Key)) return Found->Get();
	TSharedPtr<FSlateBrush> Brush;
	if (Key == 0) Brush = MakeShared<FSlateColorBrush>(FLinearColor::White);
	else Brush = MakeShared<FSlateRoundedBoxBrush>(FLinearColor::White, Radius);
	return Boxes.Add(Key, Brush).Get();
}

void FRCUIAssets::Refresh()
{
	if (Version == RCLang::Version()) return;
	Version = RCLang::Version();
	Fonts.Reset();
	Words.clear();
	static const struct { const char* Key; const TCHAR* Spanish; } Table[] = {
#define RCT(Id, Text) {"Ui" #Id, TEXT(Text)},
#include "RCUI/Core/RCUITexts.inl"
#undef RCT
	};
	for (const auto& Item : Table) Words.push_back(RCLang::Find(Item.Key, std::string(TCHAR_TO_UTF8(Item.Spanish))));
}

const std::string& FRCUIAssets::Text(rcui::EText Id)
{
	Refresh();
	return Words[static_cast<size_t>(Id)];
}
