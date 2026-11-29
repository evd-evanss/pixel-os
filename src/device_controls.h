/* Hardware e estado do Centro de Controle. Nao altera limites de carga. */
#define PAGE_CONTROLS 4
#define PAGE_BATTERY 5
#define PAGE_POWER_CONFIRM 6
static int brightness_pct=40,brightness_max=510,eco=0,screen_on=1;
static int battery_pct=-1,battery_temp=-1,battery_mv=-1,battery_charging=0;
static int battery_plugged=0,battery_full=0,battery_return_page=3;
static char battery_source[24]="Sem carregador",battery_health[24]="Indisponivel";
static int panel_error=0,battery_valid=0,return_page=0,power_action=0;
static int timeout_secs=60,brightness_before_eco=40;
static long long last_activity_ms=0,power_down_ms=-1,last_battery_ms=-10000;
static int power_hold_used=0,controls_dirty=1;
static char battery_status[32]="INDISPONIVEL",notice[64]="";
static long long notice_until=0;
static void files_step(int delta);
static void prefs_changed(void);
static int audio_volume_change(int delta);
static void draw(void);
static void present(void);
static int display_power(int on);
static long long clock_ms(void){struct timespec ts;clock_gettime(CLOCK_MONOTONIC,&ts);return (long long)ts.tv_sec*1000+ts.tv_nsec/1000000;}
static int clamp_int(int v,int lo,int hi){return v<lo?lo:v>hi?hi:v;}
static int read_int_file(const char *path,int *result){
 FILE *f=fopen(path,"r");if(!f)return -1;int ok=fscanf(f,"%d",result)==1;fclose(f);return ok?0:-1;
}
static int write_int_file(const char *path,int value){
 char data[32];int n=snprintf(data,sizeof data,"%d",value);int fd=open(path,O_WRONLY|O_CLOEXEC);
 if(fd<0)return -1;int ok=write(fd,data,(size_t)n)==n;int saved=errno;close(fd);errno=saved;return ok?0:-1;
}
static void show_notice(const char *message){snprintf(notice,sizeof notice,"%s",message);notice_until=clock_ms()+2200;controls_dirty=1;}
static int set_brightness(int pct){
 pct=clamp_int(pct,5,eco?35:100);
#ifndef LAB_PREVIEW
 int raw=(pct*brightness_max+50)/100;
 if(write_int_file("/sys/class/backlight/panel0-backlight/brightness",raw)<0){panel_error=1;show_notice("FALHA AO AJUSTAR BRILHO");return -1;}
#endif
 brightness_pct=pct;panel_error=0;controls_dirty=1;prefs_changed();return 0;
}
static void refresh_battery(long long now){
 if(now-last_battery_ms<5000)return;last_battery_ms=now;
 int old_pct=battery_pct,old_temp=battery_temp,old_charge=battery_charging,old_plug=battery_plugged,old_full=battery_full;
 char old_status[32];snprintf(old_status,sizeof old_status,"%s",battery_status);
#ifdef LAB_PREVIEW
 battery_pct=64;battery_temp=355;battery_mv=4199;battery_charging=1;battery_valid=1;battery_plugged=1;battery_full=0;
 snprintf(battery_source,sizeof battery_source,"USB");snprintf(battery_health,sizeof battery_health,"Boa");
 snprintf(battery_status,sizeof battery_status,"CARREGANDO");
#else
 int n;
 if(read_int_file("/sys/class/power_supply/battery/capacity",&n)==0&&n>=0&&n<=100){battery_pct=n;battery_valid=1;}else{battery_pct=-1;battery_valid=0;}
 if(read_int_file("/sys/class/power_supply/battery/temp",&n)==0)battery_temp=n;else battery_temp=-1;
 if(read_int_file("/sys/class/power_supply/battery/voltage_now",&n)==0)battery_mv=n/1000;else battery_mv=-1;
 FILE *f=fopen("/sys/class/power_supply/battery/status","r");char value[32]={0};
 if(f){fgets(value,sizeof value,f);fclose(f);}
 battery_charging=!strncmp(value,"Charging",8);battery_full=!strncmp(value,"Full",4);
 int usb=0,ac=0,wireless=0;read_int_file("/sys/class/power_supply/usb/online",&usb);read_int_file("/sys/class/power_supply/ac/online",&ac);read_int_file("/sys/class/power_supply/wireless/online",&wireless);
 battery_plugged=usb==1||ac==1||wireless==1||battery_charging||battery_full;
 snprintf(battery_source,sizeof battery_source,"%s",wireless==1?"Sem fio":usb==1?"USB":ac==1?"Carregador":battery_plugged?"Conectado":"Sem carregador");
 f=fopen("/sys/class/power_supply/battery/health","r");char health[48]={0};if(f){fgets(health,sizeof health,f);fclose(f);}
 snprintf(battery_health,sizeof battery_health,"%s",!strncmp(health,"Good",4)?"Boa":!strncmp(health,"Overheat",8)?"Aquecida":!strncmp(health,"Cold",4)?"Fria":!strncmp(health,"Dead",4)?"Falha":"Indisponivel");
 snprintf(battery_status,sizeof battery_status,"%s",!strncmp(value,"Charging",8)?"CARREGANDO":!strncmp(value,"Full",4)?"CARGA COMPLETA":!strncmp(value,"Discharging",11)?"DESCARREGANDO":!strncmp(value,"Not charging",12)?"SEM CARREGAR":"INDISPONIVEL");
#endif
 if(old_pct!=battery_pct||old_temp!=battery_temp||old_charge!=battery_charging||old_plug!=battery_plugged||old_full!=battery_full||strcmp(old_status,battery_status))controls_dirty=1;
 if(old_pct>=0&&old_plug!=battery_plugged)show_notice(battery_plugged?"CARREGADOR CONECTADO":"CARREGADOR DESCONECTADO");
}
static void open_controls(void){if(page!=PAGE_CONTROLS)return_page=page;page=PAGE_CONTROLS;controls_dirty=1;}
static void toggle_eco(void){
 if(!eco){brightness_before_eco=brightness_pct;eco=1;set_brightness(brightness_pct>35?35:brightness_pct);}
 else{eco=0;set_brightness(brightness_before_eco);}
 controls_dirty=1;
}
static int effective_timeout(void){return eco?30:timeout_secs;}
static int set_screen(int on){
 if(fold_screen_request(on))return 0;
 if(on==screen_on)return 0;
 if(display_power(on)<0){show_notice(on?"FALHA AO ACENDER TELA":"FALHA AO APAGAR TELA");return -1;}
 screen_on=on;if(!on&&lock_enabled)device_locked=1;controls_dirty=1;
 if(on){last_activity_ms=clock_ms();set_brightness(brightness_pct);}
 return 0;
}
static void key_event(int code,int value,long long now){
 last_activity_ms=now;
 /* KEY_POWER=116, KEY_VOLUMEUP=115, KEY_VOLUMEDOWN=114 */
 if(code==116){
  if(value==1){power_down_ms=now;power_hold_used=0;}
  else if(value==0&&power_down_ms>=0){
   if(!power_hold_used)set_screen(!screen_on);
   power_down_ms=-1;
  }
 }else if((code==115||code==114)&&(value==1||value==2)){
  if(!screen_on)return;
  if(page==2)files_step(code==115?-1:1);
  else if(audio_volume_change(code==115?5:-5)<0)show_notice("AUDIO AINDA NAO DISPONIVEL");
 }
}
static void controls_tick(long long now){
 refresh_battery(now);
 if(power_down_ms>=0&&!power_hold_used&&now-power_down_ms>=900){
  power_hold_used=1;if(!screen_on)set_screen(1);device_locked=0;record_navigation(page,3);page=3;controls_dirty=1;
 }
 if(screen_on&&power_down_ms<0&&effective_timeout()>0&&now-last_activity_ms>=(long long)effective_timeout()*1000)set_screen(0);
 if(notice[0]&&now>=notice_until){notice[0]=0;controls_dirty=1;}
}
static void init_controls(void){
#ifndef LAB_PREVIEW
 int raw;
 if(read_int_file("/sys/class/backlight/panel0-backlight/max_brightness",&raw)==0&&raw>0)brightness_max=raw;
 if(read_int_file("/sys/class/backlight/panel0-backlight/brightness",&raw)==0)brightness_pct=clamp_int((raw*100+brightness_max/2)/brightness_max,5,100);
#endif
 last_activity_ms=clock_ms();refresh_battery(last_activity_ms);
}
