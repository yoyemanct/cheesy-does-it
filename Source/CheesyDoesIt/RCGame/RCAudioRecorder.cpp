#include "RCGame/RCAudioRecorder.h"

#if !UE_BUILD_SHIPPING
#include "AudioDevice.h"
#include "CheesyDoesIt.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/ScopeLock.h"

TSharedPtr<FRCAudioRecorder, ESPMode::ThreadSafe> FRCAudioRecorder::Begin(UWorld* World, const FString& InFile)
{
	FAudioDevice* Device = World ? World->GetAudioDeviceRaw() : nullptr;
	if (!Device)
	{
		UE_LOG(LogCheesyDoesIt, Error, TEXT("[Audio] no hay dispositivo de audio: no se graba."));
		return nullptr;
	}
	const TSharedRef<FRCAudioRecorder, ESPMode::ThreadSafe> Result = MakeShared<FRCAudioRecorder, ESPMode::ThreadSafe>();
	Result->File = InFile;
	Device->RegisterSubmixBufferListener(Result, Device->GetMainSubmixObject());
	return Result;
}

void FRCAudioRecorder::OnNewSubmixBuffer(const USoundSubmix*, float* AudioData, int32 NumSamples, int32 NumChannels, const int32 SampleRate, double)
{
	FScopeLock Scope(&Lock);
	Channels = NumChannels;
	Rate = SampleRate;
	Samples.Append(AudioData, NumSamples);
}

void FRCAudioRecorder::Mark(const FString& What)
{
	FScopeLock Scope(&Lock);
	Marks += FString::Printf(TEXT("%.4f %s\n"), static_cast<double>(Samples.Num()) / (Channels * Rate), *What);
}

void FRCAudioRecorder::End()
{
	if (GEngine)
	{
		if (FAudioDevice* Device = GEngine->GetMainAudioDeviceRaw()) Device->UnregisterSubmixBufferListener(AsShared(), Device->GetMainSubmixObject());
	}
	FScopeLock Scope(&Lock);
	const TUniquePtr<FArchive> Out(IFileManager::Get().CreateFileWriter(*File));
	if (!Out)
	{
		UE_LOG(LogCheesyDoesIt, Error, TEXT("[Audio] no se pudo escribir %s"), *File);
		return;
	}
	const auto U32 = [&Out](uint32 Value) { *Out << Value; };
	const auto U16 = [&Out](uint16 Value) { *Out << Value; };
	const auto Tag = [&Out](const char* Text) { Out->Serialize(const_cast<char*>(Text), 4); };
	const uint32 Bytes = Samples.Num() * sizeof(float);
	Tag("RIFF"); U32(36 + Bytes); Tag("WAVE");
	Tag("fmt "); U32(16); U16(3); U16(static_cast<uint16>(Channels)); U32(Rate); U32(Rate * Channels * 4); U16(static_cast<uint16>(Channels * 4)); U16(32);
	Tag("data"); U32(Bytes);
	Out->Serialize(Samples.GetData(), Bytes);
	FFileHelper::SaveStringToFile(Marks, *(File + TEXT(".txt")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	UE_LOG(LogCheesyDoesIt, Display, TEXT("[Audio] %s: %.1f s, %d canales, %d Hz"), *File, static_cast<double>(Samples.Num()) / (Channels * Rate), Channels, Rate);
}
#endif
