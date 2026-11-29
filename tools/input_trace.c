/* New diagnostic for this tutorial, not a claim of the original probe bytes.
 * Reads one evdev stream for 15 seconds without EVIOCGRAB or device writes. */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <poll.h>
#include <time.h>
#include <sys/ioctl.h>
#include <linux/input.h>
static long long millis(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return (long long)t.tv_sec*1000+t.tv_nsec/1000000;}
int main(int argc,char **argv){
 if(argc!=2){fprintf(stderr,"usage: input-trace /dev/input/eventN\n");return 1;}
 int fd=open(argv[1],O_RDONLY|O_NONBLOCK);if(fd<0){perror("open");return 1;}
 setvbuf(stdout,NULL,_IONBF,0);char name[128]={0};
 if(ioctl(fd,EVIOCGNAME(sizeof name),name)>=0)printf("device=%s\n",name);
 struct input_absinfo axis;
 if(ioctl(fd,EVIOCGABS(ABS_MT_POSITION_X),&axis)==0)printf("X min=%d max=%d\n",axis.minimum,axis.maximum);
 if(ioctl(fd,EVIOCGABS(ABS_MT_POSITION_Y),&axis)==0)printf("Y min=%d max=%d\n",axis.minimum,axis.maximum);
 struct pollfd p={.fd=fd,.events=POLLIN};long long end=millis()+15000;
 while(millis()<end){int result=poll(&p,1,100);if(result<0){perror("poll");close(fd);return 1;}if(p.revents&(POLLHUP|POLLERR|POLLNVAL))break;
  struct input_event e;while(read(fd,&e,sizeof e)==sizeof e)printf("type=%u code=%u value=%d\n",e.type,e.code,e.value);
 }
 close(fd);return 0;
}
