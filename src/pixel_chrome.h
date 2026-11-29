static void draw_back_icon(int x,int y,uint32_t color){stroke(x+5,y-8,x-3,y,2,color);stroke(x-3,y,x+5,y+8,2,color);}
static void draw_close_icon(int x,int y,uint32_t color){stroke(x-6,y-6,x+6,y+6,1.8f,color);stroke(x+6,y-6,x-6,y+6,1.8f,color);}
static void draw_window_chrome(void){roundrect(20,65,44,44,14,0x192330);draw_back_icon(42,87,0xeaf2ef);roundrect(296,65,44,44,14,0x192330);draw_close_icon(318,87,0xeaf2ef);}
static void draw_apps_icon(int x,int y,uint32_t color){for(int row=0;row<3;row++)for(int col=0;col<3;col++)roundrect(x-11+col*9,y-11+row*9,5,5,2,color);}
static void draw_app_icon(int kind,int x,int y,uint32_t color){
 if(kind==0){arc_icon(x,y,13,0,24,color);stroke(x-13,y,x+13,y,1.5f,color);stroke(x,y-13,x,y+13,1.5f,color);stroke(x-11,y-7,x+11,y-7,1.4f,color);stroke(x-11,y+7,x+11,y+7,1.4f,color);}
 else if(kind==1){stroke(x-13,y-10,x-3,y-10,2,color);stroke(x-3,y-10,x+1,y-5,2,color);stroke(x+1,y-5,x+13,y-5,2,color);stroke(x+13,y-5,x+13,y+11,2,color);stroke(x+13,y+11,x-13,y+11,2,color);stroke(x-13,y+11,x-13,y-10,2,color);}
 else if(kind==2){for(int n=0;n<3;n++)stroke(x-11,y-9+n*9,x+11-(n==2?7:0),y-9+n*9,2,color);}
 else if(kind==3){arc_icon(x,y+10,18,15,21,color);arc_icon(x,y+10,11,15,21,color);roundrect(x-2,y+8,4,4,2,color);}
 else if(kind==4){arc_icon(x,y+1,13,0,16,color);arc_icon(x,y+1,13,20,24,color);stroke(x,y-15,x,y-1,2,color);}
 else if(kind==5){stroke(x-12,y-11,x+12,y-11,2,color);stroke(x,y-11,x,y+12,2,color);stroke(x-6,y+12,x+6,y+12,2,color);}
 else if(kind==6){for(int n=0;n<3;n++){int yy=y-9+n*9;stroke(x-13,yy,x+13,yy,1.6f,color);roundrect(x+(n==1?3:-8),yy-3,6,6,2,color);}}
 else if(kind==7){stroke(x,y-14,x,y+4,2,color);stroke(x-6,y-2,x,y+4,2,color);stroke(x,y+4,x+6,y-2,2,color);stroke(x-12,y+7,x-12,y+13,2,color);stroke(x-12,y+13,x+12,y+13,2,color);stroke(x+12,y+13,x+12,y+7,2,color);}
 else if(kind==8){for(int a=0;a<2;a++)for(int b=0;b<2;b++)roundrect(x-12+a*15,y-12+b*15,9,9,3,color);}
 else{arc_icon(x,y-3,9,12,24,color);stroke(x-9,y-3,x-9,y+5,2,color);stroke(x+9,y-3,x+9,y+5,2,color);roundrect(x-13,y+2,26,16,4,color);rect(x-1,y+7,2,6,0x192330);}
}
