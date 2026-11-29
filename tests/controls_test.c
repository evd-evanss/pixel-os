#define LAB_PREVIEW
#define main preview_main
#include "../src/gui.c"
#undef main
#include <assert.h>
static void reset(void){page=0;navigation_count=0;device_locked=0;lock_enabled=0;screen_on=1;eco=0;brightness_pct=40;timeout_secs=60;power_down_ms=-1;power_hold_used=0;last_activity_ms=1000;notice[0]=0;}
int main(void){
 init_controls();assert(battery_pct==64&&battery_charging&&battery_temp==355);
 reset();tap_logical(300,20);assert(page==PAGE_CONTROLS);
 gesture_start(180*3,280*3);gesture_move(320*3,280*3);gesture_end(320*3,280*3);assert(brightness_pct>=98);
 set_brightness(-20);assert(brightness_pct==5);set_brightness(200);assert(brightness_pct==100);
 set_brightness(70);toggle_eco();assert(eco&&brightness_pct==35&&effective_timeout()==30);set_brightness(80);assert(brightness_pct==35);toggle_eco();assert(!eco&&brightness_pct==70);
 reset();key_event(115,1,1000);assert(brightness_pct==40);key_event(114,1,1100);assert(brightness_pct==40);
 page=2;files_loaded=1;file_count=20;file_selected=0;file_offset=0;
 key_event(114,1,1200);assert(file_selected==1&&brightness_pct==40);key_event(115,1,1300);assert(file_selected==0);
 for(int i=0;i<25;i++)key_event(114,1,1400+i);assert(file_selected==19&&file_offset==11&&brightness_pct==40);
 for(int i=0;i<25;i++)key_event(115,1,1500+i);assert(file_selected==0&&file_offset==0);
 reset();
 key_event(116,1,2000);key_event(116,0,2100);assert(!screen_on);key_event(116,1,2200);key_event(116,0,2300);assert(screen_on);
 reset();key_event(116,1,1000);controls_tick(2000);assert(page==3&&power_hold_used);key_event(116,0,2100);assert(screen_on);
 reset();controls_tick(61000);assert(!screen_on);gesture_start(100,100);gesture_end(100,100);assert(!screen_on);
 reset();gesture_start(150*3,20*3);gesture_end(150*3,180*3);assert(page==PAGE_CONTROLS);tap_logical(240,410);assert(page==PAGE_BATTERY);tap_logical(60,85);assert(page==PAGE_CONTROLS);
 reset();page=PAGE_CONTROLS;tap_logical(240,530);assert(timeout_secs==120);tap_logical(240,530);assert(timeout_secs==0);tap_logical(240,530);assert(timeout_secs==30);
 reset();page=3;tap_logical(100,410);assert(page==PAGE_POWER_CONFIRM&&power_action==2);tap_logical(100,500);assert(page==3);
 char tmp[]="/tmp/flip-browser-XXXXXX";assert(mkdtemp(tmp));char sub[600],file[600];
 snprintf(sub,sizeof sub,"%s/PASTA",tmp);snprintf(file,sizeof file,"%s/ARQUIVO",tmp);assert(mkdir(sub,0700)==0);FILE *f=fopen(file,"w");assert(f);fputs("teste",f);fclose(f);
 snprintf(file_path,sizeof file_path,"%s",tmp);files_loaded=0;file_selected=0;files_load();assert(file_count==2&&file_items[0].directory);
 files_open(0);assert(!strcmp(file_path,sub));files_parent();assert(!strcmp(file_path,tmp));files_open(1);assert(!strcmp(file_path,tmp));assert(unlink(file)==0&&rmdir(sub)==0&&rmdir(tmp)==0);
 puts("PASSOU: brilho, economia, gestos, teclas curtas/longas, timeout e confirmacao de energia.");return 0;
}
