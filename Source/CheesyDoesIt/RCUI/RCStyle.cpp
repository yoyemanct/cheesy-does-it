#include "RCUI/RCStyle.h"

#include "Styling/CoreStyle.h"

static FLinearColor RCHex(uint8 R, uint8 G, uint8 B) { return FLinearColor(FColor(R, G, B)); }

static FButtonStyle RCButton(const FLinearColor& Normal, const FLinearColor& Hover, const FLinearColor& Text)
{
	return FButtonStyle()
		.SetNormal(FSlateRoundedBoxBrush(Normal, 10.f))
		.SetHovered(FSlateRoundedBoxBrush(Hover, 10.f))
		.SetPressed(FSlateRoundedBoxBrush(Hover, 10.f))
		.SetDisabled(FSlateRoundedBoxBrush(Normal, 10.f))
		.SetNormalForeground(FSlateColor(Text))
		.SetHoveredForeground(FSlateColor(Text))
		.SetPressedForeground(FSlateColor(Text))
		.SetNormalPadding(FMargin(16, 10))
		.SetPressedPadding(FMargin(16, 11, 16, 9));
}

FRCStyle::FRCStyle()
	: Wax(RCHex(163, 32, 28))
	, Wax2(RCHex(125, 21, 18))
	, Deep(RCHex(58, 11, 10))
	, Cheese(RCHex(255, 198, 55))
	, Cream(RCHex(255, 243, 214))
	, Green(RCHex(126, 212, 146))
	, Red(RCHex(255, 77, 54))
	, White(FLinearColor::White)
	, WaxPanel(Wax)
	, Pill(Deep.CopyWithNewOpacity(0.88f), 12.f)
	, Card(Wax, 18.f)
	, Focus(FLinearColor::White, 12.f)
	, Dot(FLinearColor::White)
	, Option(RCButton(Wax2, Deep, Cream))
	, Main(RCButton(Cheese, RCHex(255, 215, 107), Deep))
	, Plain(RCButton(FLinearColor::White, FLinearColor(0.75f, 0.75f, 0.75f), Cream))
{
}

const FRCStyle& FRCStyle::Get()
{
	// a propósito nunca se libera: Slate puede usarlo hasta el cierre
	static const FRCStyle* const Style = new FRCStyle();
	return *Style;
}

FSlateFontInfo FRCStyle::Font(int32 Size, bool bTitle)
{
	return FCoreStyle::GetDefaultFontStyle(bTitle ? "Black" : "Bold", Size);
}

FSlateFontInfo FRCStyle::OutlinedFont(int32 Size)
{
	FSlateFontInfo Info = Font(Size, true);
	Info.OutlineSettings = FFontOutlineSettings(4, Get().Deep);
	return Info;
}
