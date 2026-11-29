#define _GNU_SOURCE
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/timerfd.h>
static long long ms(clockid_t id){struct timespec t;clock_gettime(id,&t);return (long long)t.tv_sec*1000+t.tv_nsec/1000000;}
static int write_value(const char *p,const char *v){int fd=open(p,O_WRONLY|O_CLOEXEC);if(fd<0)return -1;size_t n=strlen(v);int result=write(fd,v,n)==(ssize_t)n?0:-1;int saved=errno;close(fd);errno=saved;return result;}
int main(int argc,char **argv){setvbuf(stdout,NULL,_IONBF,0);int test=argc>1&&!strcmp(argv[1],"--test");
 int timer=timerfd_create(CLOCK_BOOTTIME_ALARM,TFD_CLOEXEC);if(timer<0){perror("alarm clock");return 1;}struct itimerspec alarm={.it_value={.tv_sec=8}};
 if(timerfd_settime(timer,0,&alarm,NULL)<0){perror("alarm arm");close(timer);return 1;}
 puts("RTC_ALARM_ARMED fallback=8s");
 const char *wake[]={"/sys/class/input/event0/device/../../power/wakeup","/sys/class/input/event4/device/../../power/wakeup"};
 for(unsigned i=0;i<2;i++)if(write_value(wake[i],"enabled")==0)printf("WAKEUP_ENABLED %s\n",wake[i]);
 if(!test){struct itimerspec off={0};timerfd_settime(timer,0,&off,NULL);close(timer);puts("CHECK_ONLY_OK");return 0;}
 fflush(stdout);sync();long long b=ms(CLOCK_BOOTTIME),m=ms(CLOCK_MONOTONIC);
 int detached=write_value("/config/usb_gadget/flip/UDC","\n")==0;
 usleep(200000);int result=write_value("/sys/power/state","freeze");int saved=errno;
 long long elapsed=ms(CLOCK_BOOTTIME)-b,sleep_time=elapsed-(ms(CLOCK_MONOTONIC)-m);
 if(detached){usleep(200000);if(write_value("/config/usb_gadget/flip/UDC","a600000.dwc3")<0)perror("USB rebind");}
 struct itimerspec off={0};timerfd_settime(timer,0,&off,NULL);close(timer);
 printf("SUSPEND_WRITE=%d errno=%d elapsed_ms=%lld slept_ms=%lld USB_REBOUND=%d\n",result,result<0?saved:0,elapsed,sleep_time,detached);
 puts(result==0&&sleep_time>1000?"SUSPEND_VERIFIED":"SUSPEND_NOT_VERIFIED");return result==0&&sleep_time>1000?0:1;
}
