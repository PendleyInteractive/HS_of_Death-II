#include <initializer_list>
#include "../Source/HSII/ShopRules.h"
int main(){
 for(int s=0;s<=3;++s)for(int d=0;d<10;++d)
 if(ShopRules::Unlock(s,d)!=(s==2&&d==6))return 1;
 int digit=0;
 for(int i=1;i<=10;++i){digit=ShopRules::Rotate(digit);if(digit!=i%10)return 2;}
 if(ShopRules::Seconds(1)<=ShopRules::Seconds(-1))return 3;
 for(int t=-1;t<=1;t+=2){
 if(ShopRules::Outcome(0,true,t)!=-1||ShopRules::Outcome(1,false,t)!=0)return 4;
 if(ShopRules::Outcome(1,true,t)!=(t==1?2:1))return 5;
 }
 for(int a=0;a<10;a++)for(int b=0;b<10;b++)for(int c=0;c<10;c++){
 int progress=ShopRules::Chime(ShopRules::Chime(ShopRules::Chime(0,a),b),c);
 if((progress==3)!=(a==4&&b==0&&c==6))return 6;
 }
 // Pursuit is slower for a trusted player, faster in the dark, and catches only at close range.
 if(!(ShopRules::StalkerSpeed(1,true)<ShopRules::StalkerSpeed(-1,true)))return 7;
 if(!(ShopRules::StalkerSpeed(-1,true)<ShopRules::StalkerSpeed(-1,false)))return 8;
 if(!ShopRules::Caught(50)||ShopRules::Caught(200))return 9;
 // The fastest pursuer still loses to a running player (445 units/s).
 if(ShopRules::StalkerSpeed(-1,false)>=445)return 10;
 // Dialogue: asking about the chimes is a one-time extra choice that does not change trust.
 if(ShopRules::Choices(false)!=3||ShopRules::Choices(true)!=2)return 11;
 if(ShopRules::Reply(0)!=1||ShopRules::Reply(1)!=-1||ShopRules::Reply(2)!=0)return 12;
 // The hunt: hiding with held breath is silent, running carries furthest.
 if(ShopRules::Noise(true,true,false,false)!=0.f)return 13;
 if(!(ShopRules::Noise(false,false,true,true)>ShopRules::Noise(false,false,false,true)))return 14;
 if(!(ShopRules::Noise(true,false,false,false)<ShopRules::Noise(false,false,false,true)))return 15;
 if(!ShopRules::Heard(350,200)||ShopRules::Heard(0,10))return 16;
 // Breath runs out at six seconds, the stun lasts three.
 if(ShopRules::BreathLeft(0)!=6.f||ShopRules::BreathLeft(6)!=0.f||ShopRules::BreathLeft(9)!=0.f)return 17;
 if(!ShopRules::Stunned(0)||!ShopRules::Stunned(2.9f)||ShopRules::Stunned(3)||ShopRules::Stunned(-1))return 18;
 // A chasing hunter beats walking (240) and loses to running (445).
 if(!(ShopRules::HunterSpeed(true)>240&&ShopRules::HunterSpeed(true)<445&&ShopRules::HunterSpeed(false)<240))return 19;
 // The house: darkness drains sanity, the torch slows it, light holds it and steadies it to 65 only.
 using namespace ShopRules;
 if(!(SanityStep(50,false,false,1)<SanityStep(50,false,true,1)&&SanityStep(50,false,true,1)<50))return 20;
 if(!(SanityStep(50,true,false,1)>50)||SanityStep(80,true,false,10)!=80.f||SanityStep(64.9f,true,false,10)!=65.f)return 21;
 if(SanityStep(0.1f,false,false,5)!=0.f||Pills(90)!=100.f||Pills(10)!=40.f)return 22;
 if(Tier(100)!=0||Tier(55)!=1||Tier(30)!=2||Tier(5)!=3)return 23;
 for(int t=0;t<3;++t)if(!(DirectorGap(t+1)<DirectorGap(t)))return 24;
 if(Battery(50,false,10)!=50.f||!(Battery(50,true,10)<50)||Battery(1,true,10)!=0.f)return 25;
 if(!CanOverload(25)||CanOverload(24)||Overload(30)!=5.f||Overload(10)!=0.f)return 26;
 if(!HuntStarts(19,120)||HuntStarts(21,500)||HuntStarts(5,60))return 27;
 if(!(GhostSpeed(true)>240&&GhostSpeed(true)<445&&GhostSpeed(false)<240))return 28;
 // Chapter one: locks, drawer code, play clock.
 if(LocksDone(0)||LocksDone(3)||LocksDone(6)||!LocksDone(7)||!LocksDone(15))return 29;
 if(!DrawerOpens(406)||DrawerOpens(460)||DrawerOpens(0)||DrawerOpens(640))return 30;
 if(ItemDigit(2)*100+ItemDigit(0)*10+ItemDigit(1)!=DrawerCode)return 31;
 if(ItemDigit(0)*100+ItemDigit(1)*10+ItemDigit(2)==DrawerCode)return 32;
 if(!CountsAsPlay(0)||!CountsAsPlay(9)||!CountsAsPlay(11))return 33;
 for(int p:{1,2,3,5,6,7,8,10})if(CountsAsPlay(p))return 34;
 if(!(FirstHuntDelay>0&&FirstRings==4))return 35;
 return 0;
}
