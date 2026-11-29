#define _GNU_SOURCE
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <sys/sysmacros.h>
#include <sys/mount.h>
#include <sys/ioctl.h>
#include <linux/loop.h>
static uint32_t le32(const void *p){uint32_t n;memcpy(&n,p,4);return n;}
static uint64_t le64(const void *p){uint64_t n;memcpy(&n,p,8);return n;}
static int node(const char *name,const char *dest,int block){char path[128];snprintf(path,sizeof path,"/sys/class/%s/%s/dev",block?"block":"misc",name);FILE *f=fopen(path,"r");unsigned a,b;if(!f||fscanf(f,"%u:%u",&a,&b)!=2){if(f)fclose(f);return -1;}fclose(f);return mknod(dest,(block?S_IFBLK:S_IFCHR)|0600,makedev(a,b))<0&&errno!=EEXIST?-1:0;}
static int loop_vendor(void){
 int fd=open("/dev/block/super",O_RDONLY|O_CLOEXEC);if(fd<0)return -1;
 unsigned char meta[65536];if(pread(fd,meta,sizeof meta,12288)!=(ssize_t)sizeof meta||le32(meta)!=0x414c5030){close(fd);return -1;}
 uint32_t hs=le32(meta+8),ts=le32(meta+44),po=le32(meta+80),pn=le32(meta+84),ps=le32(meta+88),eo=le32(meta+92),en=le32(meta+96),es=le32(meta+100);
 if(hs<128||hs>256||ts>sizeof meta-hs||ps<52||es<24||pn>64||en>256||po>ts||eo>ts||(uint64_t)po+pn*ps>ts||(uint64_t)eo+en*es>ts){close(fd);return -1;}
 uint64_t start=0,size=0;
 for(uint32_t i=0;i<pn;i++){unsigned char *p=meta+hs+po+i*ps;if(!strncmp((char*)p,"vendor",36)){
  uint32_t first=le32(p+40),count=le32(p+44);if(count!=1||first>=en){close(fd);return -1;}unsigned char *e=meta+hs+eo+first*es;
  if(le32(e+8)!=0||le32(e+20)!=0){close(fd);return -1;}start=le64(e+12)*512;size=le64(e)*512;
 }}
 if(!start||size<1048576||size>8589934592ULL){close(fd);return -1;}
 printf("Vendor runtime offset=%llu bytes=%llu\n",(unsigned long long)start,(unsigned long long)size);
 node("loop-control","/dev/loop-control",0);int control=open("/dev/loop-control",O_RDWR|O_CLOEXEC);if(control<0){close(fd);return -1;}
 int number=ioctl(control,LOOP_CTL_GET_FREE);close(control);if(number<0||number>127){close(fd);return -1;}
 char path[64];snprintf(path,sizeof path,"/dev/loop%d",number);mknod(path,S_IFBLK|0600,makedev(7,number));int loop=open(path,O_RDONLY|O_CLOEXEC);
 if(loop<0){close(fd);return -1;}if(ioctl(loop,LOOP_SET_FD,fd)<0){perror("LOOP_SET_FD");close(loop);close(fd);return -1;}
 struct loop_info64 info={.lo_offset=start,.lo_sizelimit=size,.lo_flags=LO_FLAGS_READ_ONLY|LO_FLAGS_AUTOCLEAR};
 if(ioctl(loop,LOOP_SET_STATUS64,&info)<0){perror("LOOP_SET_STATUS64");close(loop);close(fd);return -1;}
 int result=mount(path,"/vendor","ext4",MS_RDONLY|MS_NODEV|MS_NOSUID,"noload");if(result<0)perror("vendor mount");close(loop);close(fd);return result;
}
int main(int argc,char **argv){setvbuf(stdout,NULL,_IONBF,0);int writable=argc>1&&!strcmp(argv[1],"--persist");mkdir("/dev/block",0755);mkdir("/vendor",0755);mkdir("/cache",0755);mkdir("/persist",0700);
 node("sda26","/dev/block/super",1);node("sda29","/dev/block/cache",1);node("sda23","/dev/block/firmware",1);
 if(loop_vendor()==0)puts("VENDOR_READONLY_OK");
 mkdir("/vendor/firmware_mnt",0755);
 if(mount("/dev/block/firmware","/vendor/firmware_mnt","vfat",MS_RDONLY|MS_NODEV|MS_NOSUID,"utf8")<0)perror("firmware mount");else puts("MODEM_FIRMWARE_READONLY_OK");
 int fd=open("/dev/block/cache",O_RDONLY|O_CLOEXEC);unsigned char sb[2]={0};if(fd>=0){pread(fd,sb,2,1080);close(fd);}printf("Cache magic=%02x%02x\n",sb[0],sb[1]);
 if(sb[0]!=0x53||sb[1]!=0xef){puts("CACHE_FILESYSTEM_UNSUPPORTED_NO_FORMAT");return 0;}
 if(writable){umount("/cache");if(mount("/dev/block/cache","/cache","ext4",MS_NOSUID|MS_NODEV|MS_NOATIME,NULL)<0){perror("cache rw");return 1;}mkdir("/cache/flipos",0700);if(mount("/cache/flipos","/persist",NULL,MS_BIND,NULL)<0){perror("persist bind");return 1;}mkdir("/persist/documents",0700);puts("PERSIST_READY");}
 else if(mount("/dev/block/cache","/cache","ext4",MS_RDONLY|MS_NOSUID|MS_NODEV,"noload")<0)perror("cache ro");else puts("CACHE_READONLY_OK");
 struct statvfs stat;if(statvfs(writable?"/persist":"/cache",&stat)==0)printf("Storage free=%llu total=%llu\n",(unsigned long long)stat.f_bavail*stat.f_frsize,(unsigned long long)stat.f_blocks*stat.f_frsize);
 return 0;
}
