#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <string.h>
#include <dirent.h>
#include <sys/syscall.h>
#include <sys/stat.h>
static char seen[128][128];static int seen_count=0;
static int load(const char *name,int depth){
 if(depth>24)return -1;const char *base=strrchr(name,'/');base=base?base+1:name;
 for(int i=0;i<seen_count;i++)if(!strcmp(seen[i],base))return 0;
 if(seen_count>=128)return -1;snprintf(seen[seen_count++],128,"%s",base);
 char path[512];snprintf(path,sizeof path,"/vendor/lib/modules/%s",base);if(!strstr(base,".ko"))strcat(path,".ko");
 FILE *dep=fopen("/vendor/lib/modules/modules.dep","r");char line[8192];
 if(dep){while(fgets(line,sizeof line,dep)){char *colon=strchr(line,':');if(!colon)continue;*colon=0;if(strcmp(line,path))continue;char *save;for(char *p=strtok_r(colon+1," \t\r\n",&save);p;p=strtok_r(NULL," \t\r\n",&save)){if(load(p,depth+1)<0){fclose(dep);return -1;}}break;}fclose(dep);}
 printf("LOAD %s\n",path);int fd=open(path,O_RDONLY|O_CLOEXEC);if(fd<0){perror(path);return -1;}
 int result=(int)syscall(SYS_finit_module,fd,"",0),saved=errno;close(fd);errno=saved;
 if(result<0&&errno!=EEXIST){perror(path);return -1;}return 0;
}
static void link_firmware(const char *source){DIR *d=opendir(source);struct dirent *e;if(!d)return;mkdir("/lib/firmware",0755);while((e=readdir(d))){if(e->d_name[0]=='.')continue;char from[1024],to[1024];snprintf(from,sizeof from,"%s/%s",source,e->d_name);snprintf(to,sizeof to,"/lib/firmware/%s",e->d_name);symlink(from,to);}closedir(d);}
int main(int argc,char **argv){setvbuf(stdout,NULL,_IONBF,0);link_firmware("/vendor/firmware");link_firmware("/vendor/firmware_mnt/image");int result=0;for(int i=1;i<argc;i++)if(load(argv[i],0)<0)result=1;printf("DRIVER_RESULT=%d\n",result);return result;}
