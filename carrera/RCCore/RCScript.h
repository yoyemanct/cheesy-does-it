// Partidas por guion, para probar el juego sin manos. C++ puro como RCSim: el mismo guion corre en el motor
// (-RCScript) y fuera de él (Tests/simular.cpp). No cambia la física: solo decide las entradas de cada paso.
//
// Una orden por línea; # comenta. Tiempos en segundos de simulación, posiciones en metros del prototipo.
//   nivel nubes|cocina    rueda queso|chapa|ficha|dona    facil 0|1    semilla N    fase T (reloj inicial de lo móvil)
//   salida x y z yaw      empezar en otro sitio
//   fin T                 tiempo máximo
//   foto T nombre         captura (solo en el motor)
// Entradas por tiempo:
//   t T0 T1 rodar|frenar|saltar            t T0 T1 girar|equilibrio VALOR (-1 a 1)
// Piloto (órdenes en fila, cada una espera a la anterior; las entradas por tiempo mandan sobre él):
//   ir x z v              rodar hacia el punto sin pasar de v m/s
//   salto x z v c         llegar al punto cargando y soltar ahí con carga c; termina al aterrizar
//   brinco c              cargar c quieto en el sitio y saltar; termina al aterrizar (cestas de la polea)
//   parar                 frenar hasta quedar quieto
//   mirar yaw             girar en el sitio
//   esperar m a b s       quieto hasta que la pieza móvil m esté entre a y b (m en su eje, o ángulo del péndulo)
//                         y se mueva en el sentido s (-1, 1, o 0 = cualquiera)
#pragma once

#include "RCCore/RCSim.h"

namespace rc
{
	class Script
	{
	public:
		bool Load(const std::string& Text, std::string& Error);
		Input Next(const Sim& S, double Dt); // una vez por paso, antes de Sim::Step
		bool Finished(const Sim& S) const;
		bool PilotDone() const { return Current >= Orders.size(); }
		int PilotLine() const { return PilotDone() ? 0 : Orders[Current].Line; }

		static const char* Header();
		// Estado tras el paso; FirstEvent = cuántos eventos había en S.Events antes de darlo
		static std::string Row(const Sim& S, long Frame, long StepIndex, size_t FirstEvent, const Input& In);

		struct Photo { double At = 0; std::string Name; };
		std::string Level = "nubes";
		EWheel Wheel = EWheel::Queso;
		bool bEasy = true, bSpawn = false;
		int Seed = 1;
		double Phase = 0, End = 60, Clock = 0;
		Respawn SpawnAt;
		std::vector<Photo> Photos;

	private:
		enum class EKey { Go, Brake, Jump, Steer, Bal };
		struct Timed { double T0 = 0, T1 = 0, Value = 0; EKey Key = EKey::Go; };
		enum class EOrder { Go, Jump, Stop, Look, Wait, Hop };
		struct Order { EOrder Kind = EOrder::Go; double A = 0, B = 0, C = 0, D = 0; int Line = 0; };
		std::vector<Timed> Keys;
		std::vector<Order> Orders;
		size_t Current = 0;
		int Stage = 0;
		double Last = 0;
		bool bHasLast = false;
	};
}