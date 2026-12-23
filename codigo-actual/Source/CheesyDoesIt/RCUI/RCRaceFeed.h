#pragma once

#include "RCCore/RCRace.h"
#include "RCUI/Core/RCUICore.h"

// De rc::Race a la interfaz. Solo lo que sale de la simulación: nombres, controles y lo que depende de las cámaras los pone el juego.
class FRCRaceFeed
{
public:
	void Begin(int Players);                                  // al empezar y en cada revancha
	void Step(const rc::Race& Race, double Dt);               // una vez por cuadro, después de los pasos y antes de vaciar Race.Events
	void Fill(const rc::Race& Race, const rc::World& World, rcui::RaceView& Out) const;

private:
	std::vector<double> Lifted, Fade, Still, Help;
};
