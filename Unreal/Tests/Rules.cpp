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
 return 0;
}
