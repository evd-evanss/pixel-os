#include <sys/wait.h>
#define PAGE_FONTS 12
#define FONT_ATLAS_SIZE (4+191+191*48*60)
static unsigned char *custom_font=NULL;
static char font_names[24][128],font_directory[512],font_pending[128]="";
static int font_count=0,font_offset=0;
static pid_t font_job=-1;
static void font_refresh(void){
 font_count=0;snprintf(font_directory,sizeof font_directory,"%s/Fontes",documents_root);mkdir(font_directory,0700);
 DIR *d=opendir(font_directory);if(!d)return;struct dirent *e;
 while(font_count<24&&(e=readdir(d))){const char *ext=strrchr(e->d_name,'.');if(!ext||(strcasecmp(ext,".ttf")&&strcasecmp(ext,".otf"))||!safe_name(e->d_name))continue;
 char path[1024];snprintf(path,sizeof path,"%s/%s",font_directory,e->d_name);struct stat st;if(lstat(path,&st)||!S_ISREG(st.st_mode))continue;snprintf(font_names[font_count++],128,"%.127s",e->d_name);
 }closedir(d);for(int i=0;i<font_count;i++)for(int j=i+1;j<font_count;j++)if(strcmp(font_names[i],font_names[j])>0){char tmp[128];memcpy(tmp,font_names[i],128);memcpy(font_names[i],font_names[j],128);memcpy(font_names[j],tmp,128);}font_offset=clamp_int(font_offset,0,font_count>4?font_count-4:0);
}
static int font_read_atlas(const char *path,unsigned char **out){
 int fd=open(path,O_RDONLY|O_NOFOLLOW|O_CLOEXEC);struct stat st;if(fd<0)return -1;
 if(fstat(fd,&st)||!S_ISREG(st.st_mode)||st.st_size!=FONT_ATLAS_SIZE){close(fd);return -1;}
 unsigned char *buf=malloc(FONT_ATLAS_SIZE);if(!buf){close(fd);return -1;}size_t done=0;
 while(done<FONT_ATLAS_SIZE){ssize_t n=read(fd,buf+done,FONT_ATLAS_SIZE-done);if(n<=0){close(fd);free(buf);return -1;}done+=(size_t)n;}close(fd);
 if(memcmp(buf,"FPF1",4)){free(buf);return -1;}for(int i=0;i<191;i++)if(buf[4+i]<1||buf[4+i]>47){free(buf);return -1;}*out=buf;return 0;
}
static void font_init(void){font_refresh();if(font_mode==2&&font_read_atlas("/persist/custom-font.bin",&custom_font)<0)font_mode=0;}
static void font_apply_builtin(int mode){font_mode=mode;prefs_changed();save_preferences();show_notice(mode?"FONTE SUAVE APLICADA":"FONTE PIXELADA APLICADA");controls_dirty=1;}
static void font_apply_custom(int index){
 if(font_job>0){show_notice("AGUARDE A FONTE");return;}if(index<0||index>=font_count)return;
 char path[1024];snprintf(path,sizeof path,"%s/%s",font_directory,font_names[index]);snprintf(font_pending,sizeof font_pending,"%s",font_names[index]);
#ifndef LAB_PREVIEW
 unlink("/tmp/custom-font.bin");pid_t child=fork();if(child<0){show_notice("FALHA AO CARREGAR FONTE");return;}
 if(child==0){int log=open("/tmp/font-raster.log",O_WRONLY|O_CREAT|O_TRUNC,0600);if(log>=0){dup2(log,1);dup2(log,2);if(log>2)close(log);}execl("/lab/font-raster","/lab/font-raster",path,"/tmp/custom-font.bin",(char*)NULL);_exit(127);}font_job=child;show_notice("CARREGANDO FONTE...");
#else
 (void)path;show_notice("PREVIA DA IMPORTACAO");
#endif
}
static void font_tick(void){
#ifndef LAB_PREVIEW
 if(font_job<=0)return;int status=0;pid_t ended=waitpid(font_job,&status,WNOHANG);if(ended<=0)return;font_job=-1;unsigned char *next=NULL;
 if(!WIFEXITED(status)||WEXITSTATUS(status)||font_read_atlas("/tmp/custom-font.bin",&next)<0){show_notice("FONTE INVALIDA OU INCOMPATIVEL");controls_dirty=1;return;}
 if(storage_available&&atomic_save("/persist/custom-font.bin",next,FONT_ATLAS_SIZE)<0){free(next);show_notice("FALHA AO SALVAR A FONTE");controls_dirty=1;return;}
 free(custom_font);custom_font=next;font_mode=2;prefs_changed();save_preferences();show_notice("FONTE IMPORTADA APLICADA");controls_dirty=1;
#endif
}
