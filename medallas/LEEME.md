# Medallas de todos los lugares. Última parte antes del segundo paquete
En `RCUI/SRCRoot.cpp`, cambiar la función `RCMedals` entera por esta (los tiempos son la única diferencia):
```cpp
// Tiempos de oro, plata y bronce, en segundos. PROVISIONALES: salen de los jugadores simulados (oro, cerca de 1,1 veces una vuelta limpia; plata, 1,3; bronce, 1,8). Ajustar con personas.
static void RCMedals(rcui::Level& Level)
{
	struct FMedals { const char* Id; double Gold, Silver, Bronze; };
	static const FMedals All[] = {
		{"cueva", 43, 52, 68},
		{"paris", 60, 72, 90},
		{"cielo1", 31, 37, 50},
		{"cielo2", 41, 50, 66},
		{"cielo3", 47, 56, 75},
		{"relojero", 43, 52, 70},
		{"puerto", 46, 55, 74},
	};
	for (const FMedals& One : All)
	{
		if (Level.Id != One.Id) continue;
		Level.Gold = One.Gold;
		Level.Silver = One.Silver;
		Level.Bronze = One.Bronze;
	}
}
```
Comprobar con los guiones de cada lugar que el tiempo de referencia da una medalla y mirar la pantalla de meta de los tres cielos y la cueva.
