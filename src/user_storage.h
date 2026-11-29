#include <limits.h>
/* Persistencia do prototipo: pasta exclusiva no cache ext4, sem formatacao. */
#define PAGE_NOTES 7
#define PAGE_INPUT 8
#define PAGE_WIFI 9
#define PAGE_AUDIO 10
#define PAGE_SUSPEND 11
#define NOTE_MAX 8192
static int storage_available=0,note_dirty=0,dialog_kind=0,dialog_return=0;
static long long prefs_due_ms=0;
static char documents_root[512]="/tmp/documents",note_directory[512]="/tmp/documents";
static char note_name[128]="nota-001.txt",note_text[NOTE_MAX]="",dialog_text[129]="",dialog_title[64]="";
static int keyboard_mode=0,keyboard_shift=0;
static int password_visible=0;
static int audio_volume=35;
static int font_mode=0;
static void note_save(void);
static void refresh_file_listing(void);
static void wifi_submit_password(const char *value);
static int safe_name(const char *name){return name&&name[0]&&strlen(name)<128&&strcmp(name,".")&&strcmp(name,"..")&&!strchr(name,'/')&&!strchr(name,'\\')&&!strchr(name,'\n')&&!strchr(name,'\r');}
static int document_path(const char *path){
 if(!path||strstr(path,"/../")||strstr(path,"/./"))return 0;
 char root[PATH_MAX],resolved[PATH_MAX];if(!realpath(documents_root,root))return 0;
 if(!realpath(path,resolved)){char parent[1024];snprintf(parent,sizeof parent,"%s",path);char *slash=strrchr(parent,'/');if(!slash)return 0;*slash=0;if(!realpath(parent,resolved))return 0;}
 size_t n=strlen(root);return !strncmp(resolved,root,n)&&(resolved[n]==0||resolved[n]=='/');
}
static int atomic_save(const char *path,const void *data,size_t size){
 char tmp[1152];int fd=-1;
 for(int attempt=0;attempt<8;attempt++){snprintf(tmp,sizeof tmp,"%s.tmp-%ld-%d",path,(long)getpid(),attempt);fd=open(tmp,O_WRONLY|O_CREAT|O_EXCL|O_NOFOLLOW|O_CLOEXEC,0600);if(fd>=0)break;if(errno!=EEXIST)return -1;}
 if(fd<0)return -1;size_t done=0;
 while(done<size){ssize_t n=write(fd,(const char*)data+done,size-done);if(n<=0){close(fd);unlink(tmp);return -1;}done+=(size_t)n;}
 if(fsync(fd)<0){close(fd);unlink(tmp);return -1;}close(fd);
 if(rename(tmp,path)<0){unlink(tmp);return -1;}
 char parent[1024];snprintf(parent,sizeof parent,"%s",path);char *slash=strrchr(parent,'/');if(slash){*slash=0;int d=open(parent[0]?parent:"/",O_RDONLY|O_DIRECTORY|O_CLOEXEC);if(d>=0){fsync(d);close(d);}}
 return 0;
}
static void prefs_changed(void){prefs_due_ms=clock_ms()+700;}
static void save_preferences(void){
#ifndef LAB_PREVIEW
 if(!storage_available){prefs_due_ms=0;return;}
 char data[512];int size=snprintf(data,sizeof data,"version=1\nbrightness=%d\neco=%d\ntimeout=%d\nvolume=%d\nfont=%d\ntheme=%d\nwallpaper=%d\ntextsize=%d\nlock=%d\nfold=%d\ncover=%d\n",brightness_pct,eco,timeout_secs,audio_volume,font_mode,theme_choice,wallpaper_choice,text_size_pct,lock_enabled,fold_enabled,cover_enabled);
 if(atomic_save("/persist/settings.conf",data,(size_t)size)<0)show_notice("FALHA AO SALVAR PREFERENCIAS");
#endif
 prefs_due_ms=0;
}
static void load_preferences(void){
#ifndef LAB_PREVIEW
 if(!storage_available)return;FILE *f=fopen("/persist/settings.conf","r");if(!f)return;
 char key[32];int value;int saved_brightness=brightness_pct;
 while(fscanf(f,"%31[^=]=%d\n",key,&value)==2){
  if(!strcmp(key,"theme")&&value>=0&&value<=2)theme_choice=value;
  else if(!strcmp(key,"wallpaper")&&value>=0&&value<=3)wallpaper_choice=value;
  else if(!strcmp(key,"textsize")&&(value==90||value==100||value==110))text_size_pct=value;
  else if(!strcmp(key,"lock"))lock_enabled=value==1;
  else if(!strcmp(key,"fold"))fold_enabled=value==1;
  else if(!strcmp(key,"cover"))cover_enabled=value==1;
  else if(!strcmp(key,"brightness"))saved_brightness=clamp_int(value,5,100);
  else if(!strcmp(key,"eco"))eco=value==1;
  else if(!strcmp(key,"timeout")&&(value==0||value==30||value==60||value==120))timeout_secs=value;
  else if(!strcmp(key,"font")&&value>=0&&value<=2)font_mode=value;
  else if(!strcmp(key,"volume"))audio_volume=clamp_int(value,0,100);
 }fclose(f);brightness_before_eco=saved_brightness;set_brightness(saved_brightness);prefs_due_ms=0;
#endif
}
static void init_storage(void){
#ifndef LAB_PREVIEW
 struct statfs s;
 if(statfs("/persist",&s)==0&&(unsigned long)s.f_type==0xef53){storage_available=1;snprintf(documents_root,sizeof documents_root,"/persist/documents");}
#endif
 mkdir(documents_root,0700);snprintf(note_directory,sizeof note_directory,"%s",documents_root);
}
static void new_note(const char *directory){
 if(note_dirty){note_save();if(note_dirty)return;}
 snprintf(note_directory,sizeof note_directory,"%s",directory&&document_path(directory)?directory:documents_root);
 char path[1024];for(int n=1;n<10000;n++){snprintf(note_name,sizeof note_name,"nota-%03d.txt",n);snprintf(path,sizeof path,"%s/%s",note_directory,note_name);if(access(path,F_OK)<0)break;}
 note_text[0]=0;note_dirty=0;page=PAGE_NOTES;controls_dirty=1;
}
static void note_save(void){
 if(!safe_name(note_name)||!document_path(note_directory)){show_notice("NOME OU PASTA INVALIDOS");return;}
 char path[1024];snprintf(path,sizeof path,"%s/%s",note_directory,note_name);
 if(atomic_save(path,note_text,strlen(note_text))<0){show_notice("NAO FOI POSSIVEL SALVAR");return;}
 note_dirty=0;show_notice(storage_available?"TEXTO SALVO NO ARMAZENAMENTO":"SALVO EM RAM ATE REINICIAR");
}
static void open_note_file(const char *path){
 if(!document_path(path)){show_notice("EDITE TEXTOS EM DOCUMENTOS");return;}
 if(note_dirty){note_save();if(note_dirty)return;}
 int fd=open(path,O_RDONLY|O_NOFOLLOW|O_CLOEXEC);struct stat st;
 if(fd<0||fstat(fd,&st)<0||!S_ISREG(st.st_mode)||st.st_size>=NOTE_MAX){if(fd>=0)close(fd);show_notice("TEXTO MUITO GRANDE OU INVALIDO");return;}
 ssize_t n=read(fd,note_text,NOTE_MAX-1);close(fd);if(n<0){show_notice("FALHA AO LER TEXTO");return;}note_text[n]=0;
 for(ssize_t i=0;i<n;i++)if((unsigned char)note_text[i]<32&&note_text[i]!='\n'&&note_text[i]!='\t'&&note_text[i]!='\r'){show_notice("ESTE ARQUIVO NAO E TEXTO");return;}
 snprintf(note_directory,sizeof note_directory,"%s",path);char *slash=strrchr(note_directory,'/');if(!slash)return;snprintf(note_name,sizeof note_name,"%s",slash+1);*slash=0;note_dirty=0;page=PAGE_NOTES;controls_dirty=1;
}
static void begin_dialog(int kind,const char *title,const char *initial){dialog_kind=kind;password_visible=0;dialog_return=page;snprintf(dialog_title,sizeof dialog_title,"%s",title);snprintf(dialog_text,sizeof dialog_text,"%s",initial?initial:"");page=PAGE_INPUT;keyboard_mode=0;keyboard_shift=0;controls_dirty=1;}
static char *keyboard_buffer(void){return page==PAGE_NOTES?note_text:dialog_text;}
static size_t keyboard_capacity(void){return page==PAGE_NOTES?sizeof note_text:sizeof dialog_text;}
static void keyboard_add(const char *value){char *buf=keyboard_buffer();size_t used=strlen(buf),extra=strlen(value);if(used+extra>=keyboard_capacity()){show_notice("LIMITE DE TEXTO ATINGIDO");return;}memcpy(buf+used,value,extra+1);if(page==PAGE_NOTES)note_dirty=1;controls_dirty=1;}
static void keyboard_delete(void){char *buf=keyboard_buffer();size_t n=strlen(buf);if(!n)return;n--;while(n&&((unsigned char)buf[n]&0xc0)==0x80)n--;buf[n]=0;if(page==PAGE_NOTES)note_dirty=1;controls_dirty=1;}
static void keyboard_submit(void){
 if(page==PAGE_INPUT&&dialog_kind>=10){if(next_dialog_submit(dialog_kind,dialog_text)==0)memset(dialog_text,0,sizeof dialog_text);return;}
 if(page==PAGE_NOTES){keyboard_add("\n");return;}
 if(dialog_kind==3){wifi_submit_password(dialog_text);memset(dialog_text,0,sizeof dialog_text);return;}
 if(!safe_name(dialog_text)){show_notice("USE UM NOME SEM BARRAS");return;}
 if(dialog_kind==1){snprintf(note_name,sizeof note_name,"%.127s",dialog_text);page=PAGE_NOTES;note_save();}
 else if(dialog_kind==2){char path[1024];snprintf(path,sizeof path,"%s/%s",note_directory,dialog_text);if(!document_path(note_directory)||mkdir(path,0700)<0){show_notice("FALHA AO CRIAR PASTA");return;}page=2;refresh_file_listing();controls_dirty=1;}
}
