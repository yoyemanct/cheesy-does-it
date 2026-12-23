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

	// ---------- jardín de Japón ----------
	// Caña que vuelca: At es su eje, Side el lado en que está (la bandeja queda al otro), Lift lo que sube la bandeja y Spout la boca del agua
	struct Reed { Vec3 At; double Side = 1, Lift = 1; Vec3 Spout; };
	// Open de 0 a 1. 0 tubo, 1 chorro, que se estira hasta la boca de la caña
	std::vector<Pose> ReedAt(const Reed& Item, double Open);
	// cola de la carpa de tela
	Pose FishTail(const Vec3& At, double Phase, double Time, double Beat);
	// banderín de un poste; Row es 0 el de arriba y 1 el de abajo
	Pose Pennant(const Vec3& At, double Side, double Phase, int Row, double Time);
	// el gato gigante saluda en el UN
	Pose CatWave(const Vec3& At, double Time, double Beat);
	// brazo que sostiene el cojín: 0 del hombro al codo, 1 del codo a la mano, 2 codo. Rise son los metros que lleva subidos
	struct CatArm { Vec3 Shoulder, Elbow, Hand; };
	std::vector<Pose> CatArmAt(const CatArm& Arm, double Rise);
	// pétalo que cae girando dentro de una caja que acompaña a la cámara
	struct Petal { double X = 0, Y = 0, Z = 0, Speed = 1, Turn = 0; };
	Pose PetalAt(const Petal& Item, const Vec3& Eye, double Time, double Beat);

	// ---------- cocina de la abuela ----------
	// aguja del dial: va y vuelve cada cuatro compases
	Pose RadioNeedle(const Vec3& At, double Time, double Beat);

	// ---------- China, el dragón de papel ----------
	// Lomo que serpentea: una onda va de la cabeza a la cola, y las puntas casi no se mueven. Es la misma cuenta que los choques (EMover::Sway).
	// X, Y y From: centro, altura y avance donde empieza. Rise: lo que sube de punta a punta. Side y High: vaivén de lado y de alto
	struct Dragon { double X = 0, Y = 0, From = 0, Rise = 0, Long = 1, Wide = 3, Side = 0, High = 0, Wave = 24, Cycle = 6, Calm = 8; };
	// centro del lomo a U metros de su comienzo
	Vec3 DragonSpine(const Dragon& Item, double U, double Time, double Beat);
	// fase de la onda, de 0 a 1: lo que necesita el material
	double DragonPhase(const Dragon& Item, double Time, double Beat);
	// aleta derecha, aleta izquierda, luz derecha y luz izquierda de la fila Index
	std::vector<Pose> DragonFins(const Dragon& Item, int Index, int Count, double Time, double Beat);
	// cabeza, boca, bigote izquierdo y bigote derecho; la boca se abre en el UN
	std::vector<Pose> DragonHead(const Vec3& At, double Time, double Beat);
	// queso que persigue el dragón
	Pose DragonPearl(const Vec3& At, double Time, double Beat);
	// farol suelto en el cielo
	struct SkyLamp { Vec3 At; double Size = 1, Turn = 0; };
	Pose SkyLampAt(const SkyLamp& Item, double Time, double Beat);
	// una pieza que se mece está bajando o a punto de hacerlo
	bool Sinking(double Phase, double Cycle, double Time, double Beat);
	// Sonido al pisar unas piezas: al llegar y, con Every > 0, otra vez cada tantos compases mientras se siga encima
	struct StepCue { int First = 0, Last = -1; double Every = 0, Next = 0; bool bOn = false; };
	bool Stepped(StepCue& Cue, int Mover, double Time, double Beat);
}
