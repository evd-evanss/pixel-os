#define _GNU_SOURCE
#include "../src/aios_tools.h"
#include <assert.h>
static void put(int dir,const char *name,const char *text){int f=openat(dir,name,O_CREAT|O_TRUNC|O_WRONLY,0600);assert(f>=0);assert(!aios_write_all(f,text,strlen(text)));close(f);}
int main(void){
 char tmp[]="/tmp/aios-tools-XXXXXX";assert(mkdtemp(tmp));int root=open(tmp,O_RDONLY|O_DIRECTORY);assert(root>=0);
 put(root,"capacity","64\n");put(root,"max_brightness","510\n");put(root,"brightness","0\n");put(root,"chosen.txt","Texto com acentos: ação.\n");put(root,"other.txt","Nao concedido");
 assert(!symlinkat("/etc/passwd",root,"escape"));assert(!mkdirat(root,"sub",0700));assert(!symlinkat("..",root,"sub/back"));
 struct aios_policy p={.grants=AIOS_BATTERY_READ,.documents_fd=root,.battery_fd=root,.backlight_fd=root,.brightness_target=35};snprintf(p.document,sizeof p.document,"chosen.txt");
 struct aios_request q={.version=1,.capability=AIOS_DOCUMENT_READ};snprintf(q.path,sizeof q.path,"chosen.txt");struct aios_response r;aios_call(&p,&q,&r);assert(!r.ok&&!strcmp(r.text,"PERMISSION_DENIED"));
 q.capability=AIOS_BATTERY_READ;aios_call(&p,&q,&r);assert(r.ok&&r.value==64);
 p.grants=31;p.calls=0;q.capability=AIOS_DOCUMENT_READ;aios_call(&p,&q,&r);assert(r.ok&&strstr(r.text,"ação"));
 snprintf(q.path,sizeof q.path,"other.txt");aios_call(&p,&q,&r);assert(!r.ok&&!strcmp(r.text,"DOCUMENT_NOT_GRANTED"));
 const char *bad[]={"../chosen.txt","/etc/passwd","sub/../chosen.txt","sub//chosen.txt","sub/",".","x\ny"};
 for(unsigned i=0;i<sizeof bad/sizeof bad[0];i++)assert(!aios_safe_relative(bad[i]));
 assert(aios_open_document(root,"escape")==-1);assert(aios_open_document(root,"sub/back/chosen.txt")==-1);
 assert(!mkfifoat(root,"pipe",0600));int pipe=aios_open_document(root,"pipe");assert(pipe>=0);close(pipe);snprintf(p.document,sizeof p.document,"pipe");snprintf(q.path,sizeof q.path,"pipe");aios_call(&p,&q,&r);assert(!r.ok);
 p.calls=0;q.capability=AIOS_BRIGHTNESS_SET;q.value=100;aios_call(&p,&q,&r);assert(!r.ok);q.value=35;aios_call(&p,&q,&r);assert(r.ok);int raw;assert(!aios_read_number(root,"brightness",&raw)&&raw==179);
 q.capability=AIOS_NOTE_CREATE;snprintf(q.text,sizeof q.text,"Nota nova: ç @ #\n");aios_call(&p,&q,&r);assert(r.ok);char created[512];snprintf(created,sizeof created,"%s",r.text);int f=aios_open_document(root,created);assert(f>=0);char content[100]={0};assert(read(f,content,sizeof content-1)>0);close(f);assert(!strcmp(content,q.text));
 char second[512];aios_call(&p,&q,&r);assert(r.ok&&strcmp(created,r.text));snprintf(second,sizeof second,"%s",r.text);
 q.text[0]=(char)0xff;q.text[1]=0;aios_call(&p,&q,&r);assert(!r.ok);
 p.calls=0;q.capability=AIOS_DOCUMENTS_LIST;q.text[0]=0;aios_call(&p,&q,&r);assert(r.ok&&!strstr(r.text,"escape")&&!strstr(r.text,"pipe"));
 q.capability=AIOS_BATTERY_READ;for(int i=0;i<AIOS_CALL_LIMIT;i++)aios_call(&p,&q,&r);assert(!r.ok&&!strcmp(r.text,"CALL_LIMIT"));
 p.calls=0;q.version=2;aios_call(&p,&q,&r);assert(!r.ok&&!strcmp(r.text,"INVALID_REQUEST"));q.version=1;memset(q.path,'x',sizeof q.path);aios_call(&p,&q,&r);assert(!r.ok);
 assert(!aios_utf8_text((unsigned char *)"a\0b",3));assert(!aios_utf8_text((unsigned char *)"\xed\xa0\x80",3));
 unlinkat(root,created,0);unlinkat(root,second,0);unlinkat(root,"AIOS",AT_REMOVEDIR);unlinkat(root,"sub/back",0);unlinkat(root,"sub",AT_REMOVEDIR);
 const char *files[]={"capacity","max_brightness","brightness","chosen.txt","other.txt","escape","pipe"};for(unsigned i=0;i<sizeof files/sizeof files[0];i++)unlinkat(root,files[i],0);close(root);assert(!rmdir(tmp));
 puts("PASS: AIOS grants, exact document scope, traversal/symlink/FIFO checks, UTF-8, bounded calls, brightness target and new notes");return 0;
}
