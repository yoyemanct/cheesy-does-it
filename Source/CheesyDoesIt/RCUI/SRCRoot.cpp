#include "RCUI/SRCRoot.h"

#include "Engine/Engine.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/GameUserSettings.h"
#include "InputCoreTypes.h"
#include "Kismet/KismetSystemLibrary.h"
#include "RCGame/RCDuelActor.h"
#include "RCGame/RCGameMode.h"
#include "RCGame/RCSaveGame.h"
#include "RCUI/RCStyle.h"
#include "RCUI/SRCMeters.h"
#include "Styling/StyleDefaults.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SDPIScaler.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

static constexpr float RCMenuWidth = 640.f;   // en unidades de una pantalla de 1080 de alto

static TSharedRef<STextBlock> RCLabel(const TAttribute<FText>& Text, int32 Size, const FLinearColor& Color, bool bTitle = false)
{
	return SNew(STextBlock).Text(Text).Font(FRCStyle::Font(Size, bTitle)).ColorAndOpacity(FSlateColor(Color));
}

static TAttribute<FText> RCDynamic(TFunction<FText()> Source)
{
	return TAttribute<FText>::CreateLambda([Source]() { return Source(); });
}

// ---------- piezas ----------
bool SRCRoot::InMode(ERCMode Mode) const { return Game.IsValid() && Game->GetMode() == Mode; }

bool SRCRoot::InDuel() const { return Game.IsValid() && Game->GetDuel(); }

float SRCRoot::UiScale() const
{
	const FVector2D Size = GetTickSpaceGeometry().GetLocalSize();
	return Size.X < 1 || Size.Y < 1 ? 1.f : static_cast<float>(FMath::Max(0.4, FMath::Min(Size.X / 1600.0, Size.Y / 1080.0)));
}

double SRCRoot::MenuFraction() const
{
	const FVector2D Size = GetTickSpaceGeometry().GetLocalSize();
	return Size.X < 1 ? 0.0 : FMath::Min(0.5, RCMenuWidth * UiScale() / Size.X);
}

TSharedRef<SWidget> SRCRoot::Focusable(const TSharedRef<SButton>& Target)
{
	const TWeakPtr<SButton> Weak = Target;
	return SNew(SBorder)
		.BorderImage(&FRCStyle::Get().Focus)
		.BorderBackgroundColor_Lambda([Weak]()
		{
			const TSharedPtr<SButton> Pinned = Weak.Pin();
			return FSlateColor(Pinned.IsValid() && Pinned->HasAnyUserFocus().IsSet() ? FLinearColor::White : FLinearColor::Transparent);
		})
		.Padding(FMargin(3))
		[
			Target
		];
}

TSharedRef<SWidget> SRCRoot::Button(const TAttribute<FText>& Label, TFunction<void()> Action, EKind Kind, TSharedPtr<SButton>* OutButton)
{
	const FRCStyle& Style = FRCStyle::Get();
	const bool bMain = Kind == EKind::Main;
	const TSharedRef<SButton> Result = SNew(SButton)
		.ButtonStyle(bMain ? &Style.Main : &Style.Option)
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		.OnClicked_Lambda([this, Action]()
		{
			if (Game.IsValid()) Game->ButtonSound();
			Action();
			return FReply::Handled();
		})
		[
			RCLabel(Label, bMain ? 26 : 16, bMain ? Style.Deep : Style.Cream, bMain)
		];
	if (OutButton) *OutButton = Result;
	return Focusable(Result);
}

TSharedRef<SWidget> SRCRoot::Choice(TFunction<FText()> Label, TFunction<FText()> Hint, TFunction<bool()> Selected, TFunction<void()> Action)
{
	const FRCStyle& Style = FRCStyle::Get();
	const auto TextColor = [Selected]() { return FSlateColor(Selected() ? FRCStyle::Get().Deep : FRCStyle::Get().Cream); };
	const TSharedRef<SVerticalBox> Lines = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(STextBlock).Text(RCDynamic(Label)).Font(FRCStyle::Font(16)).ColorAndOpacity_Lambda(TextColor)
		];
	if (Hint)
	{
		Lines->AddSlot().AutoHeight()
		[
			SNew(STextBlock).Text(RCDynamic(Hint)).Font(FRCStyle::Font(12)).ColorAndOpacity_Lambda(TextColor)
		];
	}
	// pincel blanco teñido: así el color cambia al elegir sin rehacer el botón
	return Focusable(SNew(SButton)
		.ButtonStyle(&Style.Plain)
		.ButtonColorAndOpacity_Lambda([Selected]() { return FSlateColor(Selected() ? FRCStyle::Get().Cream : FRCStyle::Get().Wax2); })
		.OnClicked_Lambda([this, Action]()
		{
			if (Game.IsValid()) Game->ButtonSound();
			Action();
			return FReply::Handled();
		})
		[
			Lines
		]);
}

TSharedRef<SWidget> SRCRoot::Grid(const TArray<TSharedRef<SWidget>>& Items, int32 Columns)
{
	const TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox);
	for (int32 First = 0; First < Items.Num(); First += Columns)
	{
		const TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
		for (int32 Column = 0; Column < Columns; ++Column)
		{
			const int32 Index = First + Column;
			Row->AddSlot().FillWidth(1.f).Padding(2)
			[
				Items.IsValidIndex(Index) ? Items[Index] : SNullWidget::NullWidget
			];
		}
		Rows->AddSlot().AutoHeight()[Row];
	}
	return Rows;
}

TSharedRef<SWidget> SRCRoot::Section(const FText& Title, const TSharedRef<SWidget>& Content)
{
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(5, 0, 0, 4)[RCLabel(Title, 15, FRCStyle::Get().Cream)]
		+ SVerticalBox::Slot().AutoHeight()[Content];
}

TSharedRef<SWidget> SRCRoot::Stepper(const FText& Label, TFunction<FText()> Current, TFunction<void(int32)> Change, TSharedPtr<SButton>* OutButton)
{
	const FRCStyle& Style = FRCStyle::Get();
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[RCLabel(Label, 16, Style.Cream)]
		+ SHorizontalBox::Slot().AutoWidth()[Button(FText::FromString(TEXT("<")), [Change]() { Change(-1); }, EKind::Option, OutButton)]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(190).HAlign(HAlign_Center)[RCLabel(RCDynamic(Current), 16, Style.Cheese)]
		]
		+ SHorizontalBox::Slot().AutoWidth()[Button(FText::FromString(TEXT(">")), [Change]() { Change(1); })];
}

TSharedRef<SWidget> SRCRoot::StatRow(const FText& Label, TFunction<FText()> Current)
{
	const FRCStyle& Style = FRCStyle::Get();
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.f)[RCLabel(Label, 18, Style.Cream)]
		+ SHorizontalBox::Slot().AutoWidth()[RCLabel(RCDynamic(Current), 18, Style.Cheese)];
}

TSharedRef<SWidget> SRCRoot::Dialog(const TSharedRef<SWidget>& Content)
{
	const FRCStyle& Style = FRCStyle::Get();
	return SNew(SBorder)
		.BorderImage(&Style.White)
		.BorderBackgroundColor(FSlateColor(Style.Deep.CopyWithNewOpacity(0.5f)))
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(600)
			[
				SNew(SBorder).BorderImage(&Style.Card).Padding(FMargin(34))[Content]
			]
		];
}

// ---------- pantallas ----------
void SRCRoot::Construct(const FArguments& InArgs)
{
	Game = InArgs._Game;
	SetCanTick(true);
	SetVisibility(TAttribute<EVisibility>::CreateLambda([this]() { return InMode(ERCMode::Play) ? EVisibility::HitTestInvisible : EVisibility::Visible; }));
	const auto ShowIf = [](bool bShow) { return bShow ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed; };

	ChildSlot
	[
		SNew(SDPIScaler).DPIScale_Lambda([this]() { return UiScale(); })
		[
			SNew(SOverlay)
			+ SOverlay::Slot()
			[
				SNew(SBox).Visibility_Lambda([this, ShowIf]() { return ShowIf(!InMode(ERCMode::Menu) && !InDuel()); })[BuildHud()]
			]
			+ SOverlay::Slot()
			[
				SNew(SBox).Visibility_Lambda([this, ShowIf]() { return ShowIf(!InMode(ERCMode::Menu) && InDuel()); })[BuildDuelHud()]
			]
			+ SOverlay::Slot()
			[
				SNew(SBorder)
				.BorderImage(&FRCStyle::Get().White)
				.BorderBackgroundColor_Lambda([this]() { return FSlateColor(FRCStyle::Get().Deep.CopyWithNewOpacity(Game.IsValid() ? Game->FadeOpacity() : 0.f)); })
				.Visibility_Lambda([this]() { return Game.IsValid() && Game->FadeOpacity() > 0.f ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			]
			+ SOverlay::Slot().HAlign(HAlign_Left)
			[
				SNew(SBox).WidthOverride(RCMenuWidth).Visibility_Lambda([this, ShowIf]() { return ShowIf(InMode(ERCMode::Menu) && !bSettings); })[BuildMenu()]
			]
			+ SOverlay::Slot()
			[
				SNew(SBox).Visibility_Lambda([this, ShowIf]() { return ShowIf(InMode(ERCMode::Pause) && !bSettings); })[BuildPause()]
			]
			+ SOverlay::Slot()
			[
				SNew(SBox).Visibility_Lambda([this, ShowIf]() { return ShowIf(InMode(ERCMode::End) && !InDuel()); })[BuildEnd()]
			]
			+ SOverlay::Slot()
			[
				SNew(SBox).Visibility_Lambda([this, ShowIf]() { return ShowIf(InMode(ERCMode::End) && InDuel()); })[BuildDuelEnd()]
			]
			+ SOverlay::Slot()
			[
				SNew(SBox).Visibility_Lambda([this, ShowIf]() { return ShowIf(bSettings); })[BuildSettings()]
			]
		]
	];
}

TSharedRef<SWidget> SRCRoot::BuildHud()
{
	const FRCStyle& Style = FRCStyle::Get();
	const auto Hint = [&Style](const FText& Key, const FText& What)
	{
		return SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[RCLabel(Key, 13, Style.Cheese)]
			+ SHorizontalBox::Slot().AutoWidth().Padding(6, 0, 20, 0)[RCLabel(What, 13, Style.Cream)];
	};
	const auto Pill = [&Style](const TSharedRef<SWidget>& Content) { return SNew(SBorder).BorderImage(&Style.Pill).Padding(FMargin(16, 10))[Content]; };

	return SNew(SOverlay)
		+ SOverlay::Slot()
		[
			SNew(SRCChargeRing)
			.Position_Lambda([this]()
			{
				FVector2D At(0.5, 0.5);
				float Amount = 0.f;
				if (Game.IsValid()) Game->ChargeRing(At, Amount);
				return At;
			})
			.Charge_Lambda([this]()
			{
				FVector2D At;
				float Amount = -1.f;
				return Game.IsValid() && Game->ChargeRing(At, Amount) ? Amount : -1.f;
			})
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(20)
		[
			Pill(SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[RCLabel(FText::FromString(TEXT("Q")), 16, Style.Cream)]
				+ SHorizontalBox::Slot().AutoWidth().Padding(14, 0)
				[
					SNew(SRCBalanceBar).Value_Lambda([this]()
					{
						const rc::Sim* Sim = Game.IsValid() ? Game->GetSim() : nullptr;
						return Sim ? static_cast<float>(Sim->Phi / Sim->LeanLimit()) : 0.f;
					})
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[RCLabel(FText::FromString(TEXT("E")), 16, Style.Cream)])
		]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(20)
		[
			Pill(SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)
				[
					RCLabel(RCDynamic([this]()
					{
						const rc::Sim* Sim = Game.IsValid() ? Game->GetSim() : nullptr;
						return RCNames::Time(Sim ? Sim->Time : 0.0);
					}), 26, Style.Cream)
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)
				[
					RCLabel(RCDynamic([this]()
					{
						return FText::Format(NSLOCTEXT("CheesyDoesIt", "BitsHud", "Quesitos {0}/{1}"), Game.IsValid() ? Game->BitsTaken() : 0, Game.IsValid() ? Game->BitsTotal() : 0);
					}), 15, Style.Cheese)
				])
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0, 230, 0, 0)
		[
			BuildMessage()
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(20)
		[
			SNew(SBox)
			.Visibility_Lambda([this]()
			{
				const rc::Sim* Sim = Game.IsValid() ? Game->GetSim() : nullptr;
				return InMode(ERCMode::Play) && Sim && Sim->Time < 15 ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
			})
			[
				Pill(SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth()[Hint(NSLOCTEXT("CheesyDoesIt", "KeyGo", "W"), NSLOCTEXT("CheesyDoesIt", "HintGo", "Rodar"))]
					+ SHorizontalBox::Slot().AutoWidth()[Hint(NSLOCTEXT("CheesyDoesIt", "KeyTurn", "A D"), NSLOCTEXT("CheesyDoesIt", "HintTurn", "Girar"))]
					+ SHorizontalBox::Slot().AutoWidth()[Hint(NSLOCTEXT("CheesyDoesIt", "KeyBrake", "S"), NSLOCTEXT("CheesyDoesIt", "HintBrake", "Frenar y volver"))]
					+ SHorizontalBox::Slot().AutoWidth()[Hint(NSLOCTEXT("CheesyDoesIt", "KeyJump", "Espacio"), NSLOCTEXT("CheesyDoesIt", "HintJump", "Mantén y suelta para saltar"))]
					+ SHorizontalBox::Slot().AutoWidth()[Hint(NSLOCTEXT("CheesyDoesIt", "KeyLean", "Q E"), NSLOCTEXT("CheesyDoesIt", "HintLean", "Equilibrio"))]
					+ SHorizontalBox::Slot().AutoWidth()[Hint(NSLOCTEXT("CheesyDoesIt", "KeyCamera", "C"), NSLOCTEXT("CheesyDoesIt", "HintCamera", "Cámara"))]
					+ SHorizontalBox::Slot().AutoWidth()[Hint(NSLOCTEXT("CheesyDoesIt", "KeyRetry", "F"), NSLOCTEXT("CheesyDoesIt", "HintRetry", "Reintentar"))])
			]
		];
}

TSharedRef<SWidget> SRCRoot::BuildMessage()
{
	// la transparencia va en el borde para que afecte también al contorno de las letras
	return SNew(SBorder)
		.BorderImage(FStyleDefaults::GetNoBrush())
		.ColorAndOpacity_Lambda([this]() { return FLinearColor(1.f, 1.f, 1.f, Game.IsValid() ? Game->MessageOpacity() : 0.f); })
		[
			SNew(STextBlock)
			.Text(RCDynamic([this]() { return Game.IsValid() ? Game->Message() : FText::GetEmpty(); }))
			.Font(FRCStyle::OutlinedFont(44))
			.ColorAndOpacity(FSlateColor(FLinearColor::White))
		];
}

TSharedRef<SWidget> SRCRoot::BuildDuelHud()
{
	const FRCStyle& Style = FRCStyle::Get();
	TArray<FLinearColor> Colors;
	const TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
	for (int32 Player = 0; Player < ARCDuelActor::MaxPlayers; ++Player)
	{
		const FLinearColor Color = ARCDuelActor::PlayerColor(Player);
		Colors.Add(Color);
		const TSharedRef<SHorizontalBox> Line = SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				SNew(SBox).WidthOverride(38).HeightOverride(38)
				[
					SNew(SBorder).BorderImage(&Style.Dot).BorderBackgroundColor(FSlateColor(Color)).Padding(0).HAlign(HAlign_Center).VAlign(VAlign_Center)
					[
						RCLabel(FText::AsNumber(Player + 1), 17, Style.Deep, true)
					]
				]
			];
		for (int32 Point = 0; Point < 5; ++Point)
		{
			Line->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(Point ? 7 : 14, 0, 0, 0)
			[
				SNew(SBox).WidthOverride(17).HeightOverride(17)
				[
					SNew(SBorder).BorderImage(&Style.Dot).BorderBackgroundColor_Lambda([this, Player, Point, Color]()
					{
						const bool bWon = InDuel() && Player < Game->GetDuel()->Count() && Game->GetDuel()->Points(Player) > Point;
						return FSlateColor(bWon ? Color : FLinearColor(1.f, 1.f, 1.f, 0.16f));
					})
				]
			];
		}
		// a la derecha, "x2" si su próximo punto vale doble; si no, si lo lleva la máquina
		Line->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(10, 0, 0, 0)
		[
			SNew(SBox).WidthOverride(44).HAlign(HAlign_Center)
			[
				SNew(STextBlock).Font(FRCStyle::Font(15, true))
				.Text_Lambda([this, Player]()
				{
					if (!InDuel() || Player >= Game->GetDuel()->Count()) return FText::GetEmpty();
					return Game->GetDuel()->IsDouble(Player) ? FText::FromString(TEXT("x2")) : Game->GetDuel()->IsBot(Player) ? FText::FromString(TEXT("CPU")) : FText::GetEmpty();
				})
				.ColorAndOpacity_Lambda([this, Player]()
				{
					const bool bDouble = InDuel() && Player < Game->GetDuel()->Count() && Game->GetDuel()->IsDouble(Player);
					return FSlateColor(bDouble ? FRCStyle::Get().Cheese : FRCStyle::Get().Cream.CopyWithNewOpacity(0.6f));
				})
			]
		];
		Row->AddSlot().AutoWidth().Padding(9, 0)
		[
			SNew(SBox).Visibility_Lambda([this, Player]() { return InDuel() && Player < Game->GetDuel()->Count() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			[
				SNew(SBorder).BorderImage(&Style.Dot).BorderBackgroundColor(FSlateColor(FLinearColor::Transparent)).Padding(0)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[SNew(SBorder).BorderImage(&Style.Pill).Padding(FMargin(14, 10))[Line]]
					+ SVerticalBox::Slot().AutoHeight().Padding(10, 0)[SNew(SBox).HeightOverride(5)[SNew(SBorder).BorderImage(&Style.White).BorderBackgroundColor(FSlateColor(Color))]]
				]
			]
		];
	}
	const auto Help = [&Style](const FText& Who, const FText& Keys)
	{
		return SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[RCLabel(Who, 13, Style.Cheese)]
			+ SHorizontalBox::Slot().AutoWidth().Padding(6, 0, 22, 0)[RCLabel(Keys, 13, Style.Cream)];
	};
	return SNew(SOverlay)
		+ SOverlay::Slot()
		[
			SNew(SRCPlayerTags).Colors(Colors).Position(TFunction<bool(int32, FVector2D&)>([this](int32 Player, FVector2D& At) { return Game.IsValid() && Game->DuelTag(Player, At); }))
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0, 20)[Row]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0, 190, 0, 0)[BuildMessage()]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(20)
		[
			SNew(SBox).Visibility_Lambda([this]() { return InDuel() && (InMode(ERCMode::Pause) || (Game->GetDuel()->Rules() && Game->GetDuel()->Rules()->T < 9)) ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			[
				SNew(SBorder).BorderImage(&Style.Pill).Padding(FMargin(16, 10))
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth()[Help(NSLOCTEXT("CheesyDoesIt", "DuelOne", "Jugador 1"), NSLOCTEXT("CheesyDoesIt", "DuelOneKeys", "WASD y Espacio"))]
					+ SHorizontalBox::Slot().AutoWidth()[Help(NSLOCTEXT("CheesyDoesIt", "DuelTwoName", "Jugador 2"), NSLOCTEXT("CheesyDoesIt", "DuelTwoKeys", "Flechas y Enter"))]
					+ SHorizontalBox::Slot().AutoWidth()[Help(NSLOCTEXT("CheesyDoesIt", "DuelPads", "Mandos"), NSLOCTEXT("CheesyDoesIt", "DuelPadKeys", "Palanca y A"))]
					+ SHorizontalBox::Slot().AutoWidth()[RCLabel(NSLOCTEXT("CheesyDoesIt", "DuelGoal", "Salta por un arco encendido. Gana quien llegue a 5."), 13, Style.Cream)]
				]
			]
		];
}

TSharedRef<SWidget> SRCRoot::BuildDuelEnd()
{
	const FRCStyle& Style = FRCStyle::Get();
	const TSharedRef<SVerticalBox> Lines = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 14)
		[
			RCLabel(RCDynamic([this]()
			{
				const rc::Duel* Rules = InDuel() ? Game->GetDuel()->Rules() : nullptr;
				return FText::Format(NSLOCTEXT("CheesyDoesIt", "DuelWinner", "¡Gana el jugador {0}!"), Rules ? Rules->Winner + 1 : 0);
			}), 36, Style.Cheese, true)
		];
	for (int32 Player = 0; Player < ARCDuelActor::MaxPlayers; ++Player)
	{
		Lines->AddSlot().AutoHeight().Padding(0, 4)
		[
			SNew(SBox).Visibility_Lambda([this, Player]() { return InDuel() && Player < Game->GetDuel()->Count() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			[
				StatRow(FText::Format(NSLOCTEXT("CheesyDoesIt", "DuelPlayer", "Jugador {0}"), Player + 1),
					[this, Player]() { return FText::AsNumber(InDuel() && Player < Game->GetDuel()->Count() ? Game->GetDuel()->Points(Player) : 0); })
			]
		];
	}
	Lines->AddSlot().AutoHeight().Padding(0, 16, 0, 10)[Button(NSLOCTEXT("CheesyDoesIt", "Rematch", "Revancha"), [this]() { if (Game.IsValid()) Game->StartRun(); }, EKind::Main, &RematchButton)];
	Lines->AddSlot().AutoHeight()[Button(NSLOCTEXT("CheesyDoesIt", "Menu", "Menú"), [this]() { if (Game.IsValid()) Game->ToMenu(); })];
	return Dialog(Lines);
}

TSharedRef<SWidget> SRCRoot::BuildMenu()
{
	const FRCStyle& Style = FRCStyle::Get();
	TArray<TSharedRef<SWidget>> Levels, Wheels, Mice, Modes;
	for (int32 Index = 0; Index < RCNames::LevelCount; ++Index)
	{
		Levels.Add(Choice([Index]() { return RCNames::LevelName(Index); },
			[this, Index]()
			{
				const double Best = Game.IsValid() ? Game->BestTime(Index) : -1.0;
				return Best < 0 ? RCNames::LevelHint(Index) : FText::Format(NSLOCTEXT("CheesyDoesIt", "BestShort", "Récord {0}"), RCNames::Time(Best));
			},
			[this, Index]() { return Game.IsValid() && Game->GetSave() && Game->GetSave()->LevelIndex == Index; },
			[this, Index]() { if (Game.IsValid()) Game->ChooseLevel(Index); }));
	}
	for (int32 Index = 0; Index < RCNames::WheelCount; ++Index)
	{
		Wheels.Add(Choice([Index]() { return RCNames::WheelName(Index); }, [Index]() { return RCNames::WheelHint(Index); },
			[this, Index]() { return Game.IsValid() && Game->GetSave() && Game->GetSave()->WheelIndex == Index; },
			[this, Index]() { if (Game.IsValid()) Game->ChooseWheel(Index); }));
	}
	for (int32 Index = 0; Index < RCNames::MouseCount; ++Index)
	{
		Mice.Add(Choice([Index]() { return RCNames::MouseName(Index); }, nullptr,
			[this, Index]() { return Game.IsValid() && Game->GetSave() && Game->GetSave()->MouseIndex == Index; },
			[this, Index]() { if (Game.IsValid()) Game->ChooseMouse(Index); }));
	}
	for (const bool bEasy : {true, false})
	{
		Modes.Add(Choice(
			[bEasy]() { return bEasy ? NSLOCTEXT("CheesyDoesIt", "Assisted", "Asistido") : NSLOCTEXT("CheesyDoesIt", "Real", "Real"); },
			[bEasy]() { return bEasy ? NSLOCTEXT("CheesyDoesIt", "AssistedHint", "Perdona más") : NSLOCTEXT("CheesyDoesIt", "RealHint", "Usa Q y E o te caes"); },
			[this, bEasy]() { return Game.IsValid() && Game->GetSave() && Game->GetSave()->bEasy == bEasy; },
			[this, bEasy]() { if (Game.IsValid()) Game->ChooseEasy(bEasy); }));
	}

	TArray<TSharedRef<SWidget>> Friends;
	for (int32 Players = 2; Players <= ARCDuelActor::MaxPlayers; ++Players)
	{
		Friends.Add(Button(FText::Format(NSLOCTEXT("CheesyDoesIt", "PlayersCount", "{0} jugadores"), Players), [this, Players]() { if (Game.IsValid()) Game->StartDuel(Players); }));
	}

	const FMargin Gap(0, 7);
	return SNew(SBorder)
		.BorderImage(&Style.WaxPanel)
		.VAlign(VAlign_Center)
		.Padding(FMargin(44, 20))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[RCLabel(NSLOCTEXT("CheesyDoesIt", "Title", "Cheesy Does It"), 50, Style.Cheese, true)]
			+ SVerticalBox::Slot().AutoHeight().Padding(5, 2, 0, 9)[RCLabel(NSLOCTEXT("CheesyDoesIt", "Tagline", "Lleva a Miga hasta la meta sin que se caiga del queso."), 14, Style.Cream)]
			+ SVerticalBox::Slot().AutoHeight().Padding(Gap)[Section(NSLOCTEXT("CheesyDoesIt", "Level", "Nivel"), Grid(Levels, 2))]
			+ SVerticalBox::Slot().AutoHeight().Padding(Gap)[Section(NSLOCTEXT("CheesyDoesIt", "Wheel", "Rueda"), Grid(Wheels, 2))]
			+ SVerticalBox::Slot().AutoHeight().Padding(Gap)[Section(NSLOCTEXT("CheesyDoesIt", "Mouse", "Ratón"), Grid(Mice, 3))]
			+ SVerticalBox::Slot().AutoHeight().Padding(Gap)[Section(NSLOCTEXT("CheesyDoesIt", "Balance", "Equilibrio"), Grid(Modes, 2))]
			+ SVerticalBox::Slot().AutoHeight().Padding(Gap)[Button(NSLOCTEXT("CheesyDoesIt", "Play", "Jugar"), [this]() { if (Game.IsValid()) Game->StartRun(); }, EKind::Main, &PlayButton)]
			+ SVerticalBox::Slot().AutoHeight().Padding(Gap)[Section(NSLOCTEXT("CheesyDoesIt", "Friends", "Con amigos, en la misma pantalla"), Grid(Friends, 3))]
			+ SVerticalBox::Slot().AutoHeight()
			[
				Grid({Button(NSLOCTEXT("CheesyDoesIt", "Settings", "Ajustes"), [this]() { OpenSettings(); }),
					Button(NSLOCTEXT("CheesyDoesIt", "Quit", "Salir"), [this]() { if (Game.IsValid()) Game->Quit(); })}, 2)
			]
		];
}

TSharedRef<SWidget> SRCRoot::BuildPause()
{
	return Dialog(SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 18)[RCLabel(NSLOCTEXT("CheesyDoesIt", "Paused", "Pausa"), 36, FRCStyle::Get().Cheese, true)]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 10)[Button(NSLOCTEXT("CheesyDoesIt", "Resume", "Seguir"), [this]() { if (Game.IsValid()) Game->Resume(); }, EKind::Main, &ResumeButton)]
		+ SVerticalBox::Slot().AutoHeight()
		[
			Grid({Button(NSLOCTEXT("CheesyDoesIt", "StartOver", "Empezar de nuevo"), [this]() { if (Game.IsValid()) Game->StartRun(); }),
				Button(NSLOCTEXT("CheesyDoesIt", "Settings", "Ajustes"), [this]() { OpenSettings(); }),
				Button(NSLOCTEXT("CheesyDoesIt", "Menu", "Menú"), [this]() { if (Game.IsValid()) Game->ToMenu(); }),
				Button(NSLOCTEXT("CheesyDoesIt", "Quit", "Salir"), [this]() { if (Game.IsValid()) Game->Quit(); })}, 2)
		]);
}

TSharedRef<SWidget> SRCRoot::BuildEnd()
{
	const FMargin Gap(0, 4);
	return Dialog(SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 14)
		[
			RCLabel(RCDynamic([this]()
			{
				return Game.IsValid() && Game->IsRecord() && Game->PreviousBest() >= 0 ? NSLOCTEXT("CheesyDoesIt", "NewRecord", "¡Nuevo récord!") : NSLOCTEXT("CheesyDoesIt", "Arrived", "¡Llegaste!");
			}), 36, FRCStyle::Get().Cheese, true)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(Gap)[StatRow(NSLOCTEXT("CheesyDoesIt", "Time", "Tiempo"), [this]() { return RCNames::Time(Game.IsValid() && Game->GetSim() ? Game->GetSim()->Time : 0.0); })]
		+ SVerticalBox::Slot().AutoHeight().Padding(Gap)[StatRow(NSLOCTEXT("CheesyDoesIt", "BestTime", "Mejor tiempo"), [this]() { return RCNames::Time(Game.IsValid() && Game->GetSave() ? Game->BestTime(Game->GetSave()->LevelIndex) : 0.0); })]
		+ SVerticalBox::Slot().AutoHeight().Padding(Gap)[StatRow(NSLOCTEXT("CheesyDoesIt", "Bits", "Quesitos"), [this]() { return FText::Format(FText::FromString(TEXT("{0}/{1}")), Game.IsValid() ? Game->BitsTaken() : 0, Game.IsValid() ? Game->BitsTotal() : 0); })]
		+ SVerticalBox::Slot().AutoHeight().Padding(Gap)[StatRow(NSLOCTEXT("CheesyDoesIt", "Falls", "Caídas"), [this]() { return FText::AsNumber(Game.IsValid() && Game->GetSim() ? Game->GetSim()->Falls : 0); })]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 16, 0, 10)
		[
			Button(RCDynamic([this]()
			{
				const bool bLast = Game.IsValid() && Game->GetSave() && Game->GetSave()->LevelIndex + 1 >= RCNames::LevelCount;
				return bLast ? NSLOCTEXT("CheesyDoesIt", "BackToFirst", "Volver al primero") : NSLOCTEXT("CheesyDoesIt", "NextLevel", "Siguiente nivel");
			}), [this]() { if (Game.IsValid()) Game->NextLevel(); }, EKind::Main, &NextButton)
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			Grid({Button(NSLOCTEXT("CheesyDoesIt", "Again", "Repetir nivel"), [this]() { if (Game.IsValid()) Game->StartRun(); }),
				Button(NSLOCTEXT("CheesyDoesIt", "Menu", "Menú"), [this]() { if (Game.IsValid()) Game->ToMenu(); })}, 2)
		]);
}

TSharedRef<SWidget> SRCRoot::BuildSettings()
{
	const FMargin Gap(0, 4);
	const auto Volume = [this](int32 Which)
	{
		return [this, Which]()
		{
			const URCSaveGame* Save = Game.IsValid() ? Game->GetSave() : nullptr;
			const float Amount = !Save ? 0.f : Which == 0 ? Save->MasterVolume : Which == 1 ? Save->MusicVolume : Save->SfxVolume;
			return FText::AsPercent(Amount);
		};
	};
	const auto Change = [this](int32 Which) { return [this, Which](int32 Step) { if (Game.IsValid()) Game->ChangeVolume(Which, Step); }; };

	return Dialog(SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 14)[RCLabel(NSLOCTEXT("CheesyDoesIt", "Settings", "Ajustes"), 36, FRCStyle::Get().Cheese, true)]
		+ SVerticalBox::Slot().AutoHeight().Padding(Gap)[Stepper(NSLOCTEXT("CheesyDoesIt", "MasterVolume", "Volumen"), Volume(0), Change(0), &SettingsButton)]
		+ SVerticalBox::Slot().AutoHeight().Padding(Gap)[Stepper(NSLOCTEXT("CheesyDoesIt", "MusicVolume", "Música"), Volume(1), Change(1))]
		+ SVerticalBox::Slot().AutoHeight().Padding(Gap)[Stepper(NSLOCTEXT("CheesyDoesIt", "SfxVolume", "Efectos"), Volume(2), Change(2))]
		+ SVerticalBox::Slot().AutoHeight().Padding(Gap)
		[
			Stepper(NSLOCTEXT("CheesyDoesIt", "Resolution", "Resolución"),
				[this]()
				{
					return Resolutions.IsValidIndex(Graphics.Resolution) ? FText::FromString(FString::Printf(TEXT("%d x %d"), Resolutions[Graphics.Resolution].X, Resolutions[Graphics.Resolution].Y)) : FText::GetEmpty();
				},
				[this](int32 Step) { Graphics.Resolution = FMath::Clamp(Graphics.Resolution + Step, 0, FMath::Max(0, Resolutions.Num() - 1)); })
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(Gap)
		[
			Stepper(NSLOCTEXT("CheesyDoesIt", "WindowMode", "Pantalla"),
				[this]()
				{
					return Graphics.Window == 0 ? NSLOCTEXT("CheesyDoesIt", "Fullscreen", "Completa") : Graphics.Window == 1 ? NSLOCTEXT("CheesyDoesIt", "Borderless", "Sin bordes") : NSLOCTEXT("CheesyDoesIt", "Windowed", "Ventana");
				},
				[this](int32 Step) { Graphics.Window = (Graphics.Window + Step + 3) % 3; })
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(Gap)
		[
			Stepper(NSLOCTEXT("CheesyDoesIt", "Quality", "Calidad"),
				[this]()
				{
					switch (Graphics.Quality)
					{
					case 0: return NSLOCTEXT("CheesyDoesIt", "QualityLow", "Baja");
					case 1: return NSLOCTEXT("CheesyDoesIt", "QualityMedium", "Media");
					case 2: return NSLOCTEXT("CheesyDoesIt", "QualityHigh", "Alta");
					default: return NSLOCTEXT("CheesyDoesIt", "QualityEpic", "Épica");
					}
				},
				[this](int32 Step) { Graphics.Quality = FMath::Clamp(Graphics.Quality + Step, 0, 3); })
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(Gap)
		[
			Stepper(NSLOCTEXT("CheesyDoesIt", "VSync", "Sincronía vertical"),
				[this]() { return Graphics.bVSync ? NSLOCTEXT("CheesyDoesIt", "Yes", "Sí") : NSLOCTEXT("CheesyDoesIt", "No", "No"); },
				[this](int32) { Graphics.bVSync = !Graphics.bVSync; })
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 14, 0, 0)
		[
			Grid({Button(NSLOCTEXT("CheesyDoesIt", "Apply", "Aplicar imagen"), [this]() { ApplyGraphics(); }),
				Button(NSLOCTEXT("CheesyDoesIt", "Back", "Volver"), [this]() { CloseSettings(); })}, 2)
		]);
}

// ---------- ajustes de imagen ----------
void SRCRoot::ReadGraphics()
{
	UGameUserSettings* User = GEngine ? GEngine->GetGameUserSettings() : nullptr;
	if (!User) return;
	Resolutions.Reset();
	UKismetSystemLibrary::GetSupportedFullscreenResolutions(Resolutions);
	const FIntPoint Current = User->GetScreenResolution();
	Graphics.Resolution = Resolutions.AddUnique(Current);
	const EWindowMode::Type Window = User->GetFullscreenMode();
	Graphics.Window = Window == EWindowMode::Fullscreen ? 0 : Window == EWindowMode::WindowedFullscreen ? 1 : 2;
	const int32 Quality = User->GetOverallScalabilityLevel();
	Graphics.Quality = Quality < 0 ? 3 : FMath::Min(Quality, 3); // -1 = mezcla a medida
	Graphics.bVSync = User->IsVSyncEnabled();
}

void SRCRoot::ApplyGraphics()
{
	UGameUserSettings* User = GEngine ? GEngine->GetGameUserSettings() : nullptr;
	if (!User) return;
	if (Resolutions.IsValidIndex(Graphics.Resolution)) User->SetScreenResolution(Resolutions[Graphics.Resolution]);
	User->SetFullscreenMode(Graphics.Window == 0 ? EWindowMode::Fullscreen : Graphics.Window == 1 ? EWindowMode::WindowedFullscreen : EWindowMode::Windowed);
	User->SetOverallScalabilityLevel(Graphics.Quality);
	User->SetVSyncEnabled(Graphics.bVSync);
	User->ApplySettings(false);
}

void SRCRoot::OpenSettings()
{
	ReadGraphics();
	bSettings = true;
	PendingFocus = SettingsButton;
	PendingFrames = 2;
}

void SRCRoot::CloseSettings()
{
	bSettings = false;
	if (Game.IsValid()) FocusFirst(Game->GetMode());
}

// ---------- foco y teclas ----------
void SRCRoot::FocusFirst(ERCMode Mode)
{
	bSettings = false;
	PendingFocus = Mode == ERCMode::Menu ? PlayButton : Mode == ERCMode::Pause ? ResumeButton : InDuel() ? RematchButton : NextButton;
	PendingFrames = 2; // la pantalla nueva tiene que haberse dibujado antes de poder recibir el foco
}

void SRCRoot::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
	SCompoundWidget::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);
	if (PendingFrames > 0 && --PendingFrames == 0 && !InMode(ERCMode::Play))
	{
		if (const TSharedPtr<SButton> Target = PendingFocus.Pin()) 
		{
			// en la partida, los menús los puede manejar cualquier mando
			if (InDuel()) FSlateApplication::Get().SetAllUserFocus(Target, EFocusCause::SetDirectly);
			else FSlateApplication::Get().SetKeyboardFocus(Target, EFocusCause::SetDirectly);
		}
	}
}

FReply SRCRoot::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();
	const bool bBack = Key == EKeys::Escape || Key == EKeys::Gamepad_FaceButton_Right;
	if (bSettings && bBack)
	{
		CloseSettings();
		return FReply::Handled();
	}
	if (InMode(ERCMode::Pause) && !bSettings && !InKeyEvent.IsRepeat() && (bBack || Key == EKeys::P || Key == EKeys::Gamepad_Special_Right))
	{
		Game->Resume();
		return FReply::Handled();
	}
	return SCompoundWidget::OnKeyDown(MyGeometry, InKeyEvent);
}

FReply SRCRoot::OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	return InMode(ERCMode::Play) ? FReply::Unhandled() : FReply::Handled();
}

FReply SRCRoot::OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (InMode(ERCMode::Menu) && !bSettings && MouseEvent.IsMouseButtonDown(EKeys::LeftMouseButton))
	{
		Game->TurnMenuCamera(MouseEvent.GetCursorDelta().X * 0.006);
		return FReply::Handled();
	}
	return FReply::Unhandled();
}
