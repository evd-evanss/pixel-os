#ifdef __linux__
#include <sys/syscall.h>
#endif
#include <limits.h>
#ifndef DOC_ROOT
#define DOC_ROOT "/persist/documents"
#endif
static int doc_unhex(const char *s,char *out,size_t size){size_t n=strlen(s);if(n%2||n/2>=size)return -1;for(size_t i=0;i<n/2;i++){char pair[]={s[i*2],s[i*2+1],0},*end;unsigned long v=strtoul(pair,&end,16);if(*end||v==0||v>255)return -1;out[i]=(char)v;}out[n/2]=0;return 0;}
static void doc_hex(const unsigned char *s,size_t n){for(size_t i=0;i<n;i++)printf("%02x",s[i]);}
static int doc_path(const char *hex,char *out,size_t size,int create){
 char relative[513];if(!strcmp(hex,"-"))relative[0]=0;else if(doc_unhex(hex,relative,sizeof relative))return -1;
 if(relative[0]=='/'||strstr(relative,"../")||!strcmp(relative,"..")||strstr(relative,"/..")||strchr(relative,'\n')||strchr(relative,'\r'))return -1;
 if(snprintf(out,size,"%s%s%s",DOC_ROOT,relative[0]?"/":"",relative)>=(int)size)return -1;
 char root[PATH_MAX],resolved[PATH_MAX];if(!realpath(DOC_ROOT,root))return -1;
 struct stat st;if(lstat(out,&st)==0&&S_ISLNK(st.st_mode))return -1;
 if(!realpath(out,resolved)){if(!create)return -1;char parent[1024];snprintf(parent,sizeof parent,"%s",out);char *slash=strrchr(parent,'/');if(!slash)return -1;*slash=0;if(!realpath(parent,resolved))return -1;}
 size_t n=strlen(root);return strncmp(root,resolved,n)||(resolved[n]&&resolved[n]!='/')?-1:0;
}
static int doc_command(char *line){
 if(strncmp(line,"doc",3))return 0;
 char operation[16],hexpath[1027],hex[2049];unsigned long long offset=0;unsigned count=0;char path[1024];
 if(sscanf(line,"%15s %1026s",operation,hexpath)!=2||doc_path(hexpath,path,sizeof path,(!strcmp(operation,"docput")||!strcmp(operation,"docnew")))){puts("DOC_ERROR caminho invalido");return 1;}
 if(!strcmp(operation,"docls")){DIR *d=opendir(path);if(!d){puts("DOC_ERROR pasta indisponivel");return 1;}struct dirent *e;while((e=readdir(d))){if(e->d_name[0]=='.')continue;char full[2048];snprintf(full,sizeof full,"%s/%s",path,e->d_name);struct stat st;if(lstat(full,&st)||(!S_ISDIR(st.st_mode)&&!S_ISREG(st.st_mode)))continue;printf("DOC_ENTRY %c %llu ",S_ISDIR(st.st_mode)?'D':'F',(unsigned long long)st.st_size);doc_hex((unsigned char *)e->d_name,strlen(e->d_name));puts("");}closedir(d);puts("DOC_END");return 1;}
 if(!strcmp(operation,"docget")){if(sscanf(line,"%15s %1026s %llu %u",operation,hexpath,&offset,&count)!=4||count>1024){puts("DOC_ERROR argumentos");return 1;}int fd=open(path,O_RDONLY|O_NOFOLLOW|O_CLOEXEC);struct stat st;unsigned char data[1024];ssize_t n=-1;if(fd>=0&&!fstat(fd,&st)&&S_ISREG(st.st_mode)&&offset<=(unsigned long long)st.st_size)n=pread(fd,data,count,(off_t)offset);if(fd>=0)close(fd);if(n<0){puts("DOC_ERROR leitura");return 1;}printf("DOC_DATA %llu %llu ",offset,(unsigned long long)st.st_size);doc_hex(data,(size_t)n);puts("");return 1;}
 if(!strcmp(operation,"docput")){if(sscanf(line,"%15s %1026s %llu %2048s",operation,hexpath,&offset,hex)!=4||strlen(hex)%2||offset+strlen(hex)/2>512*1024*1024ULL){puts("DOC_ERROR argumentos");return 1;}size_t n=strlen(hex)/2;unsigned char data[1024];for(size_t i=0;i<n;i++){char pair[]={hex[i*2],hex[i*2+1],0},*end;unsigned long v=strtoul(pair,&end,16);if(*end||v>255){puts("DOC_ERROR dados");return 1;}data[i]=(unsigned char)v;}
 int flags=O_WRONLY|O_CREAT|O_NOFOLLOW|O_CLOEXEC;if(!offset)flags|=O_TRUNC;int fd=open(path,flags,0600);struct stat st;int ok=fd>=0&&!fstat(fd,&st)&&S_ISREG(st.st_mode)&&pwrite(fd,data,n,(off_t)offset)==(ssize_t)n;if(fd>=0)close(fd);if(ok)printf("DOC_PUT %llu %zu\n",offset,n);else puts("DOC_ERROR gravacao");return 1;}
 if(!strcmp(operation,"docnew")){int fd=open(path,O_WRONLY|O_CREAT|O_EXCL|O_NOFOLLOW|O_CLOEXEC,0600);if(fd<0)puts("DOC_ERROR arquivo existente");else{fsync(fd);close(fd);puts("DOC_DONE");}return 1;}
 if(!strcmp(operation,"doccommit")){char target_hex[1027],dest[1024];unsigned replace=0;if(sscanf(line,"%15s %1026s %1026s %u",operation,hexpath,target_hex,&replace)!=4||replace>1||doc_path(target_hex,dest,sizeof dest,1)){puts("DOC_ERROR destino");return 1;}const char *base=strrchr(path,'/');struct stat src,dst;if(!base||strncmp(base+1,".flip-usb-",10)||lstat(path,&src)||!S_ISREG(src.st_mode)){puts("DOC_ERROR origem");return 1;}if(!lstat(dest,&dst)&&(!replace||!S_ISREG(dst.st_mode))){puts("DOC_ERROR destino existente");return 1;}
 int result;
#ifdef __linux__
 result=replace?rename(path,dest):(int)syscall(SYS_renameat2,AT_FDCWD,path,AT_FDCWD,dest,1);
#else
 result=rename(path,dest);
#endif
 if(result){puts("DOC_ERROR conclusao");return 1;}char parent[1024];snprintf(parent,sizeof parent,"%s",dest);char *slash=strrchr(parent,'/');if(slash){*slash=0;int fd=open(parent,O_RDONLY|O_DIRECTORY);if(fd>=0){fsync(fd);close(fd);}}puts("DOC_COMMITTED");return 1;}
 if(!strcmp(operation,"docdone")){int fd=open(path,O_RDONLY|O_NOFOLLOW|O_CLOEXEC);if(fd>=0){int ok=fsync(fd);close(fd);puts(ok?"DOC_ERROR sincronizacao":"DOC_DONE");}else puts("DOC_ERROR arquivo");return 1;}
 puts("DOC_ERROR comando");return 1;
}
