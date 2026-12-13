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
 return 0;
}
