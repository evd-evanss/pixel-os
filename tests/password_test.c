#define LAB_PREVIEW
#define main preview_main
#include "../src/gui.c"
#undef main
#include <assert.h>
int main(void){
 init_controls();page=PAGE_WIFI;begin_dialog(3,"SENHA DO WIFI","");assert(!password_visible);
 keyboard_add("Teste@123á");char original[129];strcpy(original,dialog_text);
 editor_tap(80,275);assert(password_visible&&!strcmp(dialog_text,original));editor_tap(80,275);assert(!password_visible&&!strcmp(dialog_text,original));
 editor_tap(80,275);assert(password_visible);editor_tap(80,390);assert(page==PAGE_WIFI&&!dialog_text[0]);
 begin_dialog(3,"SENHA DO WIFI","");assert(!password_visible);keyboard_add("Teste@123á");
 width=1080;height=2640;stride=width;pixels=calloc((size_t)height*stride,4);editor_tap(80,275);draw_input_page();free(pixels);
 puts("PASS: show/hide preserves exact UTF8 password, cancel clears, next dialog hidden");
}
