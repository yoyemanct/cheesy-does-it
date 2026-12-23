#include "RCGame/RCDuelInput.h"
#include <cstdio>
int bad=0;
#define OK(c) do{if(!(c)){++bad;printf("FALLA %d %s\n",__LINE__,#c);}}while(0)
struct R{double x,z;bool j;};
int main(){FSlateApplication S;auto rd=[](FRCDuelInput&I,int s){R r;I.Read(s,r.x,r.z,r.j);return r;};
auto dn=[&](FRCDuelInput&I,FKey k,int d=0){return I.HandleKeyDownEvent(S,FKeyEvent{k,d});};
{FRCDuelInput I;I.Begin(2);TArray<int32>D;D.v={-1,-100};I.Assign(D);I.SetState(FRCDuelInput::EState::Playing);dn(I,EKeys::Right);dn(I,EKeys::SpaceBar);auto r=rd(I,0);OK(r.x==1&&r.j);OK(rd(I,1).x==0);OK(!I.Taken(1)&&I.Taken(0));}
{FRCDuelInput I;I.Begin(4);TArray<int32>D;D.v={7,-2,-1,3};I.Assign(D);I.SetState(FRCDuelInput::EState::Playing);dn(I,EKeys::A);dn(I,EKeys::Enter);dn(I,EKeys::Gamepad_DPad_Right,3);dn(I,EKeys::Gamepad_FaceButton_Bottom,7);OK(rd(I,2).x==-1);OK(rd(I,1).j&&!rd(I,1).x);OK(rd(I,3).x==1&&!rd(I,3).j);OK(rd(I,0).j);}
{FRCDuelInput I;I.Begin(2);TArray<int32>D;D.v={5,-100};I.Assign(D);I.SetState(FRCDuelInput::EState::Playing);OK(!dn(I,EKeys::W));OK(!rd(I,0).z);dn(I,EKeys::Gamepad_FaceButton_Bottom,9);OK(I.Taken(1)&&rd(I,1).j);}
{FRCDuelInput I;I.Begin(4);I.SetState(FRCDuelInput::EState::Playing);dn(I,EKeys::D);dn(I,EKeys::Left);OK(rd(I,0).x==1&&rd(I,1).x==-1);}
printf("controles: %d fallas\n",bad);return bad;}
