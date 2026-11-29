#include <glob.h>
#include <sys/syscall.h>
#include <sys/wait.h>

static void create_class_nodes(const char *pattern,const char *directory){
    glob_t paths={0};mkdir(directory,0755);
    if(glob(pattern,0,NULL,&paths)==0)for(size_t i=0;i<paths.gl_pathc;i++){
        char path[512];snprintf(path,sizeof path,"%s/dev",paths.gl_pathv[i]);
        FILE *f=fopen(path,"r");unsigned a,b;
        if(f&&fscanf(f,"%u:%u",&a,&b)==2){
            const char *name=strrchr(paths.gl_pathv[i],'/');
            snprintf(path,sizeof path,"%s/%s",directory,name?name+1:paths.gl_pathv[i]);
            if(mknod(path,S_IFCHR|0600,makedev(a,b))<0&&errno!=EEXIST)perror(path);
        }if(f)fclose(f);
    }
    globfree(&paths);
}
static void start_ui(void){
    pid_t child=fork();if(child!=0)return;
    int input=open("/dev/null",O_RDONLY);if(input>=0){dup2(input,0);if(input>2)close(input);}
    mkdir("/tmp",0755);int log=open("/tmp/gui.log",O_CREAT|O_WRONLY|O_TRUNC,0600);
    if(log>=0){dup2(log,1);dup2(log,2);if(log>2)close(log);}
    setvbuf(stdout,NULL,_IONBF,0);setvbuf(stderr,NULL,_IONBF,0);
    write_value("/sys/module/firmware_class/parameters/path","/lib/firmware");
    puts("GUI bootstrap iniciado; carga do toque em processo separado");
    FILE *build=fopen("/lab/build-id","r");if(build){char id[128];if(fgets(id,sizeof id,build))printf("FLIP_OS_BUILD=%s",id);fclose(build);}

    setenv("PATH","/bin:/sbin:/usr/bin:/usr/sbin",1);
    create_class_nodes("/sys/class/misc/rfkill","/dev");
    pid_t platform=fork();if(platform==0){execl("/lab/platform-mount","/lab/platform-mount","--persist",(char*)NULL);_exit(1);}
    if(platform>0)waitpid(platform,NULL,0);
    pid_t services=fork();if(services==0){execl("/bin/sh","/bin/sh","/lab/services.sh",(char*)NULL);_exit(1);}

    pid_t touch=fork();
    if(touch==0){
    const char *modules[]={"sec_tsp_log","sec_common_fn","sec_cmd","sec_secure_touch","sec_tsp_dumpkey","sec_tclm_v2","stm_ts"};
    for(size_t i=0;i<sizeof modules/sizeof modules[0];i++){
        char path[128];snprintf(path,sizeof path,"/lib/modules/%s.ko",modules[i]);
        printf("Modulo %s\n",path);
        int fd=open(path,O_RDONLY|O_CLOEXEC);
        if(fd>=0){if(syscall(SYS_finit_module,fd,"",0)<0&&errno!=EEXIST)perror(path);close(fd);}
    }
    _exit(0);
    }
    for(int i=0;i<20;i++){
        create_class_nodes("/sys/class/drm/card[0-9]","/dev/dri");
        create_class_nodes("/sys/class/input/event*","/dev/input");
        create_class_nodes("/sys/class/graphics/fb*","/dev/graphics");
        if(access("/dev/dri/card0",F_OK)==0&&i>=3)break;
        sleep(1);
    }
    /* Mesmo valor usado pelo init de recovery original. */
    write_value("/sys/class/backlight/panel0-backlight/brightness","200");
    execl("/lab/gui","/lab/gui",(char*)NULL);perror("exec GUI");_exit(1);
}
