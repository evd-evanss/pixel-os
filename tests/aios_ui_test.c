#define LAB_PREVIEW
#define main preview_main
#include "../src/gui.c"
#undef main
#include <assert.h>
int main(void){
 init_controls();screen_on=1;device_locked=0;page=0;note_dirty=0;update_busy=0;
 tap_logical(180,370);assert(page==PAGE_AIOS&&aios_pending==-1);
 tap_logical(100,410);assert(aios_pending==0);tap_logical(100,600);assert(aios_pending==-1&&!aios_running);
 tap_logical(100,580);assert(aios_pending==2);tap_logical(100,510);assert(!aios_running&&!strcmp(aios_phase,"PREVIEW"));
 snprintf(documents_root,sizeof documents_root,"/tmp/documents");aios_offer_document("/tmp/other/secret");assert(aios_pending==-1);
 aios_offer_document("/tmp/documents/teste.txt");assert(aios_pending==3&&!strcmp(aios_document,"teste.txt"));
 tap_logical(318,87);assert(page==0);
 update_busy=1;aios_offer(0);assert(aios_pending==3);update_busy=0;
 puts("PASS: AIOS task entry, permission confirmation/cancel, no execution in preview, selected document and update guard");return 0;
}
