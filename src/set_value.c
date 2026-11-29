#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
int main(int argc,char **argv){if(argc!=3)return 2;int fd=open(argv[1],O_WRONLY);if(fd<0){perror(argv[1]);return 1;}int n=(int)strlen(argv[2]);if(write(fd,argv[2],n)!=n){perror("write");close(fd);return 1;}close(fd);printf("WRITE_OK %s\n",argv[1]);return 0;}
