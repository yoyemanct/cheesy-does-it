#include "RCGame/RCEnvironment.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/BlendableInterface.h"
#include "Engine/GameInstance.h"
#include "HAL/IConsoleManager.h"
#include "Engine/StaticMesh.h"
#include "Components/VolumetricCloudComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "CheesyDoesIt.h"
#include "RCGame/RCAssets.h"
#include "UObject/ConstructorHelpers.h"

#if RC_PRUEBAS
namespace RCLight
{
	static TMap<FString, float> Changed;
	static bool bRead = false;

	void Set(const FString& Pairs)
	{
		bRead = true;
		Changed.Reset();
		TArray<FString> Items;
		Pairs.ParseIntoArray(Items, TEXT(","));
		for (const FString& Item : Items)
		{
			FString Key, Value;
			if (Item.Split(TEXT("="), &Key, &Value)) Changed.Add(Key.TrimStartAndEnd(), FCString::Atof(*Value));
		}
	}

	float Get(const TCHAR* Key, float Default)
	{
		if (!bRead)
		{
			FString Text;
			FParse::Value(FCommandLine::Get(), TEXT("RCLight="), Text, false);
			Set(Text);
		}
		const float* Found = Changed.Find(Key);
		return Found ? *Found : Default;
	}
}
#endif

ARCEnvironment::ARCEnvironment()
{
	PrimaryActorTick.bCanEverTick = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Root->SetMobility(EComponentMobility::Movable);
	RootComponent = Root;

	Sun = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Sun"));
	Sun->SetupAttachment(Root);
	Sun->SetMobility(EComponentMobility::Movable);
	Sun->bAtmosphereSunLight = true;

	// El "suelo" del planeta queda 3 km abajo: así la capa de nubes pasa por debajo del juego.
	Atmosphere = CreateDefaultSubobject<USkyAtmosphereComponent>(TEXT("Atmosphere"));
	Atmosphere->SetupAttachment(Root);
	Atmosphere->TransformMode = ESkyAtmosphereTransformMode::PlanetTopAtComponentTransform;
	Atmosphere->SetRelativeLocation(FVector(0, 0, -300000));

	Clouds = CreateDefaultSubobject<UVolumetricCloudComponent>(TEXT("Clouds"));
	Clouds->SetupAttachment(Root);
	Clouds->LayerBottomAltitude = 1.6f;
	Clouds->LayerHeight = 1.3f; // km: el techo queda unos 100 m bajo la pista
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> CloudMaterial(TEXT("/Engine/EngineSky/VolumetricClouds/m_SimpleVolumetricCloud_Inst.m_SimpleVolumetricCloud_Inst"));
	if (CloudMaterial.Succeeded()) Clouds->Material = CloudMaterial.Object;

	SkyLight = CreateDefaultSubobject<USkyLightComponent>(TEXT("SkyLight"));
	SkyLight->SetupAttachment(Root);
	SkyLight->SetMobility(EComponentMobility::Movable);
	SkyLight->bRealTimeCapture = true;

	Fog = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("Fog"));
	Fog->SetupAttachment(Root);

	Dome = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Dome"));
	Dome->SetupAttachment(Root);
	Dome->SetMobility(EComponentMobility::Movable);
	Dome->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Dome->SetCastShadow(false);
	Dome->bAffectDynamicIndirectLighting = false;
	Dome->bAffectDistanceFieldLighting = false;
	Dome->bVisibleInRayTracing = false;
	Dome->SetRelativeScale3D(FVector(10000.0)); // 5 km de radio
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Ball(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (Ball.Succeeded()) Dome->SetStaticMesh(Ball.Object);
	Dome->SetVisibility(false);

	Post = CreateDefaultSubobject<UPostProcessComponent>(TEXT("Post"));
	Post->SetupAttachment(Root);
	Post->bUnbound = true;
	FPostProcessSettings& S = Post->Settings;
	S.bOverride_BloomIntensity = true;
	S.BloomIntensity = 0.5f;
	S.bOverride_VignetteIntensity = true;
	S.VignetteIntensity = 0.3f;
	S.bOverride_MotionBlurAmount = true;
	S.MotionBlurAmount = 0.f;
	S.bOverride_AutoExposureSpeedUp = true;
	S.AutoExposureSpeedUp = 8.f;
	S.bOverride_AutoExposureSpeedDown = true;
	S.AutoExposureSpeedDown = 8.f;
}

void ARCEnvironment::ApplyParis()
{
	// Atardecer: el disco se ve bajo, delante a la izquierda; la luz cae desde algo más arriba para que las sombras no crucen toda la pista
	const FVector Disc = RCConv::Position(-0.50, RCLight::Get(TEXT("disco"), 0.15f), -1).GetSafeNormal();
	const FVector ToSun = RCConv::Position(-0.62, RCLight::Get(TEXT("alto"), 0.42f), -1).GetSafeNormal();
	Sun->SetWorldRotation((-ToSun).Rotation());
	Sun->SetIntensity(RCLight::Get(TEXT("sol"), 5.f));
	Sun->SetLightColor(FLinearColor(1.f, RCLight::Get(TEXT("solv"), 0.62f), RCLight::Get(TEXT("sola"), 0.34f)));
	RoomFill = RCLight::Get(TEXT("relleno"), 10.f);
	RoomBare = RCLight::Get(TEXT("rellenosin"), 7.f);
	MatchLumen();
	// el cielo violeta teñía de rosa lo blanco: el relleno se corrige hacia el azul
	SkyLight->SetLightColor(FLinearColor(RCLight::Get(TEXT("rr"), 0.48f), RCLight::Get(TEXT("rg"), 1.f), RCLight::Get(TEXT("rb"), 0.64f)));
	const float Below = RCLight::Get(TEXT("abajo"), 0.35f);
	SkyLight->bLowerHemisphereIsBlack = Below <= 0.f;
	SkyLight->SetLowerHemisphereColor(FLinearColor(1.f, 0.72f, 0.72f) * Below);
	SkyLight->MarkRenderStateDirty();

	UMaterialInstanceDynamic* Paint = Cast<UMaterialInstanceDynamic>(Dome->GetMaterial(0));
	if (!Paint)
	{
		if (UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_RCSunset.M_RCSunset")))
		{
			Paint = UMaterialInstanceDynamic::Create(Base, this);
			Dome->SetMaterial(0, Paint);
		}
		else UE_LOG(LogCheesyDoesIt, Error, TEXT("Falta M_RCSunset: ejecuta Content/Python/make_paris_materials.py."));
	}
	if (Paint)
	{
		Paint->SetVectorParameterValue(TEXT("Sun"), FLinearColor(Disc));
		Paint->SetScalarParameterValue(TEXT("Gain"), RCLight::Get(TEXT("cielo"), 1.f));
	}

	Fog->SetWorldLocation(FVector::ZeroVector);
	Fog->SetFogDensity(RCLight::Get(TEXT("niebla"), 0.008f));
	Fog->SetFogHeightFalloff(0.01f);
	Fog->SetStartDistance(12000.f);
	Fog->SetFogInscatteringColor(FLinearColor(0.42f, 0.17f, 0.21f));

	// Exposición fija: el globo rojo y las sombras largas harían bombear a la automática
	FPostProcessSettings& S = Post->Settings;
	S.AutoExposureMinBrightness = S.AutoExposureMaxBrightness = 0.f;
	S.AutoExposureBias = RCLight::Get(TEXT("expo"), 0.38f);
	S.ColorSaturation = FVector4(1.05, 1.05, 1.05, 1.0);
}

// Mañana en la plaza. La cámara no se mueve y apenas ve el cielo: sin nubes volumétricas y con la exposición fija.
void ARCEnvironment::ApplyMadrid()
{
	// [plaza] anochecer. El relleno sale de la cúpula M_RC_Cielo_plaza que pone ARCVals: es la luz ambiente medida en el prototipo
	Atmosphere->SetVisibility(false);
	const FVector ToSun = RCConv::Position(0.07, 1.0, 0.5).GetSafeNormal();
	Sun->SetWorldRotation((-ToSun).Rotation());
	Sun->SetIntensity(RCLight::Get(TEXT("sol"), 2.5f));
	Sun->SetLightColor(FLinearColor(FColor::FromHex(TEXT("ffe6cf"))));
	SkyLight->SetIntensity(RCLight::Get(TEXT("relleno"), 1.f));
	SkyLight->SetLightColor(FLinearColor(RCLight::Get(TEXT("rr"), 1.f), RCLight::Get(TEXT("rg"), 1.f), RCLight::Get(TEXT("rb"), 1.f)));
	SkyLight->bLowerHemisphereIsBlack = false; // la cúpula ya tiene color por debajo del horizonte
	SkyLight->MarkRenderStateDirty();

	// la niebla recta del prototipo va de 40 a 140 m; esta llega a la mitad en el mismo sitio
	Fog->SetWorldLocation(FVector::ZeroVector);
	Fog->SetFogDensity(RCLight::Get(TEXT("niebla"), 0.2f));
	Fog->SetFogHeightFalloff(0.001f);
	Fog->SetStartDistance(4000.f);
	Fog->SetFogCutoffDistance(60000.f); // la cúpula, a 900 m, queda limpia
	Fog->SetFogInscatteringColor(FLinearColor(FColor::FromHex(TEXT("3a3a80"))));

	FPostProcessSettings& S = Post->Settings;
	S.AutoExposureMinBrightness = S.AutoExposureMaxBrightness = 0.f;
	S.AutoExposureBias = RCLight::Get(TEXT("expo"), 0.46f); // la misma equivalencia que en París y el cielo
	S.ColorSaturation = FVector4(1.0, 1.0, 1.0, 1.0);
}

bool ARCEnvironment::HasLumen() const
{
	static const IConsoleVariable* const Allow = IConsoleManager::Get().FindConsoleVariable(TEXT("r.Lumen.DiffuseIndirect.Allow"));
	const UGameInstance* Instance = GetGameInstance();
	return (!Allow || Allow->GetInt() != 0) && (!Instance || Instance->GetNumLocalPlayers() <= 2);
}

void ARCEnvironment::MatchLumen()
{
	bLumen = HasLumen();
	if (RoomFill > 0) SkyLight->SetIntensity(static_cast<float>(bLumen ? RoomFill : RoomBare));
	// el sustituto de Lumen deja manchas negras en las paredes
	if (IConsoleVariable* Blobs = IConsoleManager::Get().FindConsoleVariable(TEXT("r.DistanceFieldAO"))) Blobs->Set(bLumen ? 1 : 0, ECVF_SetByCode);
}

void ARCEnvironment::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (HasLumen() != bLumen) MatchLumen(); // cambió la cantidad de vistas o la calidad
}

void ARCEnvironment::Apply(ERCAmbience Ambience)
{
	RoomFill = RoomBare = 0;
	SkyLight->SetLightColor(FLinearColor::White);
	Sun->SetVisibility(true); // [taller] allí las luces las pone ARCVals
	LeaveCave();
	// Lo que solo cambia París se fija siempre aquí, para que al volver a otro nivel no quede nada suyo
	const bool bParis = Ambience == ERCAmbience::Paris, bKitchen = Ambience == ERCAmbience::Kitchen;
	Dome->SetVisibility(bParis);
	Fog->SetFogCutoffDistance(bParis ? 300000.f : 0.f); // la niebla no debe tapar el cielo pintado, que está a 5 km
	Atmosphere->SetVisibility(!bParis);
	Clouds->SetVisibility(Ambience == ERCAmbience::Clouds);
	FPostProcessSettings& Exposure = Post->Settings;
	Exposure.bOverride_AutoExposureMinBrightness = Exposure.bOverride_AutoExposureMaxBrightness = bParis || Ambience == ERCAmbience::Madrid;
	Exposure.bOverride_AutoExposureBias = Exposure.bOverride_ColorSaturation = true;
	if (bParis)
	{
		ApplyParis();
		return;
	}
	if (Ambience == ERCAmbience::Madrid)
	{
		ApplyMadrid();
		return;
	}

	// Dirección hacia el sol, en los ejes del prototipo
	const FVector ToSun = (bKitchen ? RCConv::Position(0.55, 0.95, -0.42) : RCConv::Position(-0.62, 0.5, 0.36)).GetSafeNormal();
	Sun->SetWorldRotation((-ToSun).Rotation());
	Sun->SetIntensity(RCLight::Get(TEXT("sol"), bKitchen ? 6.f : 8.f));
	Sun->SetLightColor(bKitchen ? FLinearColor(1.f, 0.86f, 0.65f) : FLinearColor(1.f, RCLight::Get(TEXT("solv"), 0.88f), RCLight::Get(TEXT("sola"), 0.74f)));
	SkyLight->SetIntensity(RCLight::Get(TEXT("relleno"), bKitchen ? 4.f : 3.f));
	// luz que sube desde abajo: por defecto Unreal la deja en negro
	const float Below = RCLight::Get(TEXT("abajo"), bKitchen ? 0.7f : 0.6f);
	SkyLight->bLowerHemisphereIsBlack = Below <= 0.f;
	SkyLight->SetLowerHemisphereColor(FLinearColor(1.f, 0.82f, 0.62f) * Below);
	SkyLight->MarkRenderStateDirty();
	const float Glow = RCLight::Get(TEXT("cielo"), bKitchen ? 1.f : 1.2f), Warm = RCLight::Get(TEXT("calido"), bKitchen ? 0.f : 0.08f);
	Atmosphere->SetSkyLuminanceFactor(FLinearColor(1.f + Warm, 1.f + Warm * 0.45f, 1.f) * Glow);
	Atmosphere->SetMultiScatteringFactor(RCLight::Get(TEXT("multi"), bKitchen ? 1.f : 2.f));
	Clouds->SetSkyLightCloudBottomOcclusion(RCLight::Get(TEXT("nubeocc"), 0.f));

	Fog->SetWorldLocation(FVector(0, 0, bKitchen ? -1400 : -1600));
	// Sobre las nubes va sin niebla: con ella el mar de nubes queda tapado por una pared gris
	Fog->SetFogDensity(bKitchen ? 0.004f : 0.f);
	Fog->SetFogHeightFalloff(bKitchen ? 0.2f : 1.6f);
	Fog->SetStartDistance(bKitchen ? 6000.f : 1500.f);
	Fog->SetFogInscatteringColor(bKitchen ? FLinearColor(0.35f, 0.27f, 0.16f) : FLinearColor(0.45f, 0.4f, 0.42f));

	// El material del motor trae muy pocas nubes (cobertura -0.2): aquí hace falta un mar de nubes
	double Coverage = 0.0, Density = 0.08, Layer = 1.35, Scale = 30;
#if RC_PRUEBAS
	// Para comparar sin recompilar: -RCClouds=cobertura/densidad/alto de la capa en km/escala del dibujo en km
	FString CloudText;
	TArray<FString> CloudPart;
	if (FParse::Value(FCommandLine::Get(), TEXT("RCClouds="), CloudText) && CloudText.ParseIntoArray(CloudPart, TEXT("/")) == 4)
	{
		Coverage = FCString::Atod(*CloudPart[0]);
		Density = FCString::Atod(*CloudPart[1]);
		Layer = FCString::Atod(*CloudPart[2]);
		Scale = FCString::Atod(*CloudPart[3]);
	}
#endif
	if (UMaterialInterface* Base = bKitchen ? nullptr : Clouds->GetMaterial())
	{
		UMaterialInstanceDynamic* Sea = Cast<UMaterialInstanceDynamic>(Base);
		if (!Sea) Sea = UMaterialInstanceDynamic::Create(Base, this);
		Sea->SetScalarParameterValue(TEXT("Cloud_GlobalCoverage"), static_cast<float>(Coverage));
		Sea->SetScalarParameterValue(TEXT("Cloud_GlobalDensity"), RCLight::Get(TEXT("dens"), static_cast<float>(Density)));
		const float Scatter = RCLight::Get(TEXT("disp"), 0.85f); // cuánto se aclara la nube por dentro
		Sea->SetVectorParameterValue(TEXT("Multiscatter_Controls"), FLinearColor(Scatter, 0.25f, 0.18f, 1.f));
		Sea->SetScalarParameterValue(TEXT("Layout_CloudGlobalScale"), static_cast<float>(Scale));
#if RC_PRUEBAS
		static bool bListed = false;
		if (!bListed)
		{
			bListed = true;
			TArray<FMaterialParameterInfo> Infos;
			TArray<FGuid> Ids;
			Sea->GetAllScalarParameterInfo(Infos, Ids);
			for (const FMaterialParameterInfo& Info : Infos) UE_LOG(LogCheesyDoesIt, Display, TEXT("[Nubes] %s = %.4f"), *Info.Name.ToString(), Sea->K2_GetScalarParameterValueByInfo(Info));
			Sea->GetAllVectorParameterInfo(Infos, Ids);
			for (const FMaterialParameterInfo& Info : Infos) UE_LOG(LogCheesyDoesIt, Display, TEXT("[Nubes] %s = %s"), *Info.Name.ToString(), *Sea->K2_GetVectorParameterValueByInfo(Info).ToString());
		}
#endif
		Clouds->SetMaterial(Sea);
		Clouds->SetLayerHeight(static_cast<float>(Layer));
	}
#if RC_PRUEBAS
	// Para comparar nieblas sin recompilar: -RCFog=densidad/caida/altura en m/inicio en m
	FString Text;
	TArray<FString> Part;
	if (FParse::Value(FCommandLine::Get(), TEXT("RCFog="), Text) && Text.ParseIntoArray(Part, TEXT("/")) == 4)
	{
		Fog->SetFogDensity(FCString::Atof(*Part[0]));
		Fog->SetFogHeightFalloff(FCString::Atof(*Part[1]));
		Fog->SetWorldLocation(FVector(0, 0, FCString::Atof(*Part[2]) * 100.f));
		Fog->SetStartDistance(FCString::Atof(*Part[3]) * 100.f);
	}
#endif

	FPostProcessSettings& S = Post->Settings;
	S.AutoExposureBias = RCLight::Get(TEXT("expo"), bKitchen ? 0.5f : 1.05f);
	S.ColorSaturation = FVector4(1.08, 1.08, 1.08, 1.0);
}

// La cueva: el sol entra por ocho agujeros, el relleno va pintado en la piedra y la niebla se pone sobre la imagen
void ARCEnvironment::ApplyCave()
{
	Atmosphere->SetVisibility(false);
	Clouds->SetVisibility(false);
	Fog->SetFogDensity(0.f);

	Sun->SetWorldRotation((-RCConv::Position(-0.5, 0.72, 0.48).GetSafeNormal()).Rotation());
	Sun->SetLightColor(FLinearColor(FColor::FromHex(TEXT("fff0d2"))));
	Sun->SetIntensity(RCLight::Get(TEXT("csol"), 7.5f * 1.12f)); // M_RC_Cueva_Sol devuelve el recorte dividido por 1,12
	Sun->LightingChannels.bChannel2 = true;
	UMaterialInterface* Mask = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_RC_Cueva_Sol.M_RC_Cueva_Sol"));
	if (!Mask) UE_LOG(LogCheesyDoesIt, Error, TEXT("Falta M_RC_Cueva_Sol: ejecuta Content/Python/create_cave_materials.py."));
	Sun->SetLightFunctionMaterial(Mask);
	Sun->MarkRenderStateDirty();

	// la cúpula M_RC_Cielo_cueva solo alumbra al ratón y a las piezas sueltas
	SkyLight->SetIntensity(RCLight::Get(TEXT("crelleno"), 1.f));
	SkyLight->bLowerHemisphereIsBlack = false;
	SkyLight->MarkRenderStateDirty();

	FPostProcessSettings& S = Post->Settings;
	CaveFog = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_RC_Cueva_Niebla.M_RC_Cueva_Niebla"));
	if (CaveFog) S.AddBlendable(CaveFog.Get(), 1.f);
	// sin Lumen: toda la luz rebotada está pintada
	S.bOverride_DynamicGlobalIlluminationMethod = S.bOverride_ReflectionMethod = true;
	S.DynamicGlobalIlluminationMethod = EDynamicGlobalIlluminationMethod::None;
	S.ReflectionMethod = EReflectionMethod::None;
	// el material lleva la oclusión a cero; sin esto Unreal apaga también el brillo pintado de lo que está cerca
	S.bOverride_AmbientOcclusionStaticFraction = true;
	S.AmbientOcclusionStaticFraction = 0.f;
	S.bOverride_AutoExposureMinBrightness = S.bOverride_AutoExposureMaxBrightness = true;
	S.AutoExposureMinBrightness = S.AutoExposureMaxBrightness = 0.f;
	S.AutoExposureBias = RCLight::Get(TEXT("cexpo"), FMath::Log2(1.05f) + 0.46f);
	S.ColorSaturation = FVector4(1.0, 1.0, 1.0, 1.0);
}

void ARCEnvironment::LeaveCave()
{
	FPostProcessSettings& S = Post->Settings;
	if (CaveFog) S.RemoveBlendable(CaveFog.Get());
	CaveFog = nullptr;
	S.bOverride_DynamicGlobalIlluminationMethod = S.bOverride_ReflectionMethod = false;
	S.bOverride_AmbientOcclusionStaticFraction = false;
	Sun->LightingChannels.bChannel2 = false;
	Sun->SetLightFunctionMaterial(nullptr);
	Sun->MarkRenderStateDirty();
}

// Los tres recorridos del vals traen su propio cielo (ARCVals): aquí van la luz, la niebla y la exposición que lo acompañan.
void ARCEnvironment::ApplySky(const FString& Kind)
{
	FPostProcessSettings& S = Post->Settings;
	if (Kind.IsEmpty() || Kind == TEXT("plaza")) return; // la Plaza se ilumina en ApplyMadrid; lo que cambia aquí lo vuelve a poner Apply en cada nivel

	if (Kind == TEXT("cueva"))
	{
		ApplyCave();
		return;
	}
	if (Kind == TEXT("taller"))
	{
		// [taller] cuarto cerrado de noche: el relleno y los reflejos salen de la cúpula M_RC_Cielo_taller
		Atmosphere->SetVisibility(false);
		Clouds->SetVisibility(false);
		Sun->SetVisibility(false);
		RoomFill = RCLight::Get(TEXT("trelleno"), 1.f);
		RoomBare = RCLight::Get(TEXT("trellenosin"), 0.7f);
		MatchLumen();
		SkyLight->bLowerHemisphereIsBlack = false;
		SkyLight->MarkRenderStateDirty();
		// la niebla recta del prototipo va de 26 a 215 m; esta es algo más suave porque Unreal la mezcla antes del tono. Si cambia, cambiar WORKSHOP_FOG en rc_vals_shaders.py
		Fog->SetWorldLocation(FVector::ZeroVector);
		Fog->SetFogDensity(RCLight::Get(TEXT("tniebla"), 0.085f));
		Fog->SetFogHeightFalloff(0.001f);
		Fog->SetStartDistance(2600.f);
		Fog->SetFogCutoffDistance(60000.f);
		Fog->SetFogInscatteringColor(FLinearColor(FColor::FromHex(TEXT("203a78"))));
		S.bOverride_AutoExposureMinBrightness = S.bOverride_AutoExposureMaxBrightness = true;
		S.AutoExposureMinBrightness = S.AutoExposureMaxBrightness = 0.f;
		S.AutoExposureBias = RCLight::Get(TEXT("texpo"), FMath::Log2(1.05f) + 0.46f);
		S.ColorSaturation = FVector4(1.0, 1.0, 1.0, 1.0);
		return;
	}

	if (Kind == TEXT("puerto"))
	{
		// [puerto] atardecer sobre la bahía: el sol entra bajo por la izquierda y el relleno sale de la cúpula M_RC_Cielo_puerto
		Atmosphere->SetVisibility(false);
		Clouds->SetVisibility(false);
		Sun->SetWorldRotation((-RCConv::Position(-0.74, 0.4, -0.5).GetSafeNormal()).Rotation());
		Sun->SetLightColor(FLinearColor(FColor::FromHex(TEXT("ffa055"))));
		Sun->SetIntensity(RCLight::Get(TEXT("psol"), 7.f));
		SkyLight->SetIntensity(RCLight::Get(TEXT("prelleno"), 3.75f));
		SkyLight->SetLightColor(FLinearColor(0.613f, 0.96f, 1.f)); // el prototipo suma una luz azulada desde arriba
		SkyLight->bLowerHemisphereIsBlack = true;
		SkyLight->SetLowerHemisphereColor(FLinearColor(0.0913f, 0.0285f, 0.0597f));
		SkyLight->MarkRenderStateDirty();
		// el mar lleva su propia bruma. El corte deja limpia la cúpula, a 3 km
		Fog->SetWorldLocation(FVector::ZeroVector);
		Fog->SetFogDensity(RCLight::Get(TEXT("pniebla"), 0.0164f));
		Fog->SetFogHeightFalloff(0.001f);
		Fog->SetStartDistance(12000.f);
		Fog->SetFogCutoffDistance(240000.f);
		Fog->SetFogInscatteringColor(FLinearColor(0.506f, 0.164f, 0.119f));
		S.bOverride_AutoExposureMinBrightness = S.bOverride_AutoExposureMaxBrightness = true;
		S.AutoExposureMinBrightness = S.AutoExposureMaxBrightness = 0.f;
		S.AutoExposureBias = RCLight::Get(TEXT("pexpo"), FMath::Log2(1.05f) + 0.46f);
		S.ColorSaturation = FVector4(1.0, 1.0, 1.0, 1.0);
		return;
	}	if (Kind == TEXT("japon"))
	{
		// [japon] amanecer sobre el lago: el sol entra bajo por la izquierda y el relleno sale de la cúpula M_RC_Cielo_japon
		Atmosphere->SetVisibility(false);
		Clouds->SetVisibility(false);
		Sun->SetWorldRotation((-RCConv::Position(-0.66, 0.48, -0.40).GetSafeNormal()).Rotation());
		Sun->SetLightColor(FLinearColor(FColor::FromHex(TEXT("ffae78"))));
		Sun->SetIntensity(RCLight::Get(TEXT("jsol"), 5.6f));
		SkyLight->SetIntensity(RCLight::Get(TEXT("jrelleno"), 3.02f));
		SkyLight->SetLightColor(FLinearColor(0.705f, 1.f, 0.699f)); // el prototipo suma una luz azulada desde arriba
		SkyLight->bLowerHemisphereIsBlack = true;
		SkyLight->SetLowerHemisphereColor(FLinearColor(0.0516f, 0.0293f, 0.0811f));
		SkyLight->MarkRenderStateDirty();
		// el lago lleva su propia bruma. El corte deja limpia la cúpula, a 900 m
		Fog->SetWorldLocation(FVector::ZeroVector);
		Fog->SetFogDensity(RCLight::Get(TEXT("jniebla"), 0.0617f));
		Fog->SetFogHeightFalloff(0.001f);
		Fog->SetStartDistance(9000.f);
		Fog->SetFogCutoffDistance(80000.f);
		Fog->SetFogInscatteringColor(FLinearColor(0.462f, 0.162f, 0.202f));
		S.bOverride_AutoExposureMinBrightness = S.bOverride_AutoExposureMaxBrightness = true;
		S.AutoExposureMinBrightness = S.AutoExposureMaxBrightness = 0.f;
		S.AutoExposureBias = RCLight::Get(TEXT("jexpo"), 0.46f);
		S.ColorSaturation = FVector4(1.0, 1.0, 1.0, 1.0);
		return;
	}	if (Kind == TEXT("china"))
	{
		// [china] mañana de jade y oro: el sol entra por la derecha y el relleno sale de la cúpula M_RC_Cielo_china
		Atmosphere->SetVisibility(false);
		Clouds->SetVisibility(false);
		Sun->SetWorldRotation((-RCConv::Position(0.70, 0.46, -0.42).GetSafeNormal()).Rotation());
		Sun->SetLightColor(FLinearColor(FColor::FromHex(TEXT("ffb060"))));
		Sun->SetIntensity(RCLight::Get(TEXT("nsol"), 7.4f));
		SkyLight->SetIntensity(RCLight::Get(TEXT("nrelleno"), 3.99f));
		SkyLight->SetLightColor(FLinearColor(0.604f, 0.888f, 1.f)); // el prototipo suma una luz celeste desde arriba
		SkyLight->bLowerHemisphereIsBlack = true;
		SkyLight->SetLowerHemisphereColor(FLinearColor(0.1001f, 0.0565f, 0.0492f));
		SkyLight->MarkRenderStateDirty();
		// las nubes llevan su propia bruma. El corte deja limpia la cúpula, a 900 m
		Fog->SetWorldLocation(FVector::ZeroVector);
		Fog->SetFogDensity(RCLight::Get(TEXT("nniebla"), 0.0637f));
		Fog->SetFogHeightFalloff(0.001f);
		Fog->SetStartDistance(7800.f);
		Fog->SetFogCutoffDistance(80000.f);
		Fog->SetFogInscatteringColor(FLinearColor(FColor::FromHex(TEXT("5d8f80"))));
		S.bOverride_AutoExposureMinBrightness = S.bOverride_AutoExposureMaxBrightness = true;
		S.AutoExposureMinBrightness = S.AutoExposureMaxBrightness = 0.f;
		S.AutoExposureBias = RCLight::Get(TEXT("nexpo"), 0.46f);
		S.ColorSaturation = FVector4(1.0, 1.0, 1.0, 1.0);
		return;
	}
	if (Kind == TEXT("abuela"))
	{
		// [abuela] tarde de lluvia en una cocina: sol cálido desde arriba y, de la cúpula M_RC_Cielo_abuela, el relleno y los reflejos del cuarto
		Atmosphere->SetVisibility(false);
		Clouds->SetVisibility(false);
		Sun->SetWorldRotation((-RCConv::Position(0.42, 0.86, 0.22).GetSafeNormal()).Rotation());
		Sun->SetLightColor(FLinearColor(FColor::FromHex(TEXT("ffbe78"))));
		Sun->SetIntensity(RCLight::Get(TEXT("asol"), 5.2f));
		RoomFill = RCLight::Get(TEXT("arelleno"), 6.f);
		RoomBare = RCLight::Get(TEXT("arellenosin"), 0.8f);
		MatchLumen();
		SkyLight->bLowerHemisphereIsBlack = false;
		SkyLight->MarkRenderStateDirty();
		// si cambia la niebla, cambiar KITCHEN_FOG en rc_vals_shaders.py: las ventanas la descuentan
		Fog->SetWorldLocation(FVector::ZeroVector);
		Fog->SetFogDensity(RCLight::Get(TEXT("aniebla"), 0.055f));
		Fog->SetFogHeightFalloff(0.001f);
		Fog->SetStartDistance(9000.f);
		Fog->SetFogCutoffDistance(60000.f);
		Fog->SetFogInscatteringColor(FLinearColor(FColor::FromHex(TEXT("234654"))));
		S.bOverride_AutoExposureMinBrightness = S.bOverride_AutoExposureMaxBrightness = true;
		S.AutoExposureMinBrightness = S.AutoExposureMaxBrightness = 0.f;
		S.AutoExposureBias = RCLight::Get(TEXT("aexpo"), FMath::Log2(1.05f) + 0.46f);
		S.ColorSaturation = FVector4(1.0, 1.0, 1.0, 1.0);
		return;
	}




	struct FHour { FVector ToSun; const TCHAR* Sun; float SunPower; const TCHAR* Fog; float FogStart; float Exposure; };
	const FHour Hour = Kind == TEXT("aurora") ? FHour{RCConv::Position(0.45, 0.8, 0.4), TEXT("fff0dc"), 2.8f, TEXT("3f7390"), 7000.f, 1.05f}
		: Kind == TEXT("alba") ? FHour{RCConv::Position(-0.4, 0.75, 0.45), TEXT("ffd9b0"), 3.f, TEXT("c88f98"), 8000.f, 1.f}
		: FHour{RCConv::Position(-0.45, 0.8, 0.4), TEXT("fff0dc"), 2.8f, TEXT("6f6595"), 7000.f, 1.05f};

	Atmosphere->SetVisibility(false);
	Clouds->SetVisibility(false); // el mar de nubes es una malla propia
	Sun->SetWorldRotation((-Hour.ToSun.GetSafeNormal()).Rotation());
	Sun->SetLightColor(FLinearColor(FColor::FromHex(Hour.Sun)));
	Sun->SetIntensity(RCLight::Get(TEXT("vsol"), Hour.SunPower));
	SkyLight->SetIntensity(RCLight::Get(TEXT("vrelleno"), 1.5f));
	SkyLight->bLowerHemisphereIsBlack = false; // la cúpula ya tiene color por debajo del horizonte
	SkyLight->MarkRenderStateDirty();

	// la niebla recta del prototipo va de FogStart a 330 m; esta llega a la mitad en el mismo sitio
	Fog->SetWorldLocation(FVector::ZeroVector);
	Fog->SetFogDensity(RCLight::Get(TEXT("vniebla"), 0.077f));
	Fog->SetFogHeightFalloff(0.001f);
	Fog->SetStartDistance(Hour.FogStart);
	Fog->SetFogCutoffDistance(60000.f); // la cúpula, a 900 m, queda limpia
	Fog->SetFogInscatteringColor(FLinearColor(FColor::FromHex(Hour.Fog)));

	// exposición fija: el prototipo no la adapta y la luz de aviso debe verse siempre igual
	S.bOverride_AutoExposureMinBrightness = S.bOverride_AutoExposureMaxBrightness = true;
	S.AutoExposureMinBrightness = S.AutoExposureMaxBrightness = 0.f;
	S.AutoExposureBias = RCLight::Get(TEXT("vexpo"), FMath::Log2(Hour.Exposure) + 0.46f);
	S.ColorSaturation = FVector4(1.0, 1.0, 1.0, 1.0);
}
