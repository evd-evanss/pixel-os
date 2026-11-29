#ifndef LAB_PREVIEW
struct display_context {int fd,w,h,str;uint32_t fb,crtc,connector,plane_id,mode_blob;int reset;uint32_t *buffer;struct drm_mode_modeinfo timings;};
static struct display_context cover_display={0};
static int cover_ready=0,cover_attempted=0,cover_active=0;
static long long cover_until=0,fold_poll_ms=-1000,cover_draw_ms=-60000;
static void display_capture(struct display_context *c){c->fd=drmfd;c->w=width;c->h=height;c->str=stride;c->fb=fb_id;c->crtc=crtc_id;c->connector=connector_id;c->plane_id=plane;c->mode_blob=blob;c->reset=reset_done;c->buffer=pixels;c->timings=mode;}
static void display_restore(const struct display_context *c){drmfd=c->fd;width=c->w;height=c->h;stride=c->str;fb_id=c->fb;crtc_id=c->crtc;connector_id=c->connector;plane=c->plane_id;blob=c->mode_blob;reset_done=c->reset;pixels=c->buffer;mode=c->timings;}
static int cover_initialize(void){
 if(cover_attempted)return cover_ready?0:-1;cover_attempted=1;struct display_context main;display_capture(&main);
 if(open_display(1)<0){display_restore(&main);fprintf(stderr,"COVER_DISPLAY_UNAVAILABLE\n");return -1;}
 plane=0;blob=0;reset_done=0;display_capture(&cover_display);cover_ready=1;display_restore(&main);write_int_file("/sys/class/backlight/panel1-backlight/brightness",0);fprintf(stderr,"COVER_DISPLAY_READY %dx%d\n",cover_display.w,cover_display.h);return 0;
}
static int cover_set(int on){
 if(!on&&!cover_active)return 0;if(on&&(!cover_enabled||cover_initialize()<0))return -1;
 if(!cover_ready)return -1;struct display_context main;display_capture(&main);display_restore(&cover_display);
 int result=0;
 if(!on){result=atomic_power_off();write_int_file("/sys/class/backlight/panel1-backlight/brightness",0);}
 else{
  uint32_t *target=pixels;int pitch=stride;uint32_t *canvas=calloc(512*260,4);if(!canvas){display_restore(&main);return -1;}
  width=512;height=260;stride=512;pixels=canvas;rect(0,0,360,183,0x101720);char clock[32],date[32],battery[64];lock_clock(clock,sizeof clock,date,sizeof date);text(104,35,clock,5,0xeaf2ef);text(128,98,date,1,0xb9c8ff);snprintf(battery,sizeof battery,"%d%%  %s",battery_pct,battery_status);text(45,134,battery,1,0xb9c8ff);
  for(int y=0;y<512;y++)for(int x=0;x<260;x++)target[y*pitch+x]=canvas[x*512+(511-y)];free(canvas);display_restore(&cover_display);
  result=atomic_present();if(!result)write_int_file("/sys/class/backlight/panel1-backlight/brightness",60);
 }
 display_capture(&cover_display);display_restore(&main);if(!result)cover_active=on;fprintf(stderr,"COVER_POWER=%d result=%d\n",on,result);return result;
}
static int fold_screen_request(int on){
 if(fold_enabled&&fold_closed==1){if(on){cover_until=clock_ms()+30000;cover_set(!cover_active);}else cover_set(0);return 1;}return 0;
}
static void fold_tick(long long now){
 if(now-fold_poll_ms<300)return;fold_poll_ms=now;int value=-1;
 if(read_int_file("/sys/class/sec/hall_ic/flip_status",&value)<0||value<0||value>1)return;
 int closed=value==0,previous=fold_closed;
 if(!fold_enabled){fold_closed=closed;cover_set(0);return;}
 if(closed!=previous){
  if(closed){fold_closed=0;set_screen(0);fold_closed=1;cover_until=now+30000;cover_set(cover_enabled);cover_draw_ms=now;}
  else{fold_closed=0;cover_set(0);if(previous>=0){set_screen(1);device_locked=lock_enabled;controls_dirty=1;}}
  fprintf(stderr,"FOLD_STATE=%s\n",closed?"closed":"open");
 }
 if(!cover_enabled&&cover_active)cover_set(0);
 if(cover_active&&now>=cover_until)cover_set(0);
 else if(cover_active&&now-cover_draw_ms>=5000){cover_set(1);cover_draw_ms=now;}
 if(device_locked&&screen_on){static long long lock_second=0;if(now-lock_second>=1000){controls_dirty=1;lock_second=now;}}
}
#else
static int fold_screen_request(int on){(void)on;return 0;}
static void fold_tick(long long now){(void)now;}
#endif
