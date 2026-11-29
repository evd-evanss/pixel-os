#ifndef AIOS_TOOLS_H
#define AIOS_TOOLS_H
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>
#define AIOS_TEXT_MAX 4096
#define AIOS_PATH_MAX 512
#define AIOS_CALL_LIMIT 8
#define AIOS_BATTERY_READ 1u
#define AIOS_BRIGHTNESS_SET 2u
#define AIOS_DOCUMENTS_LIST 4u
#define AIOS_DOCUMENT_READ 8u
#define AIOS_NOTE_CREATE 16u
struct aios_request {uint32_t version,capability;int value;char path[AIOS_PATH_MAX];char text[AIOS_TEXT_MAX];};
struct aios_response {int ok,value;char text[AIOS_TEXT_MAX];};
struct aios_policy {unsigned grants,calls;int brightness_target;int documents_fd,battery_fd,backlight_fd;char document[AIOS_PATH_MAX];};
static int aios_safe_relative(const char *path){
 if(!path||!*path||*path=='/'||strlen(path)>=AIOS_PATH_MAX)return 0;
 const char *start=path;
 for(const char *p=path;;p++){
  if((unsigned char)*p<32&&*p)return 0;
  if(*p=='/'||!*p){size_t n=(size_t)(p-start);if(!n||(n==1&&start[0]=='.')||(n==2&&start[0]=='.'&&start[1]=='.'))return 0;start=p+1;}
  if(!*p)break;
 }return 1;
}
static int aios_open_document(int root,const char *relative){
 if(root<0||!aios_safe_relative(relative)){errno=EINVAL;return -1;}
 char copy[AIOS_PATH_MAX];snprintf(copy,sizeof copy,"%s",relative);int dir=dup(root);if(dir<0)return -1;char *part=copy;
 for(;;){char *slash=strchr(part,'/');if(slash)*slash=0;
  int next=openat(dir,part,O_RDONLY|O_NOFOLLOW|O_CLOEXEC|O_NONBLOCK|(slash?O_DIRECTORY:0));close(dir);if(next<0)return -1;
  if(!slash)return next;dir=next;part=slash+1;
 }
}
static int aios_utf8_text(const unsigned char *s,size_t n){
 for(size_t i=0;i<n;){uint32_t c=s[i++];if(c<128){if(c<32&&c!='\n'&&c!='\r'&&c!='\t')return 0;continue;}
  unsigned more;uint32_t min;if(c>=0xc2&&c<=0xdf){more=1;c&=31;min=128;}else if(c>=0xe0&&c<=0xef){more=2;c&=15;min=2048;}else if(c>=0xf0&&c<=0xf4){more=3;c&=7;min=65536;}else return 0;
  if(i+more>n)return 0;while(more--){unsigned b=s[i++];if((b&192)!=128)return 0;c=(c<<6)|(b&63);}
  if(c<min||c>0x10ffff||(c>=0xd800&&c<=0xdfff))return 0;
 }return 1;
}
static void aios_fail(struct aios_response *r,const char *why){r->ok=0;snprintf(r->text,sizeof r->text,"%s",why);}
static int aios_read_number(int dir,const char *name,int *value){
 int fd=openat(dir,name,O_RDONLY|O_NOFOLLOW|O_CLOEXEC|O_NONBLOCK);if(fd<0)return -1;
 char data[64];ssize_t n=read(fd,data,sizeof data-1);close(fd);if(n<=0)return -1;data[n]=0;
 char *end;errno=0;long number=strtol(data,&end,10);if(errno||end==data||number<0||number>1000000)return -1;
 while(*end==' '||*end=='\n'||*end=='\t')end++;if(*end)return -1;*value=(int)number;return 0;
}
static int aios_write_all(int fd,const char *data,size_t n){while(n){ssize_t w=write(fd,data,n);if(w<0&&errno==EINTR)continue;if(w<=0)return -1;data+=w;n-=(size_t)w;}return 0;}
static void aios_call(struct aios_policy *p,const struct aios_request *q,struct aios_response *r){
 memset(r,0,sizeof *r);
 if(++p->calls>AIOS_CALL_LIMIT){aios_fail(r,"CALL_LIMIT");return;}
 if(q->version!=1||!memchr(q->path,0,sizeof q->path)||!memchr(q->text,0,sizeof q->text)){aios_fail(r,"INVALID_REQUEST");return;}
 unsigned cap=q->capability;if(!cap||(cap&(cap-1))||!(p->grants&cap)){aios_fail(r,"PERMISSION_DENIED");return;}
 if(cap==AIOS_BATTERY_READ){int n;if(aios_read_number(p->battery_fd,"capacity",&n)||n>100){aios_fail(r,"BATTERY_UNAVAILABLE");return;}r->value=n;snprintf(r->text,sizeof r->text,"Bateria: %d%%",n);}
 else if(cap==AIOS_BRIGHTNESS_SET){
  if(q->value<5||q->value>100||q->value!=p->brightness_target){aios_fail(r,"BRIGHTNESS_RANGE");return;}
  int max;if(aios_read_number(p->backlight_fd,"max_brightness",&max)||max<1||max>65535){aios_fail(r,"BACKLIGHT_UNAVAILABLE");return;}
  int fd=openat(p->backlight_fd,"brightness",O_WRONLY|O_NOFOLLOW|O_CLOEXEC|O_NONBLOCK);char data[32];int n=snprintf(data,sizeof data,"%d\n",(q->value*max+50)/100);
  if(fd<0){aios_fail(r,"BRIGHTNESS_WRITE_FAILED");return;}int result=aios_write_all(fd,data,(size_t)n);close(fd);if(result){aios_fail(r,"BRIGHTNESS_WRITE_FAILED");return;}
  r->value=q->value;snprintf(r->text,sizeof r->text,"Brilho aplicado: %d%%",q->value);
 }
 else if(cap==AIOS_DOCUMENTS_LIST){
  int fd=openat(p->documents_fd,".",O_RDONLY|O_DIRECTORY|O_CLOEXEC);DIR *dir=fd<0?NULL:fdopendir(fd);
  if(!dir){if(fd>=0)close(fd);aios_fail(r,"DOCUMENTS_UNAVAILABLE");return;}
  size_t used=0;struct dirent *e;while((e=readdir(dir))&&r->value<50){if(e->d_name[0]=='.')continue;struct stat st;if(fstatat(p->documents_fd,e->d_name,&st,AT_SYMLINK_NOFOLLOW)||(!S_ISREG(st.st_mode)&&!S_ISDIR(st.st_mode)))continue;
   size_t n=strlen(e->d_name);if(!aios_utf8_text((const unsigned char *)e->d_name,n)||strchr(e->d_name,'\n')||strchr(e->d_name,'\r'))continue;
   if(used+n+2>=sizeof r->text)break;memcpy(r->text+used,e->d_name,n);used+=n;r->text[used++]='\n';r->value++;
  }closedir(dir);r->text[used]=0;
 }
 else if(cap==AIOS_DOCUMENT_READ){
  if(!p->document[0]||strcmp(q->path,p->document)){aios_fail(r,"DOCUMENT_NOT_GRANTED");return;}
  int fd=aios_open_document(p->documents_fd,q->path);struct stat st;if(fd<0){aios_fail(r,"DOCUMENT_UNAVAILABLE");return;}
  if(fstat(fd,&st)||!S_ISREG(st.st_mode)||st.st_size<0||st.st_size>=AIOS_TEXT_MAX){close(fd);aios_fail(r,"TEXT_LIMIT_4095_BYTES");return;}
  size_t used=0;for(;;){ssize_t n=read(fd,r->text+used,sizeof r->text-1-used);if(n<0&&errno==EINTR)continue;if(n<0){close(fd);aios_fail(r,"READ_FAILED");return;}if(!n)break;used+=(size_t)n;if(used==sizeof r->text-1){char extra;if(read(fd,&extra,1)!=0){close(fd);aios_fail(r,"TEXT_LIMIT_4095_BYTES");return;}break;}}
  close(fd);if(!aios_utf8_text((unsigned char *)r->text,used)){aios_fail(r,"UTF8_TEXT_REQUIRED");return;}r->text[used]=0;r->value=(int)used;
 }
 else if(cap==AIOS_NOTE_CREATE){
  size_t n=strlen(q->text);if(!n||!aios_utf8_text((const unsigned char *)q->text,n)){aios_fail(r,"UTF8_TEXT_REQUIRED");return;}
  if(mkdirat(p->documents_fd,"AIOS",0700)<0&&errno!=EEXIST){aios_fail(r,"NOTES_UNAVAILABLE");return;}
  int dir=openat(p->documents_fd,"AIOS",O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);if(dir<0){aios_fail(r,"NOTES_UNAVAILABLE");return;}
  char name[80],temporary[100];int fd=-1;for(int i=0;i<16;i++){snprintf(name,sizeof name,"nota-%ld-%u-%d.txt",(long)getpid(),p->calls,i);snprintf(temporary,sizeof temporary,".%s.pending",name);fd=openat(dir,temporary,O_WRONLY|O_CREAT|O_EXCL|O_NOFOLLOW|O_CLOEXEC,0600);if(fd>=0||errno!=EEXIST)break;}
  if(fd<0){close(dir);aios_fail(r,"NOTE_CREATE_FAILED");return;}
  int bad=aios_write_all(fd,q->text,n);if(!bad)bad=fsync(fd);if(close(fd))bad=1;if(bad){unlinkat(dir,temporary,0);close(dir);aios_fail(r,"NOTE_WRITE_FAILED");return;}
  if(linkat(dir,temporary,dir,name,0)){unlinkat(dir,temporary,0);close(dir);aios_fail(r,"NOTE_PUBLISH_FAILED");return;}
  if(unlinkat(dir,temporary,0)){close(dir);aios_fail(r,"NOTE_CREATED_CLEANUP_UNCERTAIN");return;}
  if(fsync(dir)){close(dir);aios_fail(r,"NOTE_CREATED_SYNC_UNCERTAIN");return;}close(dir);snprintf(r->text,sizeof r->text,"AIOS/%s",name);r->value=(int)n;
 }else{aios_fail(r,"UNKNOWN_TOOL");return;}r->ok=1;
}
#endif
