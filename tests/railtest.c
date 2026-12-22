#include "railmath.h"
#include <assert.h>
#include <stdio.h>
int main(){
 for(int n=2;n<2050;n+=3)for(int range=1;range<500000;range*=3){
 Geometry top=layoutRail(n,range+40,40,0),bot=layoutRail(n,range+40,40,range);
 assert(top.start==0&&bot.start+bot.size==n);
 assert(dragPosition(top,-1)==0&&dragPosition(bot,n+1)==range);
 int prev=0;
 for(int i=0;i<=top.travel;i++){
 int now=dragPosition(top,i);assert(prev<=now&&now<=range);prev=now;
 }
 assert(prev==range);
 }
 assert(!layoutRail(400,10,12,0).size);
 puts("Scroll geometry and drag tests passed");
}
