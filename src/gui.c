#define _GNU_SOURCE
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <time.h>
#include <dirent.h>
#include <sys/mman.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#ifndef LAB_PREVIEW
#include <sys/sysinfo.h>
#else
struct sysinfo { unsigned long totalram, mem_unit; long uptime; };
static int sysinfo(struct sysinfo *s){s->totalram=8UL*1024*1024*1024;s->mem_unit=1;s->uptime=123;return 0;}
#endif
#include <sys/utsname.h>
#ifndef LAB_PREVIEW
#include <linux/input.h>
#include <sys/sysmacros.h>
#include <sys/vfs.h>
#include <linux/reboot.h>
#include <sys/syscall.h>
#include <poll.h>
#include <drm/drm.h>
#include <drm/drm_mode.h>
#endif

static uint32_t *pixels;
static int width=1080,height=2640,stride=1080,page=0;
#include "next_state.h"
#include "device_controls.h"
#include "user_storage.h"
#include "font_settings.h"
#include "battery_stats.h"
static void next_tick(long long now);
static void fold_tick(long long now);
#include "system_features.h"
static const uint8_t __attribute__((unused)) font[][7]={
 {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},
 {30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},
 {14,17,16,23,17,17,15},{17,17,17,31,17,17,17},{31,4,4,4,4,4,31},
 {7,2,2,2,18,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
 {17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},
 {30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},
 {15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},
 {17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},
 {17,17,10,4,4,4,4},{31,1,2,4,8,16,31},
 {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},
 {30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,16,30,1,1,30},
 {14,16,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},
 {14,17,17,15,1,1,14}
};
static int sc(int x){return x*width/360;}
static void rect(int x,int y,int w,int h,uint32_t c){
 if(!theme_bypass)c=theme_color(c);
 x=sc(x);y=sc(y);w=sc(w);h=sc(h);
 for(int j=y;j<y+h&&j<height;j++)if(j>=0)
  for(int i=x;i<x+w&&i<width;i++)if(i>=0)pixels[j*stride+i]=c;
}
static void roundrect(int x,int y,int w,int h,int r,uint32_t c){
 if(!theme_bypass)c=theme_color(c);
 x=sc(x);y=sc(y);w=sc(w);h=sc(h);r=sc(r);
 for(int j=0;j<h;j++)for(int i=0;i<w;i++){
  int dx=i<r?r-i:(i>=w-r?i-(w-r-1):0);
  int dy=j<r?r-j:(j>=h-r?j-(h-r-1):0);
  if(dx*dx+dy*dy<=r*r&&x+i>=0&&x+i<width&&y+j>=0&&y+j<height)
   pixels[(y+j)*stride+x+i]=c;
 }
}
static const uint8_t __attribute__((unused)) lower_font[26][7]={
 {0,0,14,1,15,17,15},{16,16,30,17,17,17,30},{0,0,14,16,16,17,14},
 {1,1,15,17,17,17,15},{0,0,14,17,31,16,14},{6,9,8,28,8,8,8},
 {0,15,17,17,15,1,14},{16,16,30,17,17,17,17},{4,0,12,4,4,4,14},
 {2,0,6,2,2,18,12},{16,16,18,20,24,20,18},{12,4,4,4,4,4,14},
 {0,0,26,21,21,21,21},{0,0,30,17,17,17,17},{0,0,14,17,17,17,14},
 {0,0,30,17,30,16,16},{0,0,15,17,15,1,1},{0,0,22,25,16,16,16},
 {0,0,15,16,14,1,30},{8,8,28,8,8,9,6},{0,0,17,17,17,19,13},
 {0,0,17,17,17,10,4},{0,0,17,17,21,21,10},{0,0,17,10,4,10,17},
 {0,0,17,17,15,1,14},{0,0,31,2,4,8,31}};
static const char __attribute__((unused)) punctuation_chars[]="!\"#$%&'()*+,-./:;<=>?@[\\]^_`{|}~";
static const uint8_t __attribute__((unused)) punctuation_font[][7]={
 {4,4,4,4,4,0,4},{10,10,0,0,0,0,0},{10,31,10,10,31,10,0},
 {4,15,20,14,5,30,4},{25,26,2,4,8,11,19},{12,18,20,8,21,18,13},
 {4,4,8,0,0,0,0},{2,4,8,8,8,4,2},{8,4,2,2,2,4,8},
 {0,21,14,31,14,21,0},{0,4,4,31,4,4,0},{0,0,0,0,4,4,8},
 {0,0,0,31,0,0,0},{0,0,0,0,0,4,4},{1,2,2,4,8,8,16},
 {0,4,4,0,4,4,0},{0,4,4,0,4,4,8},{2,4,8,16,8,4,2},
 {0,0,31,0,31,0,0},{8,4,2,1,2,4,8},{14,17,1,2,4,0,4},
 {14,17,23,21,23,16,14},{14,8,8,8,8,8,14},{16,8,8,4,2,2,1},
 {14,2,2,2,2,2,14},{4,10,17,0,0,0,0},{0,0,0,0,0,0,31},
 {8,4,2,0,0,0,0},{2,4,4,8,4,4,2},{4,4,4,4,4,4,4},
 {8,4,4,2,4,4,8},{0,0,9,22,0,0,0}};
#include "smooth_font.h"
static uint32_t blend_color(uint32_t bg,uint32_t fg,int a){int inv=255-a;return ((((bg>>16)&255)*inv+((fg>>16)&255)*a)/255<<16)|((((bg>>8)&255)*inv+((fg>>8)&255)*a)/255<<8)|(((bg&255)*inv+(fg&255)*a)/255);}
static void text_smooth(int x,int y,const char *s,int scale,uint32_t color){
 int px=sc(x),py=sc(y);int gh=30*scale*width/1080*text_size_pct/100;
 for(;*s;s++){
  unsigned c=(unsigned char)*s;if(c==0xc3&&s[1])c=192+((unsigned char)*++s-128);else if(c==0xc2&&s[1])c=(unsigned char)*++s;
  int idx=c>=32&&c<=126?(int)c-32:c>=160&&c<=255?(int)c-160+95:31;
  const unsigned char *adv=font_mode==2&&custom_font?custom_font+4:smooth_advance;
  const unsigned char *alpha=font_mode==2&&custom_font?custom_font+4+191:smooth_alpha;
  int gw=adv[idx]*scale*width/2160*text_size_pct/100;if(gw<1)gw=1;
  int cellw=24*scale*width/1080*text_size_pct/100;
  for(int j=0;j<gh;j++)for(int i=0;i<cellw;i++){
   int dx=px+i,dy=py+j;if(dx<0||dy<0||dx>=width||dy>=height)continue;
   int sx=i*48/cellw,sy=j*60/gh;int a=alpha[idx*48*60+sy*48+sx];
   if(a)pixels[dy*stride+dx]=blend_color(pixels[dy*stride+dx],color,a);
  }
  px+=gw;
 }
}
static int font_anchor_x,font_anchor_y;
static void font_rect(int x,int y,int w,int h,uint32_t c){rect(font_anchor_x+(x-font_anchor_x)*text_size_pct/100,font_anchor_y+(y-font_anchor_y)*text_size_pct/100,w*text_size_pct/100>0?w*text_size_pct/100:1,h*text_size_pct/100>0?h*text_size_pct/100:1,c);}
static void text_pixel(int x,int y,const char *s,int scale,uint32_t color){
 for(;*s;s++,x+=6*scale){
  unsigned char ch=(unsigned char)*s;int accent=0;
  if(ch==0xc3&&s[1]){unsigned char a=(unsigned char)*++s;int upper=a<0xa0;unsigned char b=upper?a+32:a;
   ch=b>=0xa0&&b<=0xa5?'a':b==0xa7?'c':b>=0xa8&&b<=0xab?'e':b>=0xac&&b<=0xaf?'i':b>=0xb2&&b<=0xb6?'o':b>=0xb9&&b<=0xbc?'u':'?';
   if(upper&&ch>='a'&&ch<='z')ch-=32;
   accent=b==0xa7?5:b==0xa3||b==0xb5?3:b==0xa2||b==0xaa||b==0xb4?4:b==0xa0?2:b==0xbc?6:1;
  }
  const uint8_t *glyph=NULL;
  if(ch>='A'&&ch<='Z')glyph=font[ch-'A'];else if(ch>='a'&&ch<='z')glyph=lower_font[ch-'a'];else if(ch>='0'&&ch<='9')glyph=font[26+ch-'0'];
  else if(ch!=' '){const char *p=strchr(punctuation_chars,ch);glyph=p?punctuation_font[p-punctuation_chars]:punctuation_font[19];}
  if(glyph)for(int j=0;j<7;j++)for(int i=0;i<5;i++)if(glyph[j]&(1<<(4-i)))font_rect(x+i*scale,y+j*scale,scale,scale,color);
  if(accent==1){font_rect(x+2*scale,y-2*scale,scale,scale,color);font_rect(x+3*scale,y-3*scale,scale,scale,color);}
  if(accent==2){font_rect(x+scale,y-3*scale,scale,scale,color);font_rect(x+2*scale,y-2*scale,scale,scale,color);}
  if(accent==3){font_rect(x+scale,y-3*scale,scale,scale,color);font_rect(x+2*scale,y-2*scale,scale,scale,color);font_rect(x+3*scale,y-3*scale,scale,scale,color);}
  if(accent==4){font_rect(x+scale,y-2*scale,scale,scale,color);font_rect(x+2*scale,y-3*scale,scale,scale,color);font_rect(x+3*scale,y-2*scale,scale,scale,color);}
  if(accent==5){font_rect(x+2*scale,y+7*scale,scale,scale,color);font_rect(x+scale,y+8*scale,scale,scale,color);}
  if(accent==6){font_rect(x+scale,y-2*scale,scale,scale,color);font_rect(x+3*scale,y-2*scale,scale,scale,color);}
 }
}

static void text(int x,int y,const char *s,int scale,uint32_t color){color=theme_color(color);font_anchor_x=x;font_anchor_y=y;if(font_mode==0)text_pixel(x,y,s,scale,color);else text_smooth(x,y,s,scale,color);}
static void stroke(float ax,float ay,float bx,float by,float thickness,uint32_t color){
 color=theme_color(color);
 float k=width/360.0f;ax*=k;ay*=k;bx*=k;by*=k;float r=thickness*k/2;
 int left=(int)(ax<bx?ax:bx)-(int)r-2,top=(int)(ay<by?ay:by)-(int)r-2,right=(int)(ax>bx?ax:bx)+(int)r+2,bottom=(int)(ay>by?ay:by)+(int)r+2;
 float vx=bx-ax,vy=by-ay,len=vx*vx+vy*vy;
 for(int y=top;y<=bottom;y++)for(int x=left;x<=right;x++){if(x<0||y<0||x>=width||y>=height)continue;float t=len?((x-ax)*vx+(y-ay)*vy)/len:0;if(t<0)t=0;if(t>1)t=1;float dx=x-ax-t*vx,dy=y-ay-t*vy,d=dx*dx+dy*dy;float inner=r>1?r-1:0;int alpha=d<=inner*inner?255:d>=(r+1)*(r+1)?0:(int)(255*((r+1)*(r+1)-d)/((r+1)*(r+1)-inner*inner));if(alpha)pixels[y*stride+x]=blend_color(pixels[y*stride+x],color,alpha);}
}
static void arc_icon(float x,float y,int radius,int start,int end,uint32_t color){
 /* Polyline circle, no floating point library required. */
 static const float vx[]={1,.966f,.866f,.707f,.5f,.259f,0,-.259f,-.5f,-.707f,-.866f,-.966f,-1,-.966f,-.866f,-.707f,-.5f,-.259f,0,.259f,.5f,.707f,.866f,.966f,1};
 static const float vy[]={0,.259f,.5f,.707f,.866f,.966f,1,.966f,.866f,.707f,.5f,.259f,0,-.259f,-.5f,-.707f,-.866f,-.966f,-1,-.966f,-.866f,-.707f,-.5f,-.259f,0};
 for(int n=start;n<end;n++)stroke(x+vx[n]*radius,y+vy[n]*radius,x+vx[n+1]*radius,y+vy[n+1]*radius,1.8f,color);
}
static void __attribute__((unused)) card(int y,const char *title,const char *sub,int active){
 roundrect(20,y,320,112,18,active?0x26334b:0x192330);
 roundrect(34,y+20,42,42,12,active?0xb9c8ff:0x29484a);
 char icon[2]={title[0],0};text(49,y+32,icon,2,active?0x102126:0xa4e9d8);
 text(92,y+25,title,3,0xeaf2ef);text(92,y+57,sub,1,0x9ba8bc);
}
#include "pixel_chrome.h"
#include "file_browser.h"
#include "next_model.h"
#include "control_ui.h"
#include "editor_ui.h"
#include "feature_ui.h"
#include "font_ui.h"
#include "aios_ui.h"
#include "next_ui.h"
#include "pixel_launcher.h"
static void draw(void){
 draw_background();draw_status();
 if(device_locked){draw_lock_screen();return;}
 if(page==PAGE_AIOS)draw_aios();
 else if(page==PAGE_UPDATE)draw_update_page();
 else if(page==PAGE_BROWSER)draw_browser_page();
 else if(page==PAGE_APPEARANCE)draw_appearance();
 else if(page==PAGE_FILE_ACTIONS)draw_file_actions();
 else if(page==PAGE_FONTS)draw_fonts_page();
 else if(page==PAGE_NOTES)draw_notes_page();
 else if(page==PAGE_INPUT)draw_input_page();
 else if(page==PAGE_WIFI)draw_wifi_page();
 else if(page==PAGE_AUDIO)draw_audio_page();
 else if(page==PAGE_SUSPEND)draw_suspend_page();
 else if(page==PAGE_CONTROLS)draw_control_center();
 else if(page==PAGE_BATTERY)draw_battery_page();
 else if(page==PAGE_BATTERY_USAGE)draw_battery_usage();
 else if(page==PAGE_BATTERY_MANAGER)draw_battery_manager();
 else if(page==3)draw_power_page();
 else if(page==PAGE_POWER_CONFIRM)draw_power_confirmation();
 else if(page==PAGE_APPS)draw_app_drawer();
 else if(page==0)draw_home();
 else if(page==1){
  text(22,130,"Sistema",3,0xeaf2ef);roundrect(20,195,320,340,18,0x192330);
  struct sysinfo si;struct utsname u;char line[64];text(36,220,"Pixel OS",3,0xb9c8ff);
  if(uname(&u)==0){text(36,275,"KERNEL",1,0x9ba8bc);text(36,297,u.release,1,0xeaf2ef);}
  if(sysinfo(&si)==0){snprintf(line,sizeof line,"%lu MB DE RAM",(unsigned long)(si.totalram*(uint64_t)si.mem_unit/1048576));text(36,345,line,2,0xeaf2ef);snprintf(line,sizeof line,"Ligado ha %ld segundos",si.uptime);text(36,390,line,1,0x9ba8bc);}
  text(36,454,current_build,1,0xb9c8ff);
 }
 else if(page==2){text(22,130,"Arquivos",3,0xeaf2ef);draw_files();}
 if(page!=0)draw_window_chrome();
 int bottom=height*360/width;
 roundrect(140,bottom-16,80,3,1,0x9ba8bc);
 if(notice[0]){roundrect(20,bottom-114,320,38,10,0x304b49);text(32,bottom-99,notice,1,0xeaf2ef);}
}

#ifndef LAB_PREVIEW
static int drmfd=-1;
static uint32_t fb_id,crtc_id,connector_id;
static struct drm_mode_modeinfo mode;
static int open_display(int want_cover){
 for(int cardnum=0;cardnum<8;cardnum++){
  char path[64];snprintf(path,sizeof path,"/dev/dri/card%d",cardnum);
  if(!want_cover)drmfd=open(path,O_RDWR|O_CLOEXEC);if(drmfd<0)continue;
  if(ioctl(drmfd,DRM_IOCTL_SET_MASTER,0)<0){perror("DRM MASTER");if(want_cover)return -1;close(drmfd);drmfd=-1;continue;}
  struct drm_mode_card_res res={0};
  if(ioctl(drmfd,DRM_IOCTL_MODE_GETRESOURCES,&res)<0||!res.count_connectors||res.count_connectors>32||res.count_crtcs>32||res.count_fbs>64||res.count_encoders>64){close(drmfd);continue;}
  uint32_t cons[32]={0},crtcs[32]={0},fbs[64]={0},encoders[64]={0};res.connector_id_ptr=(uintptr_t)cons;res.crtc_id_ptr=(uintptr_t)crtcs;res.fb_id_ptr=(uintptr_t)fbs;res.encoder_id_ptr=(uintptr_t)encoders;
  if(ioctl(drmfd,DRM_IOCTL_MODE_GETRESOURCES,&res)<0){close(drmfd);continue;}
  for(unsigned i=0;i<res.count_connectors;i++){
   struct drm_mode_get_connector c={.connector_id=cons[i]};
   if(ioctl(drmfd,DRM_IOCTL_MODE_GETCONNECTOR,&c)<0||c.connection!=1||!c.count_modes||c.count_modes>128||c.count_encoders>32||c.count_props>128)continue;
   fprintf(stderr,"GUI connector %u type=%u modes=%u\n",c.connector_id,c.connector_type,c.count_modes);
   if(c.connector_type!=DRM_MODE_CONNECTOR_DSI)continue;
   struct drm_mode_modeinfo modes[128];uint32_t enc[32],props[128];uint64_t vals[128];
   c.modes_ptr=(uintptr_t)modes;c.encoders_ptr=(uintptr_t)enc;c.props_ptr=(uintptr_t)props;c.prop_values_ptr=(uintptr_t)vals;
   if(ioctl(drmfd,DRM_IOCTL_MODE_GETCONNECTOR,&c)<0)continue;
   mode=modes[0];for(unsigned j=0;j<c.count_modes;j++)if(modes[j].type&DRM_MODE_TYPE_PREFERRED){mode=modes[j];break;}
   for(unsigned j=0;j<c.count_modes;j++)if(modes[j].vrefresh==60){mode=modes[j];break;}
   if(want_cover?mode.hdisplay>=600:mode.hdisplay<600)continue;
   for(unsigned j=0;j<c.count_props;j++){
    struct drm_mode_get_property prop={.prop_id=props[j]};
    if(ioctl(drmfd,DRM_IOCTL_MODE_GETPROPERTY,&prop)==0){
     fprintf(stderr,"PROP %u %s=%llu\n",props[j],prop.name,(unsigned long long)vals[j]);
     if(!strcmp(prop.name,"DPMS")){
      struct drm_mode_connector_set_property setting={.value=0,.prop_id=props[j],.connector_id=c.connector_id};
      if(ioctl(drmfd,DRM_IOCTL_MODE_SETPROPERTY,&setting)<0)perror("DPMS ON");
     }
    }
   }

   struct drm_mode_get_encoder e={.encoder_id=c.encoder_id?c.encoder_id:enc[0]};
   if(ioctl(drmfd,DRM_IOCTL_MODE_GETENCODER,&e)<0)continue;
   crtc_id=e.crtc_id;for(unsigned j=0;!crtc_id&&j<res.count_crtcs;j++)if(e.possible_crtcs&(1u<<j))crtc_id=crtcs[j];
   if(!crtc_id)continue;
   width=mode.hdisplay;height=mode.vdisplay;connector_id=c.connector_id;
   struct drm_mode_create_dumb buffer={.width=width,.height=height,.bpp=32};
   if(ioctl(drmfd,DRM_IOCTL_MODE_CREATE_DUMB,&buffer)<0)continue;
   struct drm_mode_fb_cmd fb={.width=width,.height=height,.pitch=buffer.pitch,.bpp=32,.depth=24,.handle=buffer.handle};
   if(ioctl(drmfd,DRM_IOCTL_MODE_ADDFB,&fb)<0)continue;
   struct drm_mode_map_dumb map={.handle=buffer.handle};
   if(ioctl(drmfd,DRM_IOCTL_MODE_MAP_DUMB,&map)<0)continue;
   pixels=mmap(NULL,buffer.size,PROT_READ|PROT_WRITE,MAP_SHARED,drmfd,map.offset);
   if(pixels==MAP_FAILED){pixels=NULL;continue;}
   stride=buffer.pitch/4;fb_id=fb.fb_id;
   fprintf(stderr,"GUI DRM: %s %dx%d\n",path,width,height);return 0;
  }if(want_cover)return -1;close(drmfd);drmfd=-1;
 }return -1;
}
 #include "drm_atomic.h"
static void present(void){
 if(!screen_on)return;
 if(atomic_present()==0)return;
 struct drm_mode_crtc crtc={.set_connectors_ptr=(uintptr_t)&connector_id,.count_connectors=1,.crtc_id=crtc_id,.fb_id=fb_id,.mode_valid=1,.mode=mode};
 if(ioctl(drmfd,DRM_IOCTL_MODE_SETCRTC,&crtc)<0)perror("GUI SETCRTC");
 struct drm_mode_fb_dirty_cmd dirty={.fb_id=fb_id};
 if(ioctl(drmfd,DRM_IOCTL_MODE_DIRTYFB,&dirty)<0)perror("DIRTYFB");
 struct drm_mode_crtc_page_flip flip={.crtc_id=crtc_id,.fb_id=fb_id};
 if(ioctl(drmfd,DRM_IOCTL_MODE_PAGE_FLIP,&flip)<0)perror("PAGE_FLIP");
}
static int display_power(int on){
 if(on){if(atomic_present()<0)return -1;return 0;}
 if(atomic_power_off()<0)return -1;
 write_int_file("/sys/class/backlight/panel0-backlight/brightness",0);return 0;
}
static void execute_power_action(void){
 if(system_update_busy()||aios_running){show_notice("AGUARDE A TAREFA ATUAL");return;}
 if(note_dirty){note_save();if(note_dirty)return;}save_preferences();battery_stats_save();sync();int result;
 if(power_action==1)result=(int)syscall(SYS_reboot,LINUX_REBOOT_MAGIC1,LINUX_REBOOT_MAGIC2,LINUX_REBOOT_CMD_RESTART2,"recovery");
 else if(power_action==2)result=(int)syscall(SYS_reboot,LINUX_REBOOT_MAGIC1,LINUX_REBOOT_MAGIC2,LINUX_REBOOT_CMD_RESTART2,"download");
 else result=(int)syscall(SYS_reboot,LINUX_REBOOT_MAGIC1,LINUX_REBOOT_MAGIC2,LINUX_REBOOT_CMD_POWER_OFF,0);
 if(result<0){perror("power action");show_notice("FALHA NA ACAO DE ENERGIA");}
}
#else
static int display_power(int on){(void)on;return 0;}
static void present(void){}
static void execute_power_action(void){}
#endif
#include "fold_display.h"
static void tap_view(int x,int y){
 if(!screen_on)return;
 if(device_locked){if(y>=723&&y<=773&&x>=110&&x<=250){device_locked=0;page=3;controls_dirty=1;}return;}
 if(page==PAGE_AIOS){aios_tap(x,y);return;}
 if(page==PAGE_UPDATE){update_tap(x,y);return;}
 if(page==PAGE_BROWSER){browser_tap(x,y);return;}
 if(page==PAGE_APPEARANCE){appearance_tap(x,y);return;}
 if(page==PAGE_FILE_ACTIONS){file_actions_tap(x,y);return;}
 if(!screen_on)return;
 last_activity_ms=clock_ms();controls_dirty=1;
 if(page==PAGE_FONTS){fonts_tap(x,y);return;}
 if(page==PAGE_BATTERY||page==PAGE_BATTERY_USAGE||page==PAGE_BATTERY_MANAGER){battery_tap(x,y);return;}
 if(page==PAGE_NOTES||page==PAGE_INPUT){editor_tap(x,y);return;}
 if(page==PAGE_WIFI){wifi_tap(x,y);return;}
 if(page==PAGE_AUDIO){audio_tap(x,y);return;}
 if(page==PAGE_SUSPEND){suspend_tap(x,y);return;}
 if(y<50&&x>=190){if(page==PAGE_CONTROLS)page=return_page;else open_controls();return;}
 if(page==PAGE_CONTROLS){
  if(y>=260&&y<=310){set_brightness((x-38)*100/284);return;}
  if(y>=358&&y<=463){if(x<180)toggle_eco();else{battery_return_page=PAGE_CONTROLS;page=PAGE_BATTERY;}return;}
  if(y>=478&&y<=583){
   if(x<180)set_screen(0);
   else if(eco)show_notice("ECONOMIA USA 30 SEGUNDOS");
   else{timeout_secs=timeout_secs==30?60:timeout_secs==60?120:timeout_secs==120?0:30;prefs_changed();}
   return;
  }
  
 }
 else if(page==PAGE_POWER_CONFIRM){if(y>=349&&y<=407)execute_power_action();else if(y>=475&&y<=537)page=3;}
 else if(page==3){
  if(y>=175&&y<=252){battery_return_page=3;page=PAGE_BATTERY;}
  else if(y>=270&&y<532){int action=(y-270)/68;if((y-270)%68<58){if(action==0)set_screen(0);else{power_action=action;page=PAGE_POWER_CONFIRM;}}}
  else if(y>=566&&y<=610)page=PAGE_SUSPEND;

 }else if(page==2){
  if(y>=190&&y<190+FILE_VISIBLE_ROWS*33)files_open((y-190)/33);
  else if(y>=635&&y<=695){if(x<180)files_actions_open();else files_paste();}
  else if(y>=555&&y<=615){if(!document_path(file_path)){show_notice("CRIE EM DOCUMENTOS");return;}if(x<180)new_note(file_path);else{snprintf(note_directory,sizeof note_directory,"%s",file_path);begin_dialog(2,"NOVA PASTA","");}}
 }else if(page==0||page==PAGE_APPS)launcher_tap(x,y);
}
static void tap_logical(int x,int y){
 if(!screen_on)return;
 if(!device_locked&&page!=0&&y>=65&&y<=109){
  last_activity_ms=clock_ms();if(x>=20&&x<=65){navigate_back();return;}if(x>=295&&x<=340){navigate_close();return;}
  int action=(page==PAGE_NOTES&&x>=184&&x<=278)||(page==PAGE_WIFI&&x>=176&&x<=278)||(page==PAGE_BROWSER&&x>=82&&x<=278);
  if(!action)return;
 }
 int old=page;tap_view(x,y);record_navigation(old,page);
}

static int gesture_x=0,gesture_y=0,gesture_slider=0;
static void gesture_start(int x,int y){
 gesture_x=x*360/width;gesture_y=y*360/width;
 gesture_slider=screen_on&&page==PAGE_CONTROLS&&gesture_y>=258&&gesture_y<=315;
 if(screen_on)last_activity_ms=clock_ms();
 if(gesture_slider)tap_logical(gesture_x,gesture_y);
}
static void gesture_move(int x,int y){
 (void)y;if(!screen_on)return;last_activity_ms=clock_ms();
 if(gesture_slider){int value=clamp_int((x*360/width-38)*100/284,5,eco?35:100);if(value!=brightness_pct)set_brightness(value);}
}
static void gesture_end(int x,int y){
 int lx=x*360/width,ly=y*360/width;
 if(!screen_on)return;
 if(device_locked){if(gesture_y-ly>=70){device_locked=0;last_activity_ms=clock_ms();controls_dirty=1;}return;}
 if(page==PAGE_BROWSER&&gesture_y>=140&&gesture_y<760&&abs(gesture_y-ly)>30){if(browser_reader_mode){int max=reader_document&&(int)reader_document->line_count>25?(int)reader_document->line_count-25:0;reader_offset=clamp_int(reader_offset+(gesture_y>ly?12:-12),0,max);controls_dirty=1;}else browser_command(gesture_y>ly?"S 5\n":"S -5\n");return;}
 (void)lx;
 if(!screen_on)return;
 if(gesture_slider){gesture_move(x,y);gesture_slider=0;return;}
 if(page==0&&gesture_y>=200&&gesture_y-ly>=60){record_navigation(page,PAGE_APPS);page=PAGE_APPS;controls_dirty=1;return;}
 if(page==PAGE_APPS&&gesture_y>=150&&ly-gesture_y>=70){navigate_close();return;}
 if(gesture_y<=75&&ly-gesture_y>=60){open_controls();return;}
 if(abs(lx-gesture_x)<25&&abs(ly-gesture_y)<25)tap_logical(lx,ly);
}
#ifndef LAB_PREVIEW
static int event_relevant_key(int code){return code==KEY_POWER||code==KEY_VOLUMEUP||code==KEY_VOLUMEDOWN;}
#endif
static volatile sig_atomic_t gui_exit_requested=0;
static void request_gui_exit(int signal_number){(void)signal_number;gui_exit_requested=1;}
int main(int argc,char **argv){
 signal(SIGPIPE,SIG_IGN);
 signal(SIGTERM,request_gui_exit);
#ifdef LAB_PREVIEW
 init_storage();init_controls();load_preferences();font_init();battery_stats_init();appearance_init();width=1080;height=2640;stride=width;pixels=calloc((size_t)height*stride,4);
 page=argc>2?atoi(argv[2]):0;draw();FILE *f=fopen(argc>1?argv[1]:"preview.ppm","wb");if(!f)return 1;
 fprintf(f,"P6\n%d %d\n255\n",width,height);
 for(int i=0;i<width*height;i++){uint8_t rgb[]={pixels[i]>>16,pixels[i]>>8,pixels[i]};fwrite(rgb,1,3,f);}fclose(f);free(pixels);return 0;
#else
 (void)argc;(void)argv;
 for(int i=0;open_display(0)<0;i++){if(i>=60){fprintf(stderr,"GUI: nenhum display DRM disponivel\n");return 1;}sleep(1);}
 setenv("TZ","BRT3",1);tzset();init_storage();init_controls();load_preferences();font_init();battery_stats_init();appearance_init();char updates_dir[1024];snprintf(updates_dir,sizeof updates_dir,"%s/Atualizacoes",documents_root);mkdir(updates_dir,0700);device_locked=lock_enabled;snprintf(file_path,sizeof file_path,"%s",documents_root);boot_animation();draw();present();controls_dirty=0;
 struct pollfd fds[32];int maxx[32]={0},maxy[32]={0},tx[32]={0},ty[32]={0},down[32]={0},previous_down[32]={0},slots[32]={0};
 for(int n=0;n<32;n++)fds[n]=(struct pollfd){.fd=-1,.events=POLLIN};
 long long last_input_scan=-1000;
 for(;;){
  if(clock_ms()-last_input_scan>=1000){last_input_scan=clock_ms();
  for(int n=0;n<32;n++)if(fds[n].fd<0){
   char path[128],device_name[128]={0};
   snprintf(path,sizeof path,"/sys/class/input/event%d/device/name",n);FILE *nf=fopen(path,"r");
   if(nf){fgets(device_name,sizeof device_name,nf);fclose(nf);}
   if(strstr(device_name,"touchpad")||strstr(device_name,"touchproximity"))continue;
   snprintf(path,sizeof path,"/sys/class/input/event%d/dev",n);FILE *df=fopen(path,"r");unsigned major_num,minor_num;
   if(df){if(fscanf(df,"%u:%u",&major_num,&minor_num)==2){snprintf(path,sizeof path,"/dev/input/event%d",n);mknod(path,S_IFCHR|0600,makedev(major_num,minor_num));}fclose(df);}
   snprintf(path,sizeof path,"/dev/input/event%d",n);int fd=open(path,O_RDONLY|O_NONBLOCK);if(fd<0)continue;
   struct input_absinfo ax={0},ay={0};
   if(ioctl(fd,EVIOCGABS(ABS_MT_POSITION_X),&ax)<0)ioctl(fd,EVIOCGABS(ABS_X),&ax);
   if(ioctl(fd,EVIOCGABS(ABS_MT_POSITION_Y),&ay)<0)ioctl(fd,EVIOCGABS(ABS_Y),&ay);
   maxx[n]=ax.maximum>0?ax.maximum:width-1;maxy[n]=ay.maximum>0?ay.maximum:height-1;
   fds[n]=(struct pollfd){.fd=fd,.events=POLLIN};char name[128]={0};ioctl(fd,EVIOCGNAME(sizeof name),name);
   fprintf(stderr,"INPUT event%d %s range=%d,%d\n",n,name,maxx[n],maxy[n]);
  }
  }
  if(poll(fds,32,power_down_ms>=0?100:500)>0)for(int i=0;i<32;i++){
   if(fds[i].revents&(POLLERR|POLLHUP|POLLNVAL)){close(fds[i].fd);fds[i].fd=-1;continue;}
   if(!(fds[i].revents&POLLIN))continue;
   struct input_event e;while(read(fds[i].fd,&e,sizeof e)==sizeof e){
    if(e.type==EV_ABS&&e.code==ABS_MT_SLOT){slots[i]=e.value;continue;}
    if(e.type==EV_ABS&&slots[i]==0){
     if(e.code==ABS_MT_POSITION_X||e.code==ABS_X)tx[i]=e.value*width/(maxx[i]+1);
     if(e.code==ABS_MT_POSITION_Y||e.code==ABS_Y)ty[i]=e.value*height/(maxy[i]+1);
     if(e.code==ABS_MT_TRACKING_ID)down[i]=e.value>=0;
    }
    if(e.type==EV_KEY&&e.code==BTN_TOUCH)down[i]=e.value!=0;
    if(e.type==EV_KEY&&event_relevant_key(e.code)){fprintf(stderr,"KEY %u %d\n",e.code,e.value);key_event(e.code,e.value,clock_ms());}
    if(e.type==EV_SYN&&e.code==SYN_DROPPED){down[i]=previous_down[i]=0;gesture_slider=0;}
    if(e.type==EV_SYN&&e.code==SYN_REPORT){
     if(down[i]&&!previous_down[i])gesture_start(tx[i],ty[i]);
     else if(down[i])gesture_move(tx[i],ty[i]);
     else if(previous_down[i])gesture_end(tx[i],ty[i]);
     previous_down[i]=down[i];
    }
   }
  }
  if(gui_exit_requested&&!system_update_busy()){if(note_dirty)note_save();if(!note_dirty){save_preferences();battery_stats_save();sync();return 0;}gui_exit_requested=0;}
  controls_tick(clock_ms());
  features_tick(clock_ms());
  aios_tick(clock_ms());
  if(controls_dirty&&screen_on){draw();present();controls_dirty=0;}
 }
#endif
}
