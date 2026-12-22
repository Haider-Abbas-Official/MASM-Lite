typedef struct {int start,size,travel,range;} Geometry;
static Geometry layoutRail(int length,int total,int page,int pos){
 Geometry g={0};
 if(length<2||total<=page||total<=0)return g;
 g.range=total-page;
 if(pos<0)pos=0;
 if(pos>g.range)pos=g.range;
 g.size=(int)((long long)length*page/total);
 if(g.size<25)g.size=25;
 if(g.size>length/2&&length<50)g.size=length/2;
 if(g.size>=length)g.size=length-1;
 g.travel=length-g.size;
 g.start=(int)(((long long)pos*g.travel+g.range/2)/g.range);
 return g;
}
static int dragPosition(Geometry g,int pixel){
 if(pixel<=0||!g.travel)return 0;
 if(pixel>=g.travel)return g.range;
 return (int)(((long long)pixel*g.range+g.travel/2)/g.travel);
}
