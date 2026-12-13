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
}
