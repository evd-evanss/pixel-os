static const char *launcher_labels[]={"Navegador","Arquivos","Notas","Wi-Fi","Energia","Fontes","Aparencia","Atualizar","Sistema","Bloquear"};
static int text_width_units(const char *s,int scale){int result=0;for(;*s;s++){unsigned c=(unsigned char)*s;if(font_mode==0)result+=6*scale;else{int idx=c>=32&&c<=126?(int)c-32:31;const unsigned char *advance=font_mode==2&&custom_font?custom_font+4:smooth_advance;result+=advance[idx]*scale/6;}}return result*text_size_pct/100;}
static void centered_text(int center,int y,const char *s,int scale,uint32_t color){text(center-text_width_units(s,scale)/2,y,s,scale,color);}
static int navigation_stack[24],navigation_count=0;
static void record_navigation(int from,int to){if(from==to||from==PAGE_INPUT||to==PAGE_INPUT)return;if(to==0){navigation_count=0;return;}if(navigation_count&&navigation_stack[navigation_count-1]==to){navigation_count--;return;}if(navigation_count&&navigation_stack[navigation_count-1]==from)return;if(navigation_count==24){memmove(navigation_stack,navigation_stack+1,23*sizeof navigation_stack[0]);navigation_count=23;}navigation_stack[navigation_count++]=from;}
static int leave_current_view(void){if(system_update_busy()){show_notice("AGUARDE A ATUALIZACAO TERMINAR");return 0;}if(page==PAGE_NOTES&&note_dirty){note_save();if(note_dirty)return 0;}return 1;}
static void cancel_dialog(void){memset(dialog_text,0,sizeof dialog_text);password_visible=0;page=dialog_return;controls_dirty=1;}
static void return_to_page(int target){if(navigation_count&&navigation_stack[navigation_count-1]==target)navigation_count--;page=target;}
static void navigate_close(void){if(page==PAGE_INPUT){cancel_dialog();return;}if(!leave_current_view())return;if(page==PAGE_CONTROLS)return_to_page(return_page);else if(page==PAGE_POWER_CONFIRM)return_to_page(3);else if(page==PAGE_FILE_ACTIONS)return_to_page(2);else{page=0;navigation_count=0;}controls_dirty=1;}
static void navigate_back(void){
 if(page==PAGE_INPUT){cancel_dialog();return;}if(!leave_current_view())return;
 if(page==2&&strcmp(file_path,documents_root)&&strcmp(file_path,"/")){files_parent();return;}
 if(page==PAGE_CONTROLS){return_to_page(return_page);}
 else if(page==PAGE_POWER_CONFIRM)return_to_page(3);
 else if(page==PAGE_FILE_ACTIONS)return_to_page(2);
 else if(navigation_count)page=navigation_stack[--navigation_count];
 else if(page==PAGE_BATTERY_USAGE||page==PAGE_BATTERY_MANAGER)page=PAGE_BATTERY;
 else if(page==PAGE_BATTERY)page=battery_return_page;
 else if(page==PAGE_APPS)page=0;
 else page=PAGE_APPS;
 controls_dirty=1;
}
static void draw_home(void){
 roundrect(104,346,152,58,18,0x192330);centered_text(180,367,"AIOS",2,0xb9c8ff);
 char clock[32],date[32];lock_clock(clock,sizeof clock,date,sizeof date);centered_text(180,174,clock,6,0xeaf2ef);centered_text(180,241,date,1,0x9ba8bc);
 stroke(173,663,180,656,1.5f,0x9ba8bc);stroke(180,656,187,663,1.5f,0x9ba8bc);
 roundrect(26,695,308,88,26,0x192330);int centers[]={90,180,270};
 for(int i=0;i<3;i++)roundrect(centers[i]-25,714,50,50,16,0x26334b);
 draw_app_icon(0,90,739,0xb9c8ff);draw_apps_icon(180,739,0xeaf2ef);draw_app_icon(1,270,739,0xb9c8ff);
}
static void draw_app_drawer(void){
 text(24,130,"Apps",3,0xeaf2ef);roundrect(234,120,104,42,12,0x26334b);text(257,134,"AIOS",2,0xb9c8ff);
 for(int i=0;i<10;i++){int x=i%2?260:100,y=207+(i/2)*115;roundrect(x-28,y,56,56,18,0x26334b);draw_app_icon(i,x,y+28,0xb9c8ff);centered_text(x,y+70,launcher_labels[i],2,0xeaf2ef);}
}
static void launcher_open(int index){
 if(index==0)browser_start();else if(index==1)page=2;else if(index==2)new_note(documents_root);else if(index==3)page=PAGE_WIFI;else if(index==4)page=3;else if(index==5){font_refresh();page=PAGE_FONTS;}else if(index==6)page=PAGE_APPEARANCE;else if(index==7)page=PAGE_UPDATE;else if(index==8)page=1;else if(index==9){page=0;navigation_count=0;device_locked=1;set_screen(0);}controls_dirty=1;
}
static void launcher_tap(int x,int y){
 if(page==0){if(x>=104&&x<=256&&y>=346&&y<=404){aios_pending=-1;page=PAGE_AIOS;return;}if(y>=695&&y<=783){if(x<135)launcher_open(0);else if(x<225)page=PAGE_APPS;else launcher_open(1);}return;}
 if(page!=PAGE_APPS)return;
 if(x>=234&&y>=120&&y<=162){aios_pending=-1;page=PAGE_AIOS;return;}
 for(int i=0;i<10;i++){int cx=i%2?260:100,yy=207+(i/2)*115;if(x>=cx-74&&x<=cx+74&&y>=yy&&y<=yy+101){launcher_open(i);return;}}
}
static void draw_boot_frame(int progress){
 rect(0,0,360,height*360/width,0x101720);centered_text(180,350,"Pixel OS",4,0xeaf2ef);
 const char *brand="Pixel OS";int count=0;for(int c=0;brand[c];c++){unsigned char ch=(unsigned char)brand[c];const uint8_t *g=ch>='A'&&ch<='Z'?font[ch-'A']:ch>='a'&&ch<='z'?lower_font[ch-'a']:NULL;if(g)for(int y=0;y<7;y++)for(int x=0;x<5;x++)if(g[y]&(1<<(4-x)))count++;}
 int k=0,step=3,start=180-(int)strlen(brand)*6*step/2;
 for(int c=0;brand[c];c++){unsigned char ch=(unsigned char)brand[c];const uint8_t *g=ch>='A'&&ch<='Z'?font[ch-'A']:ch>='a'&&ch<='z'?lower_font[ch-'a']:NULL;if(!g)continue;
  for(int y=0;y<7;y++)for(int x=0;x<5;x++)if(g[y]&(1<<(4-x))){int delay=k*680/(count?count:1),local=clamp_int((progress-delay)*1000/250,0,1000);if(progress>=delay){int target_x=start+(c*6+x)*step,target_y=447+y*step;int origin_x=28+(k*47)%304,origin_y=520+(k*19)%66;int t=local*local/1000*(3000-2*local)/1000;int xx=origin_x+(target_x-origin_x)*t/1000,yy=origin_y+(target_y-origin_y)*t/1000;rect(xx,yy,2,2,k%4==0?0xeaf2ef:0xb9c8ff);}k++;}
 }
 for(int i=0;i<3;i++){int active=(progress/110)%3==i;rect(168+i*10,608,4,4,active?0xb9c8ff:0x26334b);}
}
static void boot_animation(void){
#ifndef LAB_PREVIEW
 long long start=clock_ms();fprintf(stderr,"PIXEL_OS_BOOT_ANIMATION_BEGIN\n");
 for(;;){long long elapsed=clock_ms()-start;fold_tick(clock_ms());if(!screen_on)break;draw_boot_frame(clamp_int((int)(elapsed*1000/1600),0,1000));present();if(elapsed>=1650)break;usleep(33000);}
 fprintf(stderr,"PIXEL_OS_BOOT_ANIMATION_END\n");
#endif
}
