#define LAB_PREVIEW
#define main preview_main
#include "../src/gui.c"
#undef main
#include <assert.h>
int main(void){
 assert(font_mode==0);init_controls();page=0;tap_logical(180,740);assert(page==PAGE_APPS);tap_logical(260,480);assert(page==PAGE_FONTS);
 fonts_tap(240,230);assert(font_mode==1);fonts_tap(60,230);assert(font_mode==0);
 page=PAGE_INPUT;dialog_text[0]=0;keyboard_mode=0;keyboard_shift=0;keyboard_add(keyboard_key(1,0));keyboard_shift=1;keyboard_add(keyboard_key(1,0));assert(!strcmp(dialog_text,"aA"));
 char path[]="/tmp/flip-invalid-atlas-XXXXXX";int fd=mkstemp(path);assert(fd>=0);assert(write(fd,"FPF1",4)==4);close(fd);unsigned char *out=NULL;assert(font_read_atlas(path,&out)<0&&out==NULL);unlink(path);
 puts("PASS: pixel default, font page navigation, switching, mixed case, invalid atlas rejected");
}
