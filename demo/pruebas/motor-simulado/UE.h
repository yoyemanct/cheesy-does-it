#pragma once
// Doble mínimo de Unreal, escrito con las firmas de la documentación. Solo para revisar sintaxis y tipos.
#include <cmath>
#include <cstdint>
#include <cstring>
#include <functional>
#include <memory>
#include <string>
#include <type_traits>
#include <vector>
using int32=int32_t;using uint32=uint32_t;using uint8=uint8_t;using int64=int64_t;using TCHAR=wchar_t;using ANSICHAR=char;
#define TEXT(x) L##x
#define UCLASS(...)
#define USTRUCT(...)
#define UENUM(...)
#define UPROPERTY(...)
#define UFUNCTION(...)
#define GENERATED_BODY(...)
#define DECLARE_LOG_CATEGORY_EXTERN(A,B,C) struct A##T{};extern A##T A
#define DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(N,...) struct N{}
#define UE_LOG(C,V,F,...) do{(void)C;(void)F;}while(0)
#define check(x) do{}while(0)
#define NSLOCTEXT(N,K,S) FText(TEXT(S))
#define UE_BUILD_SHIPPING 0
struct FString{std::wstring S;FString()=default;FString(const TCHAR*c):S(c){}bool IsEmpty()const{return S.empty();}const TCHAR*operator*()const{return S.c_str();}friend FString operator/(const FString&a,const TCHAR*b){return FString((a.S+L"/"+b).c_str());}friend FString operator/(const FString&a,const FString&b){return a/ *b;}friend FString operator+(const FString&a,const TCHAR*b){return FString((a.S+b).c_str());}bool operator==(const FString&o)const{return S==o.S;}};
struct FName{};struct FText{FString S;FText()=default;explicit FText(const TCHAR*c):S(c){}static FText FromString(const FString&f){return FText(*f);}const FString&ToString()const{return S;}};
struct FU8{std::string s;operator const char*()const{return s.c_str();}};struct FWd{std::wstring s;operator const TCHAR*()const{return s.c_str();}};
inline const char*TCHAR_TO_UTF8(const TCHAR*){return"";}inline FWd UTF8_TO_TCHAR(const char*){return{};}
enum{INDEX_NONE=-1};
template<class T>struct TArray{std::vector<T>v;void Add(const T&x){v.push_back(x);}int32 AddUnique(const T&x){v.push_back(x);return 0;}void Insert(const T&x,int32 i){v.insert(v.begin()+i,x);}int32 Num()const{return(int32)v.size();}bool IsValidIndex(int32)const{return true;}T&operator[](int32 i){return v[i];}const T&operator[](int32 i)const{return v[i];}void Reset(){}void Reserve(int32){}};
template<class K,class V>struct TMap{K k;V v;V*Find(const K&){return&v;}const V*Find(const K&)const{return&v;}V&Add(const K&,const V&){return v;}V&FindOrAdd(const K&){return v;}V&operator[](const K&){return v;}void Reset(){}int32 Num()const{return 0;}};
template<class T>struct TSharedRef;
template<class T>struct TSharedPtr{std::shared_ptr<T>p;TSharedPtr()=default;TSharedPtr(std::nullptr_t){}TSharedPtr(std::shared_ptr<T>q):p(q){}template<class U,class=std::enable_if_t<std::is_convertible_v<U*,T*>>>TSharedPtr(const TSharedPtr<U>&o):p(o.p){}template<class U,class=std::enable_if_t<std::is_convertible_v<U*,T*>>>TSharedPtr(const TSharedRef<U>&o):p(o.p){}bool IsValid()const{return!!p;}explicit operator bool()const{return!!p;}T*Get()const{return p.get();}T*operator->()const{return p.get();}T&operator*()const{return*p;}void Reset(){p.reset();}TSharedRef<T>ToSharedRef()const{return TSharedRef<T>(p);}};
template<class T>struct TSharedRef{std::shared_ptr<T>p;explicit TSharedRef(std::shared_ptr<T>q):p(q){}template<class U,class=std::enable_if_t<std::is_convertible_v<U*,T*>>>TSharedRef(const TSharedRef<U>&o):p(o.p){}T*operator->()const{return p.get();}T&operator*()const{return*p;}};
template<class T,class...A>TSharedRef<T>MakeShared(A&&...a){return TSharedRef<T>(std::make_shared<T>(std::forward<A>(a)...));}
template<class T>struct TWeakPtr{std::weak_ptr<T>p;TWeakPtr()=default;template<class U>TWeakPtr(const TSharedRef<U>&o):p(o.p){}template<class U>TWeakPtr(const TSharedPtr<U>&o):p(o.p){}TSharedPtr<T>Pin()const{return TSharedPtr<T>(p.lock());}};
template<class T>struct TUniquePtr{std::unique_ptr<T>p;TUniquePtr()=default;TUniquePtr(std::unique_ptr<T>q):p(std::move(q)){}bool IsValid()const{return!!p;}T*Get()const{return p.get();}T*operator->()const{return p.get();}T&operator*()const{return*p;}explicit operator bool()const{return!!p;}};
template<class T,class...A>TUniquePtr<T>MakeUnique(A&&...a){return TUniquePtr<T>(std::make_unique<T>(std::forward<A>(a)...));}
template<class T>struct TObjectPtr{T*p=nullptr;operator T*()const{return p;}T*operator->()const{return p;}};
template<class T>struct TWeakObjectPtr{T*p=nullptr;TWeakObjectPtr()=default;TWeakObjectPtr(T*q):p(q){}bool IsValid()const{return p;}T*operator->()const{return p;}T*Get()const{return p;}};
template<class F>struct TFunction:std::function<F>{using std::function<F>::function;};
struct FVector2D;struct FVector2f{float X=0,Y=0;FVector2f()=default;FVector2f(float a,float b):X(a),Y(b){}explicit FVector2f(const FVector2D&);};
struct FVector2D{double X=0,Y=0;bool IsNearlyZero()const{return X==0&&Y==0;}FVector2D()=default;FVector2D(double a,double b):X(a),Y(b){}explicit FVector2D(const FVector2f&f):X(f.X),Y(f.Y){}static const FVector2D ZeroVector;};
struct FVector{double X=0,Y=0,Z=0;FVector()=default;explicit FVector(double a):X(a),Y(a),Z(a){}FVector(double a,double b,double c):X(a),Y(b),Z(c){}FVector operator*(double)const{return*this;}static const FVector ZeroVector;};
struct FRotator{static const FRotator ZeroRotator;};struct FQuat{FQuat(double,double,double,double){}};struct FIntPoint{int32 X=0,Y=0;};
struct FQuat2f{explicit FQuat2f(float){}};
struct FMath{template<class T>static T Min(T a,T b){return a<b?a:b;}template<class T>static T Max(T a,T b){return a>b?a:b;}template<class T>static T Clamp(T x,T a,T b){return Min(Max(x,a),b);}static double Clamp(double x,double a,double b){return Min(Max(x,a),b);}template<class T>static T Abs(T a){return a<0?-a:a;}static int32 RoundToInt32(float a){return(int32)lroundf(a);}static float RoundToFloat(float a){return roundf(a);}static float DegreesToRadians(float a){return a;}};
struct FColor{uint8 r,g,b;FColor(uint8 a,uint8 c,uint8 d):r(a),g(c),b(d){}};
struct FLinearColor{float R=0,G=0,B=0,A=1;FLinearColor()=default;FLinearColor(float,float,float,float=1){}explicit FLinearColor(const FColor&){}static const FLinearColor White;};
struct FGuid{};struct FDelegateHandle{};
struct FTransform{};struct FRandomStream{explicit FRandomStream(int32=0){}};
struct UObject{void AddToRoot(){}};
struct EEndPlayReason{enum Type{Quit};};
template<class T>struct TAttribute{template<class L>static TAttribute CreateLambda(L){return{};}};

struct FCommandLine{static const TCHAR*Get(){return L"";}};struct FParse{template<class T>static bool Value(const TCHAR*,const TCHAR*,T&){return false;}static bool Param(const TCHAR*,const TCHAR*){return false;}};struct FFileHelper{static bool LoadFileToString(FString&,const TCHAR*){return true;}};struct FPlatformMisc{static FString GetDefaultLocale(){return{};}};
