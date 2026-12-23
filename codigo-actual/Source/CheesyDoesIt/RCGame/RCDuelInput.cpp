#include "RCGame/RCDuelInput.h"

#include "Input/Events.h"

int32 FRCDuelInput::KeySeat(const FKey& Key) const
{
	if (Key == EKeys::W || Key == EKeys::A || Key == EKeys::S || Key == EKeys::D || Key == EKeys::SpaceBar) return LeftSeat;
	if (Key == EKeys::Up || Key == EKeys::Down || Key == EKeys::Left || Key == EKeys::Right || Key == EKeys::Enter || Key == EKeys::RightShift) return RightSeat;
	return -1;
}

FRCDuelInput::FPad& FRCDuelInput::Pad(int32 Device)
{
	if (FPad* Known = Pads.FindByPredicate([Device](const FPad& Item) { return Item.Device == Device; })) return *Known;
	FPad New;
	New.Device = Device;
	return Pads.Add_GetRef(New);
}

void FRCDuelInput::Release()
{
	Keys.Reset();
	for (FPad& Item : Pads)
	{
		Item.X = Item.Y = 0;
		Item.Down.Reset();
	}
}

void FRCDuelInput::Begin(int32 InSeats)
{
	Seats = FMath::Clamp(InSeats, 0, MaxSeats);
	LeftSeat = 0;
	RightSeat = 1;
	Release();
	for (bool& bSeat : bTaken) bSeat = false;
	// los mandos ocupan los últimos lugares: así los primeros quedan para el teclado
	Pads.Sort([](const FPad& A, const FPad& B) { return A.Device < B.Device; });
	const int32 Count = FMath::Min(Pads.Num(), Seats);
	for (int32 Index = 0; Index < Pads.Num(); ++Index) Pads[Index].Seat = Index < Count ? Seats - Count + Index : -1;
}

void FRCDuelInput::Assign(const TArray<int32>& Devices)
{
	LeftSeat = RightSeat = -1;
	for (FPad& Item : Pads) Item.Seat = -1;
	for (int32 Seat = 0; Seat < Seats && Seat < Devices.Num(); ++Seat)
	{
		const int32 Device = Devices[Seat];
		bTaken[Seat] = Device != Machine;
		if (Device == -1) LeftSeat = Seat;
		else if (Device == -2) RightSeat = Seat;
		else if (Device >= 0) Pad(Device).Seat = Seat;
	}
	// una sola persona en el teclado: le sirven las dos mitades
	if (LeftSeat < 0) LeftSeat = RightSeat;
	if (RightSeat < 0) RightSeat = LeftSeat;
}

void FRCDuelInput::SetState(EState InState)
{
	if (State == InState) return;
	State = InState;
	Release(); // lo que se suelte fuera del juego no se ve: se empieza de cero
}

// Un mando que aparece a mitad de partida toma el último lugar que nadie esté usando
void FRCDuelInput::Join(FPad& Item)
{
	for (int32 Seat = Seats - 1; Seat >= 0 && Item.Seat < 0; --Seat)
	{
		const bool bOwned = Pads.ContainsByPredicate([Seat](const FPad& Other) { return Other.Seat == Seat; });
		if (!bOwned && !bTaken[Seat]) Item.Seat = Seat;
	}
	if (Item.Seat >= 0) bTaken[Item.Seat] = true;
}

bool FRCDuelInput::HandleKeyDownEvent(FSlateApplication& SlateApp, const FKeyEvent& Event)
{
	const FKey Key = Event.GetKey();
	if (Key.IsGamepadKey())
	{
		FPad& Item = Pad(Event.GetInputDeviceId().GetId());
		if (State == EState::Off) return false;
		if (Key == EKeys::Gamepad_Special_Right)
		{
			if (!Event.IsRepeat() && OnStart) OnStart();
			return true;
		}
		if (State != EState::Playing) return false;
		const bool bUsed = Key == EKeys::Gamepad_FaceButton_Bottom || Key == EKeys::Gamepad_DPad_Up || Key == EKeys::Gamepad_DPad_Down || Key == EKeys::Gamepad_DPad_Left || Key == EKeys::Gamepad_DPad_Right;
		if (bUsed && !Event.IsRepeat())
		{
			Join(Item);
			Item.Down.Add(Key);
		}
		return true;
	}
	if (State == EState::Playing && (Key == EKeys::Escape || Key == EKeys::P))
	{
		if (!Event.IsRepeat() && OnStart) OnStart();
		return true; // para salir de la pausa ya responde la interfaz
	}
	const int32 Seat = KeySeat(Key);
	if (State != EState::Playing || Seat < 0 || Seat >= Seats) return false;
	if (!Event.IsRepeat()) // la tecla que pulsó el menú sigue repitiéndose: no cuenta
	{
		Keys.Add(Key);
		bTaken[Seat] = true;
	}
	return true;
}

bool FRCDuelInput::HandleKeyUpEvent(FSlateApplication& SlateApp, const FKeyEvent& Event)
{
	const FKey Key = Event.GetKey();
	if (Key.IsGamepadKey()) Pad(Event.GetInputDeviceId().GetId()).Down.Remove(Key);
	else Keys.Remove(Key);
	return false;
}

bool FRCDuelInput::HandleAnalogInputEvent(FSlateApplication& SlateApp, const FAnalogInputEvent& Event)
{
	const FKey Key = Event.GetKey();
	if (!Key.IsGamepadKey()) return false;
	FPad& Item = Pad(Event.GetInputDeviceId().GetId());
	if (State != EState::Playing) return false;
	if (Key == EKeys::Gamepad_LeftX) Item.X = Event.GetAnalogValue();
	else if (Key == EKeys::Gamepad_LeftY) Item.Y = Event.GetAnalogValue();
	else return true;
	if (FMath::Abs(Event.GetAnalogValue()) > 0.4f) Join(Item);
	return true;
}

void FRCDuelInput::Read(int32 Seat, double& OutX, double& OutZ, bool& bOutJump) const
{
	OutX = OutZ = 0;
	bOutJump = false;
	const auto Held = [](const TSet<FKey>& Set, const FKey& Key) { return Set.Contains(Key) ? 1.0 : 0.0; };
	if (Seat == LeftSeat)
	{
		OutX += Held(Keys, EKeys::D) - Held(Keys, EKeys::A);
		OutZ += Held(Keys, EKeys::S) - Held(Keys, EKeys::W);
		bOutJump |= Keys.Contains(EKeys::SpaceBar);
	}
	if (Seat == RightSeat)
	{
		OutX += Held(Keys, EKeys::Right) - Held(Keys, EKeys::Left);
		OutZ += Held(Keys, EKeys::Down) - Held(Keys, EKeys::Up);
		bOutJump |= Keys.Contains(EKeys::Enter) || Keys.Contains(EKeys::RightShift);
	}
	for (const FPad& Item : Pads)
	{
		if (Item.Seat != Seat) continue;
		OutX += Item.X + Held(Item.Down, EKeys::Gamepad_DPad_Right) - Held(Item.Down, EKeys::Gamepad_DPad_Left);
		OutZ += -Item.Y + Held(Item.Down, EKeys::Gamepad_DPad_Down) - Held(Item.Down, EKeys::Gamepad_DPad_Up);
		bOutJump |= Item.Down.Contains(EKeys::Gamepad_FaceButton_Bottom);
	}
}