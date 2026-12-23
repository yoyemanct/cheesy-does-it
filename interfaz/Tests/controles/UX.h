#pragma once
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <memory>
#include <functional>
#include <initializer_list>
#include <algorithm>
using int32=int32_t;using uint8=uint8_t;using TCHAR=wchar_t;
#define TEXT(x) L##x
#define UCLASS(...)
#define UPROPERTY(...)
#define GENERATED_BODY(...)
#define UE_LOG(...) do{}while(0)
#define UE_DOUBLE_HALF_PI 1.5707963267948966
#define UE_DOUBLE_TWO_PI 6.283185307179586
struct FString{std::wstring S;FString()=default;FString(const TCHAR*c):S(c){}FString(std::wstring s):S(s){}const TCHAR*operator*()const{return S.c_str();}bool Contains(const TCHAR*t)const{return S.find(t)!=S.npos;}bool operator<(const FString&o)const{return S<o.S;}};
inline FString operator+(const FString&a,const FString&b){return a.S+b.S;}inline FString operator/(const FString&a,const TCHAR*b){return a.S+L"/"+b;}
struct FName{FString ToString()const{return{};}};
template<class T>struct TArray{std::vector<T>v;int32 Num()const{return(int32)v.size();}int32 Add(const T&x){v.push_back(x);return Num()-1;}T&Add_GetRef(const T&x){v.push_back(x);return v.back();}void Init(const T&x,int32 n){v.assign(n,x);}void Reset(){v.clear();}void Reserve(int32 n){v.reserve(n);}bool IsValidIndex(int32 i)const{return i>=0&&i<Num();}T&operator[](int32 i){return v.at(i);}const T&operator[](int32 i)const{return v.at(i);}auto begin(){return v.begin();}auto end(){return v.end();}auto begin()const{return v.begin();}auto end()const{return v.end();}template<class P>T*FindByPredicate(P p){for(auto&x:v)if(p(x))return&x;return nullptr;}template<class P>bool ContainsByPredicate(P p)const{for(auto&x:v)if(p(x))return true;return false;}template<class P>void Sort(P p){std::sort(v.begin(),v.end(),p);}};
template<class K,class V>struct TPair{K Key;V Value;};
template<class K,class V>struct TMap{std::vector<TPair<K,V>>v;V&FindOrAdd(const K&k){for(auto&p:v)if(!(p.Key<k)&&!(k<p.Key))return p.Value;v.push_back({k,V()});return v.back().Value;}int32 Num()const{return(int32)v.size();}auto begin()const{return v.begin();}auto end()const{return v.end();}};
template<class T>struct TSet{std::set<T>v;void Add(const T&x){v.insert(x);}void Remove(const T&x){v.erase(x);}bool Contains(const T&x)const{return v.count(x);}void Reset(){v.clear();}};
template<class T>struct TObjectPtr{T*p=nullptr;TObjectPtr()=default;TObjectPtr(T*q):p(q){}operator T*()const{return p;}T*operator->()const{return p;}};
template<class T>struct TSharedPtr{std::shared_ptr<T>p;T*operator->()const{return p.get();}bool IsValid()const{return!!p;}explicit operator bool()const{return!!p;}};template<class T>struct TSharedRef{std::shared_ptr<T>p;};
template<class F>struct TFunction:std::function<F>{using std::function<F>::function;};
struct FMath{template<class A,class B>static auto Min(A a,B b){static_assert(std::is_same_v<A,B>);return a<b?a:b;}template<class A,class B>static auto Max(A a,B b){static_assert(std::is_same_v<A,B>);return a>b?a:b;}template<class T>static T Clamp(T x,T a,T b){return x<a?a:x>b?b:x;}static double Frac(double x){return x-std::floor(x);}static double Exp(double x){return std::exp(x);}static double Sin(double x){return std::sin(x);}static double Cos(double x){return std::cos(x);}static double Square(double x){return x*x;}static float Abs(float x){return std::fabs(x);}};
struct FVector{double X=0,Y=0,Z=0;FVector()=default;explicit FVector(double a):X(a),Y(a),Z(a){}FVector(double a,double b,double c):X(a),Y(b),Z(c){}FVector operator*(double k)const{return{X*k,Y*k,Z*k};}static const FVector ZeroVector;};
struct FRotator{static const FRotator ZeroRotator;};struct FQuat{FQuat(double,double,double,double){}static const FQuat Identity;};
struct FTransform{FTransform(){}FTransform(const FQuat&,const FVector&,const FVector&){}static const FTransform Identity;};
struct FColor{static FColor FromHex(const FString&){return{};}};struct FLinearColor{FLinearColor(float,float,float,float=1){}explicit FLinearColor(const FColor&){}};
struct UObject{};
struct UMaterialInterface:UObject{};struct UMaterialInstanceDynamic:UMaterialInterface{static UMaterialInstanceDynamic*Create(UMaterialInterface*,UObject*);void SetVectorParameterValue(const TCHAR*,const FLinearColor&);void SetScalarParameterValue(const TCHAR*,float);};
struct USceneComponent:UObject{int32 GetNumChildrenComponents()const;USceneComponent*GetChildComponent(int32)const;void SetVisibility(bool,bool=false);void SetRelativeLocationAndRotation(const FVector&,const FQuat&);void SetRelativeRotation(const FQuat&);void SetRelativeScale3D(const FVector&);};
struct UStaticMeshComponent:USceneComponent{TArray<FName>GetMaterialSlotNames()const;void SetMaterial(int32,UMaterialInterface*);};
struct UInstancedStaticMeshComponent:UStaticMeshComponent{void SetNumCustomDataFloats(int32);void SetCustomDataValue(int32,int32,float,bool=false);bool BatchUpdateInstancesTransforms(int32,const TArray<FTransform>&,bool,bool,bool);};
struct AActor:UObject{struct{bool bCanEverTick;}PrimaryActorTick;USceneComponent*RootComponent;template<class T>T*CreateDefaultSubobject(const TCHAR*);virtual void BeginPlay(){}void SetActorHiddenInGame(bool);};
struct ARCMenuScene;
template<class T,class U>T*Cast(U*u){return static_cast<T*>(u);}
template<class T>T*LoadObject(UObject*,const TCHAR*);
struct FPackageName{static bool DoesPackageExist(const FString&);};struct FPaths{static FString ProjectContentDir();};struct FFileHelper{static bool LoadFileToString(FString&,const TCHAR*);};
struct FJsonObject;struct FJsonValue{TSharedPtr<FJsonObject>AsObject()const;};struct FJsonObject{bool TryGetNumberField(const TCHAR*,double&)const;bool TryGetArrayField(const TCHAR*,const TArray<TSharedPtr<FJsonValue>>*&)const;bool TryGetObjectField(const TCHAR*,const TSharedPtr<FJsonObject>*&)const;FString GetStringField(const TCHAR*)const;};
struct JR{};template<class T=TCHAR>struct TJsonReaderFactory{static JR Create(const FString&);};struct FJsonSerializer{static bool Deserialize(const JR&,TSharedPtr<FJsonObject>&);};
struct FKey{int k=0;bool g=false;bool IsGamepadKey()const{return g;}bool operator==(const FKey&o)const{return k==o.k;}bool operator<(const FKey&o)const{return k<o.k;}};
struct EKeys{enum{b=1};
#define K(n,i,g) static inline const FKey n{i,g};
K(W,1,0)K(A,2,0)K(S,3,0)K(D,4,0)K(SpaceBar,5,0)K(Up,6,0)K(Down,7,0)K(Left,8,0)K(Right,9,0)K(Enter,10,0)K(RightShift,11,0)K(Escape,12,0)K(P,13,0)
K(Gamepad_Special_Right,20,1)K(Gamepad_FaceButton_Bottom,21,1)K(Gamepad_DPad_Up,22,1)K(Gamepad_DPad_Down,23,1)K(Gamepad_DPad_Left,24,1)K(Gamepad_DPad_Right,25,1)K(Gamepad_LeftX,26,1)K(Gamepad_LeftY,27,1)};
struct FDev{int32 i;int32 GetId()const{return i;}};struct FKeyEvent{FKey k;int32 d=0;float a=0;FKey GetKey()const{return k;}FDev GetInputDeviceId()const{return{d};}bool IsRepeat()const{return false;}float GetAnalogValue()const{return a;}};using FAnalogInputEvent=FKeyEvent;
struct FSlateApplication{};struct ICursor{};
struct IInputProcessor{virtual ~IInputProcessor(){}virtual void Tick(const float,FSlateApplication&,TSharedRef<ICursor>)=0;virtual bool HandleKeyDownEvent(FSlateApplication&,const FKeyEvent&){return 0;}virtual bool HandleKeyUpEvent(FSlateApplication&,const FKeyEvent&){return 0;}virtual bool HandleAnalogInputEvent(FSlateApplication&,const FAnalogInputEvent&){return 0;}virtual const TCHAR*GetDebugName()const{return L"";}};
