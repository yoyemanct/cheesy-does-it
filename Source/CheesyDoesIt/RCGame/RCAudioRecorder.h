// Graba la salida de audio del juego en un WAV de 32 bits con coma flotante (no recorta los picos). Solo para medir.
#pragma once

#include "CoreMinimal.h"

#if !UE_BUILD_SHIPPING
#include "HAL/CriticalSection.h"
#include "ISubmixBufferListener.h"

class UWorld;

class FRCAudioRecorder : public ISubmixBufferListener
{
public:
	static TSharedPtr<FRCAudioRecorder, ESPMode::ThreadSafe> Begin(UWorld* World, const FString& File);
	// Anota en <archivo>.txt qué sonó y en qué segundo de la grabación
	void Mark(const FString& What);
	void End();

	virtual void OnNewSubmixBuffer(const USoundSubmix* OwningSubmix, float* AudioData, int32 NumSamples, int32 NumChannels, const int32 SampleRate, double AudioClock) override;
	virtual bool IsRenderingAudio() const override { return true; }

private:
	FString File, Marks;
	FCriticalSection Lock;
	TArray<float> Samples;
	int32 Channels = 2, Rate = 48000;
};
#endif
