#pragma once
#include "SL.h"
struct AActor;struct UMaterialInterface;struct USceneComponent;
struct APlayerController{void GetViewportSize(int32&,int32&)const{}bool ProjectWorldLocationToScreen(FVector,FVector2D&,bool=false)const{return true;}};
struct UWorld{APlayerController*GetFirstPlayerController()const{return nullptr;}};
struct AActorBase{virtual void Tick(float){}virtual void EndPlay(const EEndPlayReason::Type){}UWorld*GetWorld()const{return nullptr;}virtual~AActorBase()=default;};
struct AGameModeBase:AActorBase{using Super=AActorBase;};
struct USaveGame:UObject{};struct USubsystem:UObject{};struct UGameInstanceSubsystem:UObject{virtual ~UGameInstanceSubsystem(){}virtual void Deinitialize(){}};
struct UTexture2D:UObject{int32 GetSizeX()const{return 1;}int32 GetSizeY()const{return 1;}};
struct FImageUtils{static UTexture2D*ImportFileAsTexture2D(const FString&){return nullptr;}};
struct FPaths{static FString ProjectContentDir(){return{};}};
struct EWindowMode{enum Type{Fullscreen,WindowedFullscreen,Windowed};};
struct UGameUserSettings{FIntPoint GetScreenResolution()const{return{};}EWindowMode::Type GetFullscreenMode()const{return{};}int32 GetOverallScalabilityLevel()const{return 0;}bool IsVSyncEnabled()const{return true;}void SetScreenResolution(FIntPoint){}void SetFullscreenMode(EWindowMode::Type){}void SetOverallScalabilityLevel(int32){}void SetVSyncEnabled(bool){}void ApplySettings(bool){}};
struct UEngine{UGameUserSettings*GetGameUserSettings()const{return nullptr;}};extern UEngine*GEngine;
struct UKismetSystemLibrary{static bool GetSupportedFullscreenResolutions(TArray<FIntPoint>&){return true;}};
