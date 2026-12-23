#include "RCUI/RCLang.h"

#include "CheesyDoesIt.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "RCUI/Core/RCUILang.h"

namespace RCLang
{
	struct FState
	{
		rcui::Lang Table;
		int32 Now = 0, Version = 1;

		FState()
		{
			const FString File = FPaths::ProjectContentDir() / TEXT("UI/Textos/textos.tsv");
			FString Raw;
			if (!FFileHelper::LoadFileToString(Raw, *File) || !Table.Parse(TCHAR_TO_UTF8(*Raw)))
			{
				UE_LOG(LogCheesyDoesIt, Warning, TEXT("[Interfaz] No se pudo leer %s: todo queda en español."), *File);
			}
			Now = Table.Pick(TCHAR_TO_UTF8(*FPlatformMisc::GetDefaultLocale()));
		}
	};

	static FState& State()
	{
		static FState Only;
		return Only;
	}

	int32 Count() { return State().Table.Count(); }
	int32 Version() { return State().Version; }

	void Choose(const FString& Saved)
	{
		FString Wanted = Saved;
#if RC_PRUEBAS
		if (Wanted.IsEmpty()) FParse::Value(FCommandLine::Get(), TEXT("RCLang="), Wanted); // para fotografiar otro idioma
#endif
		FState& S = State();
		S.Now = S.Table.Pick(TCHAR_TO_UTF8(*(Wanted.IsEmpty() ? FPlatformMisc::GetDefaultLocale() : Wanted)));
		++S.Version;
	}

	FString Step(int32 Dir)
	{
		FState& S = State();
		if (S.Table.Count() > 0) S.Now = ((S.Now + Dir) % S.Table.Count() + S.Table.Count()) % S.Table.Count();
		++S.Version;
		return Code();
	}

	FString Code()
	{
		const FState& S = State();
		return S.Table.Count() > 0 ? FString(UTF8_TO_TCHAR(S.Table.Code(S.Now).c_str())) : FString(TEXT("es"));
	}

	std::string Find(const std::string& Key, const std::string& Spare)
	{
		const std::string* Found = State().Table.Find(State().Now, Key);
		return Found ? *Found : Spare;
	}

	FText Text(const TCHAR* Key, const TCHAR* Spare)
	{
		const std::string* Found = State().Table.Find(State().Now, TCHAR_TO_UTF8(Key));
		return FText::FromString(Found ? FString(UTF8_TO_TCHAR(Found->c_str())) : FString(Spare));
	}
}
