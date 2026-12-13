#pragma once
namespace ShopRules {
constexpr int Chime(int progress,int input){
 return progress==0?(input==4?1:0):progress==1?(input==0?2:0):progress==2&&input==6?3:0;
}
constexpr int Rotate(int digit){return (digit+1)%10;}
constexpr bool Unlock(int stage,int digit){return stage==2&&digit==6;}
constexpr int Seconds(int trust){return trust>0?16:9;}
constexpr int Outcome(float left,bool exited,int trust){
 return left<=0?-1:exited?(trust>0?2:1):0;
}
// The presence in the machine room moves faster for a player who went alone, and faster still in the dark.
constexpr float StalkerSpeed(int trust,bool torch){return (trust>0?150.f:210.f)*(torch?1.f:1.3f);}
constexpr bool Caught(float distance){return distance<90.f;}
// Keeper dialogue: 0 show the card, 1 hide it, 2 ask about the chimes (only once).
constexpr int Choices(bool asked){return asked?2:3;}
constexpr int Reply(int choice){return choice==0?1:choice==1?-1:0;}
// The hunt: how far the player can be heard (cm). Hiding and holding your breath is silent.
constexpr float Noise(bool hidden,bool holding,bool running,bool moving){
 return hidden?(holding?0.f:150.f):running?900.f:moving?350.f:120.f;
}
constexpr bool Heard(float noise,float distance){return distance<noise;}
// Breath can be held for six seconds. When it runs out the player gasps.
constexpr float BreathLeft(float held){return held>=6.f?0.f:6.f-held;}
// An overloaded torch stuns the hunter for three seconds.
constexpr bool Stunned(float since){return since>=0.f&&since<3.f;}
// It patrols slowly. Chasing, it outpaces a walking player (240) but not a running one (445).
constexpr float HunterSpeed(bool chasing){return chasing?290.f:120.f;}
}
