#ifndef AIOS_SANDBOX_H
#define AIOS_SANDBOX_H
#include <sys/resource.h>
#ifdef __linux__
#include <sys/prctl.h>
#include <sys/syscall.h>
#include <sys/socket.h>
#include <linux/filter.h>
#include <linux/seccomp.h>
#include <linux/audit.h>
#include <stddef.h>
#include <grp.h>
#if defined(__aarch64__)
#define AIOS_AUDIT_ARCH AUDIT_ARCH_AARCH64
#elif defined(__x86_64__)
#define AIOS_AUDIT_ARCH AUDIT_ARCH_X86_64
#endif
#endif
static int aios_sandbox_enter(const char *empty_directory){
 struct rlimit memory={32*1024*1024,32*1024*1024},cpu={2,2},files={16,16},core={0,0};
 if(setrlimit(RLIMIT_AS,&memory)||setrlimit(RLIMIT_CPU,&cpu)||setrlimit(RLIMIT_NOFILE,&files)||setrlimit(RLIMIT_CORE,&core))return -1;
#if defined(__linux__) && defined(AIOS_AUDIT_ARCH)
 if(geteuid()==0){if(chroot(empty_directory)||chdir("/")||setgroups(0,NULL)||setgid(65534)||setuid(65534))return -1;}
 else if(chdir(empty_directory))return -1;
 #define AIOS_ALLOW(n) BPF_JUMP(BPF_JMP|BPF_JEQ|BPF_K,(n),0,1), BPF_STMT(BPF_RET|BPF_K,SECCOMP_RET_ALLOW)
 struct sock_filter filter[]={
  BPF_STMT(BPF_LD|BPF_W|BPF_ABS,offsetof(struct seccomp_data,arch)),
  BPF_JUMP(BPF_JMP|BPF_JEQ|BPF_K,AIOS_AUDIT_ARCH,1,0),BPF_STMT(BPF_RET|BPF_K,SECCOMP_RET_KILL_PROCESS),
  BPF_STMT(BPF_LD|BPF_W|BPF_ABS,offsetof(struct seccomp_data,nr)),
  AIOS_ALLOW(SYS_read),AIOS_ALLOW(SYS_write),AIOS_ALLOW(SYS_close),AIOS_ALLOW(SYS_exit),AIOS_ALLOW(SYS_exit_group),
  AIOS_ALLOW(SYS_clock_gettime),AIOS_ALLOW(SYS_rt_sigreturn),
  BPF_STMT(BPF_RET|BPF_K,SECCOMP_RET_ERRNO|(EPERM&SECCOMP_RET_DATA))
 };
 #undef AIOS_ALLOW
 struct sock_fprog program={.len=(unsigned short)(sizeof filter/sizeof filter[0]),.filter=filter};
 if(prctl(PR_SET_NO_NEW_PRIVS,1,0,0,0)||prctl(PR_SET_SECCOMP,SECCOMP_MODE_FILTER,&program))return -1;
 errno=0;if(syscall(SYS_openat,AT_FDCWD,"/",O_RDONLY,0)!=-1||errno!=EPERM)return -1;
 errno=0;if(syscall(SYS_socket,AF_INET,SOCK_STREAM,0)!=-1||errno!=EPERM)return -1;
 return 0;
#else
 (void)empty_directory;errno=ENOTSUP;return -1;
#endif
}
#endif
