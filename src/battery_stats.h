#define PAGE_BATTERY_USAGE 13
#define PAGE_BATTERY_MANAGER 14
#define BAT_HISTORY 120
struct battery_sample {uint64_t seconds;int32_t level;int32_t charging;};
struct battery_record {
 uint32_t magic,version,count,head;
 uint64_t observed_ms,screen_ms,screen_off_ms,charging_ms,unplugged_ms;
 uint64_t used_points,gained_points;
 struct battery_sample history[BAT_HISTORY];
};
static struct battery_record battery_record={.magic=0x42545331,.version=1};
static long long battery_stats_last=-1,battery_stats_saved=0,battery_stats_sampled=-60000,battery_stats_ui=0;
static int battery_stats_screen=1,battery_stats_charge=0,battery_stats_plug=0,battery_stats_level=-1;
static void battery_stats_save(void){
#ifndef LAB_PREVIEW
 if(storage_available&&atomic_save("/persist/battery-stats.bin",&battery_record,sizeof battery_record)<0)show_notice("FALHA AO SALVAR ESTATISTICAS");
#endif
}
static void battery_stats_init(void){
#ifndef LAB_PREVIEW
 int fd=open("/persist/battery-stats.bin",O_RDONLY|O_NOFOLLOW|O_CLOEXEC);if(fd>=0){struct stat st;struct battery_record data;size_t done=0;
 if(fstat(fd,&st)==0&&S_ISREG(st.st_mode)&&st.st_size==sizeof data){while(done<sizeof data){ssize_t n=read(fd,(char *)&data+done,sizeof data-done);if(n<=0)break;done+=(size_t)n;}
 int valid=done==sizeof data&&data.magic==0x42545331&&data.version==1&&data.count<=BAT_HISTORY&&data.head<BAT_HISTORY&&data.observed_ms<3155760000000ULL&&data.screen_ms<=data.observed_ms&&data.screen_off_ms<=data.observed_ms&&data.charging_ms<=data.observed_ms&&data.unplugged_ms<=data.observed_ms;
 if(valid)for(unsigned i=0;i<data.count;i++)if(data.history[i].level<0||data.history[i].level>100||data.history[i].seconds>data.observed_ms/1000)valid=0;
 if(valid)battery_record=data;
 }close(fd);}
#endif
 battery_stats_last=clock_ms();battery_stats_saved=battery_stats_last;battery_stats_screen=screen_on;battery_stats_charge=battery_charging;battery_stats_plug=battery_plugged;battery_stats_level=battery_pct;
}
static void battery_stats_reset(void){memset(&battery_record,0,sizeof battery_record);battery_record.magic=0x42545331;battery_record.version=1;battery_stats_last=clock_ms();battery_stats_sampled=-60000;battery_stats_level=battery_pct;battery_stats_save();show_notice("ESTATISTICAS REINICIADAS");controls_dirty=1;}
static void battery_stats_tick(long long now){
 if(battery_stats_last<0){battery_stats_init();return;}
 long long dt=now-battery_stats_last;
 /* Nao atribuir tempo desconhecido apos uma pausa longa ou reinicio da interface. */
 if(dt>=0&&dt<=10000){battery_record.observed_ms+=(uint64_t)dt;if(battery_stats_screen)battery_record.screen_ms+=(uint64_t)dt;else battery_record.screen_off_ms+=(uint64_t)dt;if(battery_stats_charge)battery_record.charging_ms+=(uint64_t)dt;if(!battery_stats_plug)battery_record.unplugged_ms+=(uint64_t)dt;}
 battery_stats_last=now;
 int changed=battery_stats_charge!=battery_charging||battery_stats_plug!=battery_plugged;
 if(battery_stats_level>=0&&battery_valid){int diff=battery_pct-battery_stats_level;if(diff<0&&!battery_stats_plug&&!battery_plugged)battery_record.used_points+=(uint64_t)-diff;if(diff>0&&(battery_stats_charge||battery_charging))battery_record.gained_points+=(uint64_t)diff;}
 if(battery_valid&&(now-battery_stats_sampled>=60000||changed||battery_stats_level!=battery_pct)){
  struct battery_sample *sample=&battery_record.history[battery_record.head];sample->seconds=battery_record.observed_ms/1000;sample->level=battery_pct;sample->charging=battery_charging;
  battery_record.head=(battery_record.head+1)%BAT_HISTORY;if(battery_record.count<BAT_HISTORY)battery_record.count++;battery_stats_sampled=now;
 }
 battery_stats_screen=screen_on;battery_stats_charge=battery_charging;battery_stats_plug=battery_plugged;battery_stats_level=battery_pct;
 if(now-battery_stats_saved>=60000||changed){battery_stats_save();battery_stats_saved=now;}
 if(now-battery_stats_ui>=1000&&(page==PAGE_BATTERY_USAGE||page==PAGE_BATTERY_MANAGER)){controls_dirty=1;battery_stats_ui=now;}
}
static void format_duration(char *out,size_t size,uint64_t ms){uint64_t minutes=ms/60000;snprintf(out,size,"%lluh %02llum",(unsigned long long)(minutes/60),(unsigned long long)(minutes%60));}
