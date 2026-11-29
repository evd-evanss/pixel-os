#define LAB_PREVIEW
#define main preview_main
#include "../src/gui.c"
#undef main
#include <assert.h>
static void reset_ui(void){page=0;screen_on=1;device_locked=0;lock_enabled=0;navigation_count=0;note_dirty=0;update_busy=0;notice[0]=0;}
static unsigned long frame_sum(void){unsigned long sum=5381;for(int i=0;i<width*height;i++)sum=(sum*33)^pixels[i];return sum;}
int main(void){
 init_controls();width=1080;height=2640;stride=1080;pixels=calloc((size_t)height*stride,4);assert(pixels);font_mode=0;text_size_pct=110;
 reset_ui();gesture_start(180*3,740*3);gesture_end(180*3,450*3);assert(page==PAGE_APPS);tap_logical(100,725);assert(page==1);tap_logical(42,87);assert(page==PAGE_APPS);tap_logical(318,87);assert(page==0);
 tap_logical(180,740);assert(page==PAGE_APPS);tap_logical(100,582);assert(page==PAGE_APPEARANCE);tap_logical(100,490);assert(page==PAGE_FONTS);tap_logical(42,87);assert(page==PAGE_APPEARANCE);tap_logical(318,87);assert(page==0);
 page=PAGE_WIFI;navigation_count=0;begin_dialog(3,"Senha","");keyboard_add("Teste@123");password_visible=1;tap_logical(318,87);assert(page==PAGE_WIFI&&!dialog_text[0]&&!password_visible);
 page=PAGE_UPDATE;update_busy=1;tap_logical(318,87);assert(page==PAGE_UPDATE);update_busy=0;tap_logical(318,87);assert(page==0);
 char tmp[]="/tmp/pixel-ui-XXXXXX";assert(mkdtemp(tmp));snprintf(documents_root,sizeof documents_root,"%s",tmp);snprintf(note_directory,sizeof note_directory,"%s",tmp);snprintf(note_name,sizeof note_name,"teste.txt");snprintf(note_text,sizeof note_text,"Nota preservada aA@123ç");note_dirty=1;page=PAGE_NOTES;tap_logical(318,87);assert(page==0&&!note_dirty);char path[1024];snprintf(path,sizeof path,"%s/teste.txt",tmp);FILE *f=fopen(path,"r");assert(f);char data[128];assert(fgets(data,sizeof data,f));fclose(f);assert(!strcmp(data,note_text));unlink(path);
 char sub[1024];snprintf(sub,sizeof sub,"%s/Pasta",tmp);assert(!mkdir(sub,0700));snprintf(file_path,sizeof file_path,"%s",sub);page=2;tap_logical(42,87);assert(page==2&&!strcmp(file_path,tmp));rmdir(sub);rmdir(tmp);
 int original_font=font_mode,original_size=text_size_pct;draw_boot_frame(0);unsigned long first=frame_sum();draw_boot_frame(500);unsigned long middle=frame_sum();draw_boot_frame(1000);unsigned long end=frame_sum();assert(first!=middle&&middle!=end&&font_mode==original_font&&text_size_pct==original_size);
 free(pixels);puts("PASS: drawer gestures/taps, real back stack, app close, secret clearing, update guard, note autosave, folder up, animated boot, font settings preserved");
}
