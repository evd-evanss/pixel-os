#define _GNU_SOURCE
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/mount.h>
#include <sys/reboot.h>
#include <sys/utsname.h>
#include <sys/stat.h>
#include <sys/sysinfo.h>
#include <errno.h>
#include <dirent.h>
#include <stdlib.h>
#include <fcntl.h>
#include <sys/wait.h>
#include <sys/klog.h>
#include <sys/syscall.h>
#include <linux/reboot.h>
#include <termios.h>

#include "usb_documents.h"

/* PID 1: primeiro programa iniciado pelo kernel. Sem Android ou systemd. */
int main(void) {
    setvbuf(stdout, NULL, _IONBF, 0);
    mkdir("/proc", 0755); mkdir("/sys", 0755); mkdir("/dev", 0755);
    if (mount("devtmpfs", "/dev", "devtmpfs", 0, NULL) < 0)
        fprintf(stderr, "devtmpfs: %s\n", strerror(errno));
    if (mount("proc", "/proc", "proc", 0, NULL) < 0)
        fprintf(stderr, "proc: %s\n", strerror(errno));
    if (mount("sysfs", "/sys", "sysfs", 0, NULL) < 0)
        fprintf(stderr, "sysfs: %s\n", strerror(errno));
    printf("\nPixel OS — Linux ARM64 experimental\n");
    printf("INIT_OK pid=%ld\n", (long)getpid());
    printf("Digite ajuda para conhecer os comandos.\n");
    char line[4096];
    for (;;) {
        while(waitpid(-1,NULL,WNOHANG)>0){}
        printf("flip> ");
        if (!fgets(line, sizeof line, stdin)) {
            clearerr(stdin);sleep(1);
            /* Um cabo reconectado deixa o descritor antigo em hangup. Reabrir a porta. */
            int fresh=open("/dev/ttyGS0",O_RDWR|O_NOCTTY|O_NONBLOCK);
            if(fresh>=0){struct termios tty;if(tcgetattr(fresh,&tty)==0){tty.c_lflag|=ICANON|ECHO;tty.c_oflag|=OPOST|ONLCR;tcsetattr(fresh,TCSANOW,&tty);}int flags=fcntl(fresh,F_GETFL);if(flags>=0)fcntl(fresh,F_SETFL,flags&~O_NONBLOCK);for(int i=0;i<3;i++)dup2(fresh,i);if(fresh>2)close(fresh);clearerr(stdin);clearerr(stdout);clearerr(stderr);}
            continue;
        }
        line[strcspn(line, "\r\n")] = 0;
        if(doc_command(line))continue;
        if (!strcmp(line, "ajuda"))
            puts("ajuda | info | tempo | ls CAMINHO | cat ARQUIVO | dmesg | run PROGRAMA | puthex ARQUIVO OFFSET HEX | download | desligar\nEste terminal e um programa C simples, nao um shell completo.");
        else if (!strncmp(line,"ls ",3)) {
            DIR *d=opendir(line+3);struct dirent *e;
            if(!d)perror("ls");else{while((e=readdir(d)))puts(e->d_name);closedir(d);}
        } else if (!strncmp(line,"cat ",4)) {
            FILE *f=fopen(line+4,"r");char data[1024];size_t n,total=0;
            if(!f)perror("cat");else{while(total<32768&&(n=fread(data,1,sizeof data,f))){fwrite(data,1,n,stdout);total+=n;}fclose(f);puts("");}
        } else if (!strcmp(line,"dmesg")) {
            char *data=malloc(262144);int n=data?klogctl(3,data,262143):-1;
            if(n>0){data[n]=0;puts(data+(n>16000?n-16000:0));}else perror("dmesg");free(data);
        } else if (!strncmp(line,"run ",4)) {
            char *argv[16];int n=0;char *save=NULL;
            for(char *p=strtok_r(line+4," ",&save);p&&n<15;p=strtok_r(NULL," ",&save))argv[n++]=p;
            argv[n]=NULL;
            pid_t pid=n?fork():-1;
            if(pid==0){int null=open("/dev/null",O_RDONLY);if(null>=0){dup2(null,0);if(null>2)close(null);}int fd=open("/tmp/run.log",O_CREAT|O_WRONLY|O_TRUNC,0600);if(fd>=0){dup2(fd,1);dup2(fd,2);if(fd>2)close(fd);}execv(argv[0],argv);perror("exec");_exit(1);}
            printf("PID %ld\n",(long)pid);
        } else if (!strncmp(line,"puthex ",7)) {
            char path[256],hex[3073];unsigned long off;
            if(sscanf(line+7,"%255s %lu %3072s",path,&off,hex)==3&&
               (!strncmp(path,"/tmp/",5)||!strncmp(path,"/lab/",5))&&!strstr(path,"..")&&strlen(hex)%2==0){
                int fd=open(path,O_CREAT|O_WRONLY,0755);size_t n=strlen(hex)/2;unsigned char data[1536];int ok=1;
                for(size_t i=0;i<n;i++){char pair[]={hex[i*2],hex[i*2+1],0};char *end;unsigned long v=strtoul(pair,&end,16);if(*end||v>255){ok=0;break;}data[i]=v;}
                if(fd>=0&&ok&&pwrite(fd,data,n,(off_t)off)==(ssize_t)n)printf("PUT_OK %lu %zu\n",off,n);else perror("puthex");
                if(fd>=0)close(fd);
            }else puts("puthex: argumentos invalidos");
        } else if (!strcmp(line,"download")) {
            puts("Reiniciando no modo Download...");sync();syscall(SYS_reboot,LINUX_REBOOT_MAGIC1,LINUX_REBOOT_MAGIC2,LINUX_REBOOT_CMD_RESTART2,"download");perror("reboot download");
        } else if (!strcmp(line, "info")) {
            struct utsname u;
            if (uname(&u) == 0) printf("%s %s %s; PID %ld\n", u.sysname, u.release, u.machine, (long)getpid());
        } else if (!strcmp(line, "tempo")) {
            struct sysinfo s;
            if (sysinfo(&s) == 0) printf("Ligado ha %ld segundos\n", s.uptime);
        } else if (!strcmp(line, "desligar")) {
            puts("Desligando o sistema..."); sync();
            if (reboot(RB_POWER_OFF) < 0) perror("reboot");
        } else if (*line) puts("Comando desconhecido. Digite ajuda.");
    }
}
