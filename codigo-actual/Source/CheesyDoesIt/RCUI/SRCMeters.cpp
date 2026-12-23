#include "RCUI/SRCMeters.h"

#include "RCUI/RCStyle.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/DrawElements.h"

// ---------- equilibrio ----------
void SRCBalanceBar::Construct(const FArguments& InArgs)
{
	Value = InArgs._Value;
	ForceVolatile(true);
}

FVector2D SRCBalanceBar::ComputeDesiredSize(float LayoutScaleMultiplier) const { return FVector2D(340, 34); }

int32 SRCBalanceBar::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	const FRCStyle& Style = FRCStyle::Get();
	const float Width = static_cast<float>(AllottedGeometry.GetLocalSize().X), Height = static_cast<float>(AllottedGeometry.GetLocalSize().Y);
	constexpr int32 Steps = 34;
	const float BarHeight = 16.f, Top = (Height - BarHeight) / 2.f, Cell = Width / Steps;
	for (int32 Index = 0; Index < Steps; ++Index)
	{
		const float Far = FMath::Abs((Index + 0.5f) / Steps * 2.f - 1.f); // 0 centro, 1 borde
		const FLinearColor Color = Far < 0.2f ? Style.Green
			: Far < 0.52f ? FMath::Lerp(Style.Green, Style.Cheese, (Far - 0.2f) / 0.32f)
			: FMath::Lerp(Style.Cheese, Style.Red, (Far - 0.52f) / 0.48f);
		FSlateDrawElement::MakeBox(OutDrawElements, LayerId, AllottedGeometry.ToPaintGeometry(FVector2f(Cell + 0.5f, BarHeight), FSlateLayoutTransform(FVector2f(Index * Cell, Top))), &Style.White, ESlateDrawEffect::None, Color);
	}
	const float PinWidth = 12.f, X = Width / 2.f + FMath::Clamp(Value.Get(0.f), -1.f, 1.f) * (Width / 2.f) - PinWidth / 2.f;
	FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 1, AllottedGeometry.ToPaintGeometry(FVector2f(PinWidth, Height), FSlateLayoutTransform(FVector2f(X, 0.f))), &Style.White, ESlateDrawEffect::None, Style.Deep);
	FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 2, AllottedGeometry.ToPaintGeometry(FVector2f(PinWidth - 5.f, Height - 5.f), FSlateLayoutTransform(FVector2f(X + 2.5f, 2.5f))), &Style.White, ESlateDrawEffect::None, FLinearColor::White);
	return LayerId + 2;
}

// ---------- carga del salto ----------
void SRCChargeRing::Construct(const FArguments& InArgs)
{
	Position = InArgs._Position;
	Charge = InArgs._Charge;
	ForceVolatile(true);
}

FVector2D SRCChargeRing::ComputeDesiredSize(float LayoutScaleMultiplier) const { return FVector2D::ZeroVector; }

int32 SRCChargeRing::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	const float Amount = Charge.Get(-1.f);
	if (Amount < 0.f) return LayerId;
	const FRCStyle& Style = FRCStyle::Get();
	const FVector2D Fraction = Position.Get(FVector2D(0.5, 0.5));
	const float CenterX = static_cast<float>(Fraction.X * AllottedGeometry.GetLocalSize().X), CenterY = static_cast<float>(Fraction.Y * AllottedGeometry.GetLocalSize().Y);
	constexpr float Radius = 36.f;
	const auto DrawArc = [&](float Part, int32 Layer, const FLinearColor& Color, float Thickness)
	{
		const int32 Count = FMath::Max(1, FMath::CeilToInt32(Part * 48.f));
		TArray<FVector2f> Points;
		for (int32 Index = 0; Index <= Count; ++Index)
		{
			const float Angle = Part * 2.f * UE_PI * Index / Count - UE_PI / 2.f;
			Points.Add(FVector2f(CenterX + FMath::Cos(Angle) * Radius, CenterY + FMath::Sin(Angle) * Radius));
		}
		FSlateDrawElement::MakeLines(OutDrawElements, Layer, AllottedGeometry.ToPaintGeometry(), Points, ESlateDrawEffect::None, Color, true, Thickness);
	};
	DrawArc(1.f, LayerId, Style.Deep.CopyWithNewOpacity(0.75f), 15.f);
	if (Amount > 0.01f) DrawArc(FMath::Min(Amount, 1.f), LayerId + 1, Style.Cheese, 9.f);
	return LayerId + 1;
}

// ---------- números de los jugadores ----------
void SRCPlayerTags::Construct(const FArguments& InArgs)
{
	Position = InArgs._Position;
	Colors = InArgs._Colors;
	ForceVolatile(true);
}

int32 SRCPlayerTags::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	const FRCStyle& Style = FRCStyle::Get();
	const FSlateFontInfo Font = FRCStyle::Font(24, true);
	const TSharedRef<FSlateFontMeasure> Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
	constexpr float Size = 50.f, Tail = 24.f;
	for (int32 Player = 0; Player < Colors.Num(); ++Player)
	{
		FVector2D Fraction;
		if (!Position || !Position(Player, Fraction)) continue;
		const FVector2f At(static_cast<float>(Fraction.X * AllottedGeometry.GetLocalSize().X), static_cast<float>(Fraction.Y * AllottedGeometry.GetLocalSize().Y));
		const int32 Layer = LayerId + Player * 3; // cada número entero encima del anterior
		FSlateDrawElement::MakeRotatedBox(OutDrawElements, Layer, AllottedGeometry.ToPaintGeometry(FVector2f(Tail, Tail), FSlateLayoutTransform(At + FVector2f(-Tail / 2, Size * 0.5f - Tail * 0.62f))),
			&Style.White, ESlateDrawEffect::None, UE_PI / 4, TOptional<FVector2f>(), FSlateDrawElement::RelativeToElement, Colors[Player]);
		FSlateDrawElement::MakeBox(OutDrawElements, Layer + 1, AllottedGeometry.ToPaintGeometry(FVector2f(Size, Size), FSlateLayoutTransform(At - FVector2f(Size / 2, Size / 2))), &Style.Dot, ESlateDrawEffect::None, Colors[Player]);
		const FString Text = FString::FromInt(Player + 1);
		const FVector2f Box(Measure->Measure(Text, Font));
		FSlateDrawElement::MakeText(OutDrawElements, Layer + 2, AllottedGeometry.ToPaintGeometry(Box, FSlateLayoutTransform(At - Box / 2)), Text, Font, ESlateDrawEffect::None, Style.Deep);
	}
	return LayerId + Colors.Num() * 3;
}