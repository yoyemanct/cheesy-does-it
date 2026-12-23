#pragma once

#include "CoreMinimal.h"
#include "Widgets/SLeafWidget.h"

// Barra de equilibrio: verde al centro, rojo en los bordes, y la aguja. Value va de -1 a 1.
class SRCBalanceBar : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SRCBalanceBar) {}
		SLATE_ATTRIBUTE(float, Value)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;
	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override;

private:
	TAttribute<float> Value;
};

// Número de cada jugador sobre su ratón. Ocupa toda la pantalla; Position da la fracción de 0 a 1, o falso si no se dibuja.
class SRCPlayerTags : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SRCPlayerTags) {}
		SLATE_ARGUMENT(TFunction<bool(int32, FVector2D&)>, Position)
		SLATE_ARGUMENT(TArray<FLinearColor>, Colors)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;
	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override { return FVector2D::ZeroVector; }

private:
	TFunction<bool(int32, FVector2D&)> Position;
	TArray<FLinearColor> Colors;
};

// Anillo de carga del salto. Ocupa toda la pantalla y se dibuja en Position (fracción de 0 a 1). Charge < 0 lo oculta.
class SRCChargeRing : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SRCChargeRing) {}
		SLATE_ATTRIBUTE(FVector2D, Position)
		SLATE_ATTRIBUTE(float, Charge)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;
	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override;

private:
	TAttribute<FVector2D> Position;
	TAttribute<float> Charge;
};
