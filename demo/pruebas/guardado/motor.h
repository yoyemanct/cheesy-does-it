// Lo justo del motor para ejecutar el guardado: textos, línea de órdenes y archivos.
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iostream>
#include <map>
#include <string>
#include <vector>
using int32 = int; using TCHAR = char;
#define TEXT(S) S
#define UE_LOG(...) ((void)0)
struct FString { std::string S; FString() = default; FString(const char* In) : S(In) {} const char* operator*() const { return S.c_str(); } bool IsEmpty() const { return S.empty(); }
	bool operator==(const char* B) const { return S == B; } bool operator!=(const char* B) const { return S != B; } FString operator+(const char* B) const { return FString((S + B).c_str()); }
	template<class... A> static FString Printf(const char* F, A... Args) { char T[200]; std::snprintf(T, sizeof T, F, Args...); return FString(T); } };
static std::string Line, Disk;
struct FCommandLine { static const char* Get() { return Line.c_str(); } };
struct FCString { static int Strcmp(const char* A, const char* B) { return std::strcmp(A, B); } static const char* Strifind(const char* A, const char* B) { return std::strstr(A, B); } };
struct FParse { static bool Param(const char* L, const char* K) { return std::strstr(L, K) != nullptr; } template<class T> static bool Value(const char*, const char*, T&) { return false; } };
struct FPlatformProcess { static void LaunchURL(const char* U, const char*, FString*) { std::cout << U << " "; } };
struct FMath { static int Clamp(int V, int A, int B) { return V < A ? A : V > B ? B : V; } };
struct URCSaveGame { static int StaticClass() { return 0; } int32 LevelIndex = 0; std::string Language; std::map<std::string, double> BestTimes; };
template<class T> T* Cast(T* P) { return P; }
struct UGameplayStatics
{
	static URCSaveGame* LoadGameFromSlot(const FString& Slot, int) { std::ifstream In(Disk + "/" + Slot.S); if (!In) return nullptr; auto* G = new URCSaveGame; In >> G->LevelIndex; std::string K; double V; while (In >> K >> V) G->BestTimes[K] = V; return G; }
	static URCSaveGame* CreateSaveGameObject(int) { return new URCSaveGame; }
	static bool SaveGameToSlot(URCSaveGame* G, const FString& Slot, int) { std::ofstream Out(Disk + "/" + Slot.S); Out << G->LevelIndex << "\n"; for (auto& [K, V] : G->BestTimes) Out << K << " " << V << "\n"; return true; }
};
struct RCLang { static void Choose(const std::string&) {} };
struct ARCRaceActor { static bool HasRoute(const FString&) { return true; } };
struct ARCGameMode { bool CanRace(int32) const; URCSaveGame* Save = nullptr; bool bUnattended = false; void Load(); bool CanPlay(int32) const; void ChooseLevel(int32); void NextLevel(); FString SaveSlot() const; void SaveNow(); void LoadLevel() {} void NewRun() {} void StartRun() {} };
