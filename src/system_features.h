#include <signal.h>
#include <sys/wait.h>
static char wifi_status[80]="WIFI EM INICIALIZACAO",wifi_names[24][65],wifi_selected[65]="";
static int wifi_secure[24],wifi_count=0,wifi_offset=0,wifi_selected_secure=1;
static int audio_ready=0,suspend_verified=0;
static int wifi_link=0;
static pid_t network_job=-1,audio_job=-1,suspend_job=-1;
static long long feature_read_ms=-1000;
static int launch_feature(const char *program,const char *arg,const char *log,pid_t *job){
#ifndef LAB_PREVIEW
 if(*job>0&&kill(*job,0)==0){show_notice("AGUARDE A OPERACAO ATUAL");return -1;}
 pid_t pid=fork();if(pid<0){show_notice("NAO FOI POSSIVEL INICIAR");return -1;}
 if(pid==0){int fd=open(log,O_WRONLY|O_CREAT|O_TRUNC,0600);if(fd>=0){dup2(fd,1);dup2(fd,2);if(fd>2)close(fd);}execl(program,program,arg,(char*)NULL);perror("feature exec");_exit(1);}*job=pid;
#else
 (void)program;(void)arg;(void)log;(void)job;
#endif
 return 0;
}
static int launch_network(const char *operation){
#ifndef LAB_PREVIEW
 if(network_job>0&&kill(network_job,0)==0){show_notice("AGUARDE A REDE");return -1;}
 pid_t pid=fork();if(pid<0)return -1;
 if(pid==0){int fd=open("/tmp/network-job.log",O_WRONLY|O_CREAT|O_TRUNC,0600);if(fd>=0){dup2(fd,1);dup2(fd,2);if(fd>2)close(fd);}execl("/bin/sh","/bin/sh","/lab/network.sh",operation,(char*)NULL);_exit(1);}network_job=pid;
#endif
 snprintf(wifi_status,sizeof wifi_status,"%s",!strcmp(operation,"scan")?"BUSCANDO REDES":!strcmp(operation,"connect")?"CONECTANDO":"DESCONECTANDO");controls_dirty=1;return 0;
}
static void wifi_submit_password(const char *value){
 if(wifi_selected_secure&&(strlen(value)<8||strlen(value)>63)){show_notice("SENHA DEVE TER DE 8 A 63 BYTES");return;}
 if(strchr(value,'\n')||strchr(wifi_selected,'\n')){show_notice("DADOS DE REDE INVALIDOS");return;}
#ifndef LAB_PREVIEW
 char request[256];int n=snprintf(request,sizeof request,"%s\n%s\n%d\n",wifi_selected,value,wifi_selected_secure);
 if(atomic_save("/tmp/.wifi-request",request,(size_t)n)<0){memset(request,0,sizeof request);show_notice("FALHA AO PREPARAR CONEXAO");return;}memset(request,0,sizeof request);
#endif
 page=PAGE_WIFI;launch_network("connect");
}
static int audio_volume_change(int delta){
 if(!audio_ready)return -1;audio_volume=clamp_int(audio_volume+delta,0,100);
#ifndef LAB_PREVIEW
 if(write_int_file("/tmp/audio.volume",audio_volume)<0){show_notice("FALHA AO AJUSTAR AUDIO");return -1;}
#endif
 prefs_changed();controls_dirty=1;return 0;
}
static void features_tick(long long now){
 font_tick();battery_stats_tick(now);next_tick(now);fold_tick(now);
 if(prefs_due_ms&&now>=prefs_due_ms)save_preferences();
#ifndef LAB_PREVIEW
 if(network_job>0&&waitpid(network_job,NULL,WNOHANG)==network_job)network_job=-1;
 if(audio_job>0&&waitpid(audio_job,NULL,WNOHANG)==audio_job)audio_job=-1;
 if(suspend_job>0&&waitpid(suspend_job,NULL,WNOHANG)==suspend_job){suspend_job=-1;set_screen(1);}
#endif
 if(now-feature_read_ms<1000)return;feature_read_ms=now;
#ifndef LAB_PREVIEW
 FILE *linkfile=fopen("/tmp/wifi.link","r");if(linkfile){int link=0;if(fscanf(linkfile,"%d",&link)==1&&link>=0&&link<=3&&link!=wifi_link){wifi_link=link;controls_dirty=1;}fclose(linkfile);}
 char status[80]={0};FILE *f=fopen("/tmp/wifi.state","r");if(f){fgets(status,sizeof status,f);fclose(f);status[strcspn(status,"\r\n")]=0;}
 else snprintf(status,sizeof status,"%s",access("/sys/class/net/wlan0",F_OK)==0?"WIFI PRONTO PARA BUSCAR":"DRIVER WIFI INDISPONIVEL");
 if(wifi_link==3)snprintf(status,sizeof status,"CONECTADO AO WI-FI");
 else if(wifi_link==2)snprintf(status,sizeof status,"AUTENTICADO - AGUARDANDO IP");
 if(strcmp(status,wifi_status)){snprintf(wifi_status,sizeof wifi_status,"%s",status);controls_dirty=1;}
 f=fopen("/tmp/wifi.networks","r");if(f){int previous=wifi_count;wifi_count=0;char line[256];while(wifi_count<24&&fgets(line,sizeof line,f)){char *tab=strchr(line,'\t');if(!tab)continue;*tab++=0;tab[strcspn(tab,"\r\n")]=0;if(!*tab)continue;int secure=atoi(line);if(strcmp(wifi_names[wifi_count],tab))controls_dirty=1;snprintf(wifi_names[wifi_count],sizeof wifi_names[0],"%.64s",tab);wifi_secure[wifi_count++]=secure!=0;}fclose(f);if(previous!=wifi_count)controls_dirty=1;}
 f=fopen("/tmp/audio.state","r");if(f){char value[64]={0};fgets(value,sizeof value,f);fclose(f);int ready=!strncmp(value,"READY",5);if(ready!=audio_ready){audio_ready=ready;controls_dirty=1;}}
 f=fopen("/tmp/suspend.state","r");if(f){char line[256];while(fgets(line,sizeof line,f))if(strstr(line,"SUSPEND_VERIFIED")){suspend_verified=1;}fclose(f);}
#else
 if(!wifi_count){wifi_count=2;snprintf(wifi_names[0],65,"Minha rede");snprintf(wifi_names[1],65,"Rede de teste");wifi_secure[0]=wifi_secure[1]=1;snprintf(wifi_status,sizeof wifi_status,"ESCOLHA UMA REDE");}
#endif
}
