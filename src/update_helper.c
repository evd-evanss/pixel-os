#define _GNU_SOURCE
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <dirent.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#ifndef UPDATE_TEST_HOST
#include <sys/sysmacros.h>
#endif
#include <sys/ioctl.h>
#include <sys/file.h>
#ifndef UPDATE_TEST_HOST
#include <linux/fs.h>
#else
#define BLKGETSIZE64 0
#endif
typedef struct evp_md_ctx_st EVP_MD_CTX;typedef struct evp_md_st EVP_MD;typedef struct evp_pkey_st EVP_PKEY;
extern EVP_MD_CTX *EVP_MD_CTX_new(void);extern void EVP_MD_CTX_free(EVP_MD_CTX *);extern const EVP_MD *EVP_sha256(void);extern int EVP_DigestInit_ex(EVP_MD_CTX *,const EVP_MD *,void *);extern int EVP_DigestUpdate(EVP_MD_CTX *,const void *,size_t);extern int EVP_DigestFinal_ex(EVP_MD_CTX *,unsigned char *,unsigned int *);
extern EVP_PKEY *EVP_PKEY_new_raw_public_key_ex(void *,const char *,const char *,const unsigned char *,size_t);extern void EVP_PKEY_free(EVP_PKEY *);extern int EVP_DigestVerifyInit(EVP_MD_CTX *,void *,const EVP_MD *,void *,EVP_PKEY *);extern int EVP_DigestVerify(EVP_MD_CTX *,const unsigned char *,size_t,const unsigned char *,size_t);
#define SIZE 100663296ULL
#ifndef BASE
#define BASE "/persist/documents/Atualizacoes/"
#endif
#ifndef UPDATE_WORK
#define UPDATE_WORK "/persist/updates/"
#endif
#ifndef UPDATE_PUBLIC
#define UPDATE_PUBLIC "/lab/update-public.key"
#endif
#ifndef UPDATE_STATE
#define UPDATE_STATE "/tmp/update.state"
#endif
static void state(const char *s){FILE *f=fopen(UPDATE_STATE ".tmp","w");if(f){fputs(s,f);fclose(f);rename(UPDATE_STATE ".tmp",UPDATE_STATE);}}
static int read_file(const char *path,void *data,size_t n){int fd=open(path,O_RDONLY|O_CLOEXEC|O_NOFOLLOW);if(fd<0)return -1;struct stat st;if(fstat(fd,&st)||!S_ISREG(st.st_mode)||st.st_size!=(off_t)n){close(fd);return -1;}size_t at=0;while(at<n){ssize_t r=read(fd,(char *)data+at,n-at);if(r<=0){close(fd);return -1;}at+=(size_t)r;}close(fd);return 0;}
static int digest_fd(int fd,unsigned char out[32]){EVP_MD_CTX *ctx=EVP_MD_CTX_new();if(!ctx)return -1;int ok=EVP_DigestInit_ex(ctx,EVP_sha256(),NULL);unsigned char data[65536];for(uint64_t off=0;ok&&off<SIZE;off+=sizeof data){size_t count=SIZE-off<sizeof data?(size_t)(SIZE-off):sizeof data;ssize_t n=pread(fd,data,count,(off_t)off);if(n!=(ssize_t)count||!EVP_DigestUpdate(ctx,data,count))ok=0;}unsigned n=0;if(ok)ok=EVP_DigestFinal_ex(ctx,out,&n)&&n==32;EVP_MD_CTX_free(ctx);return ok?0:-1;}
static int copy_fd(int in,int out,const char *label){unsigned char buf[65536];for(uint64_t off=0;off<SIZE;off+=sizeof buf){size_t n=SIZE-off<sizeof buf?(size_t)(SIZE-off):sizeof buf;if(pread(in,buf,n,(off_t)off)!=(ssize_t)n)return -1;size_t at=0;while(at<n){ssize_t w=pwrite(out,buf+at,n-at,(off_t)(off+at));if(w<=0)return -1;at+=(size_t)w;}if(off%(4*1024*1024)==0){char status[100];snprintf(status,sizeof status,"%s %llu%%",label,(unsigned long long)(off*100/SIZE));state(status);}}return fsync(out);}
static int recovery_node(void){
#ifdef UPDATE_TEST_HOST
 return -1;
#else
DIR *d=opendir("/sys/class/block");if(!d)return -1;struct dirent *e;int result=-1;while((e=readdir(d))){char p[512],line[256];snprintf(p,sizeof p,"/sys/class/block/%s/uevent",e->d_name);FILE *f=fopen(p,"r");if(!f)continue;int match=0;while(fgets(line,sizeof line,f))if(!strcmp(line,"PARTNAME=RECOVERY\n"))match=1;fclose(f);if(!match)continue;
 unsigned a,b;unsigned long long sectors=0;snprintf(p,sizeof p,"/sys/class/block/%s/size",e->d_name);f=fopen(p,"r");if(f){fscanf(f,"%llu",&sectors);fclose(f);}if(sectors*512!=SIZE)break;
 snprintf(p,sizeof p,"/sys/class/block/%s/dev",e->d_name);f=fopen(p,"r");if(f&&fscanf(f,"%u:%u",&a,&b)==2){unlink("/dev/block/flip-update-recovery");if(!mknod("/dev/block/flip-update-recovery",S_IFBLK|0600,makedev(a,b)))result=0;}if(f)fclose(f);break;}closedir(d);return result;
#endif
}
int main(int argc,char **argv){int install=argc==2&&!strcmp(argv[1],"--install");state("VERIFICANDO PACOTE");mkdir(UPDATE_WORK,0700);int lock=open(UPDATE_WORK "lock",O_WRONLY|O_CREAT|O_CLOEXEC|O_NOFOLLOW,0600);if(lock<0||flock(lock,LOCK_EX|LOCK_NB)){state("OUTRA ATUALIZACAO EM ANDAMENTO");return 1;}
 unsigned char meta[112],sig[64],pub[32];if(read_file(BASE "sistema.meta",meta,sizeof meta)||read_file(BASE "sistema.sig",sig,sizeof sig)||read_file(UPDATE_PUBLIC,pub,sizeof pub)){state("PACOTE INCOMPLETO: IMG, META E SIG");return 1;}
 uint64_t size=0;memcpy(&size,meta+8,8);if(memcmp(meta,"FLIPUPD1",8)||size!=SIZE||meta[111]!=0){state("FORMATO DE PACOTE INVALIDO");return 1;}
 EVP_PKEY *key=EVP_PKEY_new_raw_public_key_ex(NULL,"ED25519",NULL,pub,32);EVP_MD_CTX *verify=EVP_MD_CTX_new();int valid=key&&verify&&EVP_DigestVerifyInit(verify,NULL,NULL,NULL,key)==1&&EVP_DigestVerify(verify,sig,sizeof sig,meta,sizeof meta)==1;if(verify)EVP_MD_CTX_free(verify);if(key)EVP_PKEY_free(key);if(!valid){state("ASSINATURA DO PACOTE INVALIDA");return 1;}
 int image=open(BASE "sistema.img",O_RDONLY|O_NOFOLLOW|O_CLOEXEC);struct stat st;unsigned char header[8],footer[4],hash[32];if(image<0||fstat(image,&st)||!S_ISREG(st.st_mode)||st.st_size!=SIZE||pread(image,header,8,0)!=8||memcmp(header,"ANDROID!",8)||pread(image,footer,4,SIZE-64)!=4||memcmp(footer,"AVBf",4)||digest_fd(image,hash)||memcmp(hash,meta+16,32)){state("IMAGEM INVALIDA OU CORROMPIDA");if(image>=0)close(image);return 1;}
 FILE *info=fopen("/tmp/update.version","w");if(info){fwrite(meta+48,1,strnlen((char *)meta+48,64),info);fclose(info);}
 if(!install){state("PACOTE VALIDADO - PRONTO PARA INSTALAR");close(image);return 0;}
 struct statvfs fs;if(statvfs(UPDATE_WORK,&fs)||fs.f_bavail*(uint64_t)fs.f_frsize<SIZE+8*1024*1024){state("ESPACO INSUFICIENTE PARA COPIA DE SEGURANCA");return 1;}
 if(recovery_node()){state("PARTICAO RECOVERY NAO IDENTIFICADA");return 1;}int block=open("/dev/block/flip-update-recovery",O_RDWR|O_CLOEXEC);unsigned long long blocksize=0;if(block<0||ioctl(block,BLKGETSIZE64,&blocksize)||blocksize!=SIZE){state("PARTICAO RECOVERY INVALIDA");return 1;}
 int backup=open(UPDATE_WORK "rollback.tmp",O_RDWR|O_CREAT|O_TRUNC|O_NOFOLLOW|O_CLOEXEC,0600);unsigned char before[32],backhash[32];if(backup<0||digest_fd(block,before)||copy_fd(block,backup,"SALVANDO VERSAO ANTERIOR")||digest_fd(backup,backhash)||memcmp(before,backhash,32)||rename(UPDATE_WORK "rollback.tmp",UPDATE_WORK "rollback.img")){state("FALHA NA COPIA - RECOVERY NAO ALTERADA");return 1;}sync();
 int failed=copy_fd(image,block,"INSTALANDO SISTEMA")||digest_fd(block,hash)||memcmp(hash,meta+16,32);close(image);
 if(failed){int restored=copy_fd(backup,block,"RESTAURANDO VERSAO ANTERIOR")==0&&digest_fd(block,hash)==0&&!memcmp(hash,before,32);close(backup);close(block);sync();state(restored?"FALHA - VERSAO ANTERIOR RESTAURADA":"FALHA DE GRAVACAO - USE DOWNLOAD MODE");return 2;}
 close(backup);close(block);sync();state("INSTALACAO VERIFICADA - REINICIE O SISTEMA");return 0;}
