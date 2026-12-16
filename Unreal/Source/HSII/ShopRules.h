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

// THE HOUSE.
// Sanity (0-100) drains in the dark, more slowly by torchlight. A lit room stops the drain and slowly
// steadies the player, but only up to 65: past that only pills help.
constexpr float SanityStep(float s,bool lit,bool torch,float dt){
 const float n=lit?(s<65.f?(s+.25f*dt>65.f?65.f:s+.25f*dt):s):s-(torch?.35f:.9f)*dt;
 return n<0.f?0.f:n>100.f?100.f:n;
}
constexpr float Pills(float s){return s+30.f>100.f?100.f:s+30.f;}
// 0 calm, 1 uneasy, 2 haunted, 3 hunted. The house acts more often the lower it goes.
constexpr int Tier(float s){return s>70.f?0:s>40.f?1:s>15.f?2:3;}
constexpr float DirectorGap(int tier){return tier==0?28.f:tier==1?20.f:tier==2?13.f:9.f;}
// The phone torch empties in 250 s of use. An overload costs a quarter of a charge.
constexpr float Battery(float b,bool on,float dt){return on?(b-.4f*dt<0.f?0.f:b-.4f*dt):b;}
constexpr float Overload(float b){return b-25.f<0.f?0.f:b-25.f;}
constexpr bool CanOverload(float b){return b>=25.f;}
// A hunt can start below 20 sanity once the last one is two minutes gone. It lasts 25 s.
constexpr bool HuntStarts(float s,float sinceLast){return s<20.f&&sinceLast>=120.f;}
constexpr float HuntLength(){return 25.f;}
// The thing in the house drifts slower than a walk while searching, faster than a walk when it has you.
constexpr float GhostSpeed(bool chasing){return chasing?300.f:110.f;}

// CHAPTER ONE: THE RINGS.
// 4:06. The phone rings four times and stops. It rings again only once all three locks have been checked
// (front door 1, kitchen window 2, cellar hatch 4).
constexpr int FirstRings=4;
constexpr int AllLocks=7;
constexpr bool LocksDone(int mask){return (mask&AllLocks)==AllLocks;}
// The first hunt arrives this many seconds after the fuse is reset, whatever the player's sanity.
constexpr float FirstHuntDelay=25.f;
// The drawer has a three-digit lock. Each of the three things carries one digit; the order is the time on the phone, 4:06.
constexpr int DrawerCode=406;
constexpr bool DrawerOpens(int code){return code==DrawerCode;}
// 0 photograph, 1 blue card, 2 meter key. The journal lists them in that order, which is NOT the lock order (4, 0, 6).
constexpr int ItemDigit(int item){return item==0?0:item==1?6:4;}
// PLAY TIMER: counts while the player is actually playing (walking, inspecting, reading a scene), not in menus,
// the pause screen, settings, the journal or the death screen.
constexpr bool CountsAsPlay(int panel){return panel==0||panel==9||panel==11;}
}
