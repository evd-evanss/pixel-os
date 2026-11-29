#define LAB_PREVIEW
#define main preview_main
#include "../src/gui.c"
#undef main
#include <assert.h>
int main(void){
 init_controls();assert(battery_charging&&battery_plugged&&!battery_full&&!strcmp(battery_source,"USB"));
 page=3;tap_logical(100,210);assert(page==PAGE_BATTERY&&battery_return_page==3);tap_logical(60,610);assert(page==PAGE_BATTERY_USAGE);tap_logical(60,85);assert(page==PAGE_BATTERY);tap_logical(250,610);assert(page==PAGE_BATTERY_MANAGER);
 eco=0;brightness_pct=60;tap_logical(70,220);assert(eco&&brightness_pct==35&&effective_timeout()==30);tap_logical(60,85);assert(page==PAGE_BATTERY);tap_logical(60,85);assert(page==3);
 memset(&battery_record,0,sizeof battery_record);battery_record.magic=0x42545331;battery_record.version=1;
 battery_stats_last=1000;battery_stats_saved=1000;battery_stats_sampled=-60000;battery_stats_screen=1;battery_stats_charge=0;battery_stats_plug=0;battery_stats_level=80;
 battery_pct=80;battery_valid=1;battery_charging=0;battery_plugged=0;screen_on=1;
 battery_stats_tick(2000);screen_on=0;battery_stats_tick(3000);battery_stats_tick(4000);
 assert(battery_record.screen_ms==2000&&battery_record.screen_off_ms==1000&&battery_record.unplugged_ms==3000);
 battery_charging=1;battery_plugged=1;battery_pct=81;battery_stats_tick(5000);battery_stats_tick(6000);
 assert(battery_record.charging_ms==1000&&battery_record.gained_points==1&&battery_record.observed_ms==5000);
 battery_stats_tick(25000);assert(battery_record.observed_ms==5000);assert(battery_record.count>=2);
 char duration[32];format_duration(duration,sizeof duration,3660000);assert(!strcmp(duration,"1h 01m"));
 puts("PASS: charger detection, Energy navigation, manager, measured usage, history, unknown gaps excluded");
}
