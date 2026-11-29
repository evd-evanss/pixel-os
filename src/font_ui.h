static void draw_fonts_page(void){
 feature_back_button();text(22,125,"Fontes",3,0xeaf2ef);
 text(22,162,"Escolha a aparência do texto",1,0x9ba8bc);
 roundrect(20,195,154,77,14,font_mode==0?0x354563:0x192330);roundrect(186,195,154,77,14,font_mode==1?0x354563:0x192330);
 int current=font_mode;font_mode=0;text(32,210,"Pixelada",2,0xeaf2ef);text(32,244,"PADRAO",1,0xb9c8ff);font_mode=1;text(198,210,"Suave",2,0xeaf2ef);text(198,244,"Manrope",1,0xb9c8ff);font_mode=current;
 text(22,300,font_mode==2?"Importada em uso":"Importar sua fonte",2,0xeaf2ef);
 text(22,334,"Arquivos > Fontes: copie .ttf ou .otf",1,0x9ba8bc);
 roundrect(20,360,320,44,10,0x26334b);text(32,373,"Atualizar lista",2,0xb9c8ff);
 for(int row=0;row<4;row++){int i=font_offset+row;if(i>=font_count)break;int y=423+row*56;roundrect(20,y,320,48,10,0x192330);char name[35];snprintf(name,sizeof name,"%.34s",font_names[i]);text(32,y+14,name,1,0xeaf2ef);text(284,y+14,"Usar",1,0xb9c8ff);}
 if(!font_count)text(24,440,"Nenhuma fonte nesta pasta.",1,0x9ba8bc);
 roundrect(20,665,154,44,10,0x26334b);text(35,680,"Anterior",1,0xb9c8ff);roundrect(186,665,154,44,10,0x26334b);text(202,680,"Proxima",1,0xb9c8ff);
 text(22,737,"Aa Bb 0123 @#$% çã",2,0xeaf2ef);
}
static void fonts_tap(int x,int y){
 if(y>=65&&y<=108&&x<130)page=0;
 else if(y>=195&&y<=272)font_apply_builtin(x>=180);
 else if(y>=360&&y<=404){font_refresh();show_notice("LISTA ATUALIZADA");}
 else if(y>=423&&y<647){int row=(y-423)/56;if((y-423)%56<48)font_apply_custom(font_offset+row);}
 else if(y>=665&&y<=709)font_offset=clamp_int(font_offset+(x<180?-4:4),0,font_count>4?font_count-4:0);
 controls_dirty=1;
}
