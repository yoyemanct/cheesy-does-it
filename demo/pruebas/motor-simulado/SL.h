#pragma once
#include "UE.h"
struct EVisibility{static const EVisibility Visible,HitTestInvisible;};
struct FFontOutlineSettings{FFontOutlineSettings(int32=0,FLinearColor=FLinearColor()){}};
enum class EFontHinting:uint8{Default};
struct FSlateFontInfo{FFontOutlineSettings OutlineSettings;FSlateFontInfo()=default;FSlateFontInfo(const FString&,float,EFontHinting=EFontHinting::Default,const FFontOutlineSettings& =FFontOutlineSettings()){}FSlateFontInfo(const TCHAR*,float,EFontHinting=EFontHinting::Default){}};
namespace ESlateBrushDrawType{enum Type{NoDrawType,Box,Border,Image,RoundedBox};}
struct FSlateBrush{ESlateBrushDrawType::Type DrawAs=ESlateBrushDrawType::Image;FVector2D ImageSize;void SetResourceObject(UObject*){}};
struct FSlateColorBrush:FSlateBrush{FSlateColorBrush(const FLinearColor&){}};
struct FSlateRoundedBoxBrush:FSlateBrush{FSlateRoundedBoxBrush(const FLinearColor&,float){}};
struct FSlateLayoutTransform{explicit FSlateLayoutTransform(const FVector2f&){}explicit FSlateLayoutTransform(float=1,const FVector2f& =FVector2f()){}};
struct FSlateRenderTransform{FSlateRenderTransform()=default;explicit FSlateRenderTransform(const FQuat2f&){}};
struct FPaintGeometry{};
struct FGeometry{float Scale=1;FVector2D GetLocalSize()const{return{};}FVector2D AbsoluteToLocal(const FVector2D&)const{return{};}FPaintGeometry ToPaintGeometry()const{return{};}FPaintGeometry ToPaintGeometry(const FVector2f&,const FSlateLayoutTransform&)const{return{};}FPaintGeometry ToPaintGeometry(const FVector2f&,const FSlateLayoutTransform&,const FSlateRenderTransform&,const FVector2f& =FVector2f(.5f,.5f))const{return{};}};
struct FSlateRect{};struct FPaintArgs{};struct FWidgetStyle{};struct FSlateWindowElementList{};
enum class ESlateDrawEffect:uint8{None};
struct FSlateDrawElement{
static void MakeBox(FSlateWindowElementList&,uint32,const FPaintGeometry&,const FSlateBrush*,ESlateDrawEffect=ESlateDrawEffect::None,const FLinearColor& =FLinearColor::White){}
static void MakeText(FSlateWindowElementList&,uint32,const FPaintGeometry&,const FString&,const FSlateFontInfo&,ESlateDrawEffect=ESlateDrawEffect::None,const FLinearColor& =FLinearColor::White){}
static void MakeLines(FSlateWindowElementList&,uint32,const FPaintGeometry&,TArray<FVector2f>,ESlateDrawEffect=ESlateDrawEffect::None,const FLinearColor& =FLinearColor::White,bool=true,float=1){}};
struct FKey{const char*n="";bool operator==(const FKey&o)const{return n==o.n;}bool IsGamepadKey()const{return false;}};
struct EKeys{static const FKey Up,Down,Left,Right,W,A,S,D,P,Enter,SpaceBar,Escape,Tab,LeftMouseButton,Gamepad_DPad_Up,Gamepad_DPad_Down,Gamepad_DPad_Left,Gamepad_DPad_Right,Gamepad_LeftStick_Up,Gamepad_LeftStick_Down,Gamepad_LeftStick_Left,Gamepad_LeftStick_Right,Gamepad_FaceButton_Bottom,Gamepad_FaceButton_Right,Gamepad_FaceButton_Top,Gamepad_LeftShoulder,Gamepad_RightShoulder,Gamepad_Special_Right;};
struct FInputDeviceId{int32 GetId()const{return 0;}};
struct FInputEvent{bool IsRepeat()const{return false;}FInputDeviceId GetInputDeviceId()const{return{};}};
struct FKeyEvent:FInputEvent{FKey GetKey()const{return{};}};struct FAnalogInputEvent:FKeyEvent{float GetAnalogValue()const{return 0;}};
struct FPointerEvent:FInputEvent{FVector2D GetCursorDelta()const{return{};}FVector2D GetScreenSpacePosition()const{return{};}FKey GetEffectingButton()const{return{};}bool IsMouseButtonDown(FKey)const{return false;}};
enum class EFocusCause:uint8{Mouse,SetDirectly};
struct SWidget;
struct FReply{static FReply Handled(){return{};}static FReply Unhandled(){return{};}FReply&SetUserFocus(TSharedRef<SWidget>,EFocusCause=EFocusCause::SetDirectly,bool=false){return*this;}};
struct SWidget:std::enable_shared_from_this<SWidget>{virtual~SWidget()=default;TSharedRef<SWidget>AsShared(){return TSharedRef<SWidget>(shared_from_this());}
template<class T>static TSharedRef<T>SharedThis(T*t){return TSharedRef<T>(std::static_pointer_cast<T>(static_cast<SWidget*>(t)->shared_from_this()));}
void SetCanTick(bool){}void ForceVolatile(bool){}void SetVisibility(TAttribute<EVisibility>){}virtual bool SupportsKeyboardFocus()const{return false;}
virtual void Tick(const FGeometry&,const double,const float){}
virtual int32 OnPaint(const FPaintArgs&,const FGeometry&,const FSlateRect&,FSlateWindowElementList&,int32,const FWidgetStyle&,bool)const=0;
virtual FVector2D ComputeDesiredSize(float)const=0;
virtual FReply OnKeyDown(const FGeometry&,const FKeyEvent&){return{};}virtual FReply OnKeyUp(const FGeometry&,const FKeyEvent&){return{};}virtual FReply OnAnalogValueChanged(const FGeometry&,const FAnalogInputEvent&){return{};}
virtual FReply OnMouseButtonDown(const FGeometry&,const FPointerEvent&){return{};}virtual FReply OnMouseButtonUp(const FGeometry&,const FPointerEvent&){return{};}virtual FReply OnMouseMove(const FGeometry&,const FPointerEvent&){return{};}};
struct SLeafWidget:SWidget{};
#define SLATE_BEGIN_ARGS(T) struct FArguments{FArguments()
#define SLATE_ARGUMENT(T,N) T _##N;
#define SLATE_END_ARGS() };
struct ICursor{};struct FSlateApplication;
struct IInputProcessor{virtual~IInputProcessor()=default;virtual void Tick(const float,FSlateApplication&,TSharedRef<ICursor>)=0;virtual bool HandleKeyDownEvent(FSlateApplication&,const FKeyEvent&){return false;}virtual bool HandleAnalogInputEvent(FSlateApplication&,const FAnalogInputEvent&){return false;}virtual bool HandleMouseButtonDownEvent(FSlateApplication&,const FPointerEvent&){return false;}};
struct FSlateFontMeasure{FVector2D Measure(const FString&,const FSlateFontInfo&,float=1)const{return{};}};
struct FSlateRenderer{TSharedRef<FSlateFontMeasure>GetFontMeasureService()const{return MakeShared<FSlateFontMeasure>();}};
struct FSlateApplication{static FSlateApplication&Get();static bool IsInitialized(){return true;}bool RegisterInputPreProcessor(TSharedPtr<IInputProcessor>,const int32=-1){return true;}void UnregisterInputPreProcessor(TSharedPtr<IInputProcessor>){}void SetAllUserFocus(const TSharedPtr<SWidget>&,EFocusCause=EFocusCause::SetDirectly){}bool SetKeyboardFocus(const TSharedPtr<SWidget>&,EFocusCause=EFocusCause::SetDirectly){return true;}FSlateRenderer*GetRenderer()const{return nullptr;}};
