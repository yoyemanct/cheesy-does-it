// Lo que se mueve al compás del vals y solo es dibujo: notas, gramófono, acordeones gigantes, metrónomos y tela del fuelle.
// C++ puro, sin nada de Unreal. Mismos ejes y metros que RCSim. El tiempo es el de la simulación (Sim::T).
#pragma once

#include <vector>

#include "RCCore/RCRig.h"

namespace rc
{
	struct Pose
	{
		Vec3 Pos;
		Quat Rot;
		Vec3 Scale{1, 1, 1};
	};

	// un objeto grande del fondo: posición, tamaño y giro sobre el eje vertical
	struct Place { double X = 0, Y = 0, Z = 0, S = 1, Yaw = 0; };

	// UN, dos, tres: 1 en el primer pulso del compás y 0.45 en los otros dos
	double Pulse(double Time, double Beat);

	// sombrilla que se cierra: desplazamiento y escala de la tela según lo hundido que esté su disco (0 a 1)
	Pose Umbrella(double Sunk);

	constexpr int NoteCount = 14;
	Pose Note(int Index, double Time, double Beat);

	// coloca una pieza colgada de Parent, que debe tener escala uniforme
	Pose Attach(const Pose& Parent, const Vec3& Pos, const Vec3& Euler, const Vec3& Scale = {1, 1, 1});
	Pose At(const Place& Where);

	// 0 caja de botones, 1 caja de teclas, 2 en adelante las costillas (pares de latón, impares de tela)
	constexpr int AccordionRibs = 13;
	std::vector<Pose> Accordion(const Place& Where, double Time, double Beat);

	// 0 cuerpo, 1 aguja: un vaivén cada dos compases, sirve de reloj a teclas y botones
	std::vector<Pose> Metronome(const Place& Where, double Time, double Beat);

	// tela entre dos placas del fuelle: Back es el borde delantero de la placa de atrás; Front, el trasero de la de adelante
	Pose Cloth(double X, double Y, double Back, double Front);

	// ---------- Plaza Mayor ----------
	constexpr int StringCount = 6;
	constexpr int PlazaNotes = 9;
	// rasgueo al ganar un punto: 1 al empezar y se apaga en un par de segundos. Since: segundos desde el punto
	double Strum(double Since);
	// cuánto se abre la cuerda, en metros: dos graves en el uno, dos medias en el dos y dos agudas en el tres
	double StringSwing(int Index, double Time, double Beat, double Strummed);
	// desplazamiento del centro de la cuerda en este instante
	double StringOffset(int Index, double Time, double Swing);
	// brillo de cada grupo de bombillas (0 a 2): uno por tiempo del vals
	double BulbGroup(int Group, double Time, double Beat);
	Pose PlazaNote(int Index, const Vec3& Guitar, double Time, double Beat);
	// plato de la caja de música (0) y caballito (1)
	std::vector<Pose> Carousel(const Vec3& Box, double Time, double Beat);

	// ---------- piezas sueltas que se mueven solas (cualquier nivel) ----------
	enum class EPiece { Turn, Swing, Escape, Bell };
	struct Piece
	{
		Pose Base;
		EPiece Kind = EPiece::Turn;
		double A = 0, W = 0, Phase = 0;          // Turn: giro A + W·t. Swing y Bell: A·sen(W·t + Phase). Escape: un diente por medio vaivén
	};
	// el giro va sobre el eje Z de la pieza; bDone sacude la campana de la meta
	Pose PieceAt(const Piece& What, double Time, bool bDone);

	// ---------- taller del relojero ----------
	// pareja que cruza una repisa en arco de A por B metros con centro en Where, de una puerta a la otra en Lap compases
	Pose Dancer(int Index, int Count, const Place& Where, double A, double B, double Lap, double Time, double Beat);
	// avance de 0 a 1 por un camino de tramos rectos (x, avance)
	double RouteProgress(const std::vector<Vec3>& Route, double X, double Forward);
	// giro en Z de las agujas: salen a las 11:45 y llegan a medianoche
	double MinuteHand(double Progress);
	double HourHand(double Progress);

	// ---------- sonidos de cada lugar ----------
	// el ciclo de Cycle compases pasó por At entre los dos instantes. Phase son compases de retraso, al revés que Mover::Ph
	bool Passed(double Before, double Now, double Beat, double Cycle, double Phase, double At);

	// ---------- cueva ----------
	// barca con farol que da vueltas por el lago
	Pose Boat(double Time);
	constexpr Vec3 BoatLamp{0, 3.2, -3.1};
	struct Candle { Vec3 At; double I = 1; };
	// Una sola luz que en At alumbra como todas las velas juntas: devuelve sus candelas y deja en Where dónde ponerla
	double CandleLight(const std::vector<Candle>& Candles, const Vec3& At, Vec3& Where);

	// ---------- puerto de los cerros ----------
	// Toldo que sale de una fachada. Wall mira de modo que la tela crece hacia su -x; su borde coincide con el choque
	struct Awning
	{
		Pose Wall;
		double Long = 1, Slide = 0;              // metros que mide abierto y cuánto se recoge
		double Half = 1;                         // distancia de cada brazo al centro
	};
	// Open de 0 a 1. Salen lona, borde y los dos brazos; con la lona recogida del todo, bCloth es falso
	std::vector<Pose> AwningAt(const Awning& Item, double Open, bool& bCloth);

	// rueda del cable; Travel son los metros que lleva el carro y Side el sentido
	Pose CableWheel(const Vec3& At, double Side, double Travel);

	// barco que se mece en su sitio
	Pose Boat(const Place& Where, double Time);
	// los dos carros de la vía lejana, que va de From a From + Along; uno sube mientras el otro baja
	Pose FarCar(int Index, const Vec3& From, const Vec3& Along, double Yaw, double Time);
	Pose Breath(const Place& Cat, double Time);

	struct Gull { double X = 0, Y = 0, Z = 0, R = 0, W = 0, Phase = 0, S = 1; };
	// 0 cuerpo, 1 ala derecha, 2 ala izquierda
	std::vector<Pose> GullAt(const Gull& Bird, double Time);

	// el haz da media vuelta cada seis compases y mira al jugador justo cuando se abre el primer toldo
	double BeamYaw(double Time, double Beat);
	// diámetro del destello de la lámpara: crece cuando un haz mira a la cámara
	double LampFlash(double Yaw, const Vec3& Lamp, const Vec3& Eye);

	// bocanada de una chimenea; Alpha es cuánto se ve
	Pose Puff(const Place& Chimney, int Index, int Count, double Time, double& Alpha);
}
