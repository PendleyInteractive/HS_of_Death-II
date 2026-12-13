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
}
