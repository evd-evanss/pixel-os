#define _GNU_SOURCE
#include "aios_tools.h"
#include <time.h>
#include <signal.h>
#include <poll.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include "aios_sandbox.h"
static volatile sig_atomic_t cancelled;
static void cancel_task(int sig){(void)sig;cancelled=1;}
static long long now_ms(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return (long long)t.tv_sec*1000+t.tv_nsec/1000000;}
static const char *tool_name(unsigned cap){switch(cap){case AIOS_BATTERY_READ:return "battery.read";case AIOS_BRIGHTNESS_SET:return "brightness.set";case AIOS_DOCUMENTS_LIST:return "documents.list";case AIOS_DOCUMENT_READ:return "documents.read";case AIOS_NOTE_CREATE:return "notes.create";default:return "invalid";}}
static int state(int job,const char *phase,const char *detail){
 int fd=openat(job,"status.tmp",O_CREAT|O_TRUNC|O_WRONLY|O_NOFOLLOW|O_CLOEXEC,0600);if(fd<0)return -1;
 char data[1024];int n=snprintf(data,sizeof data,"%s\n%s\n",phase,detail);int bad=n<0||n>=(int)sizeof data||aios_write_all(fd,data,(size_t)n)||fsync(fd);if(close(fd))bad=1;
 if(bad||renameat(job,"status.tmp",job,"status.txt"))return -1;return fsync(job);
}
static int exchange(const struct aios_request *q,struct aios_response *r){
 if(write(3,q,sizeof *q)!=(ssize_t)sizeof *q)return -1;
 if(read(3,r,sizeof *r)!=(ssize_t)sizeof *r||!memchr(r->text,0,sizeof r->text)||!r->ok)return -1;
 return 0;
}
/* Deterministic executor; it is NOT an LLM or a summary model. */
static void worker(const char *task,const char *document,const char *jail){
 if(aios_sandbox_enter(jail))_exit(70);
 struct aios_request q={.version=1};struct aios_response r;
 snprintf(q.text,sizeof q.text,"SANDBOX_READY");if(exchange(&q,&r))_exit(71);q.text[0]=0;
 if(!strcmp(task,"battery")||!strcmp(task,"focus")){
  q.capability=AIOS_BATTERY_READ;if(exchange(&q,&r))_exit(72);
  if(!strcmp(task,"focus")){q.capability=AIOS_BRIGHTNESS_SET;q.value=35;if(exchange(&q,&r))_exit(73);}
 }else if(!strcmp(task,"documents")){
  q.capability=AIOS_DOCUMENTS_LIST;if(exchange(&q,&r))_exit(74);
 }else if(!strcmp(task,"document")){
  q.capability=AIOS_DOCUMENT_READ;snprintf(q.path,sizeof q.path,"%s",document);if(exchange(&q,&r))_exit(75);
  const char *prefix="DEMONSTRACAO LOCAL - SEM MODELO DE IA\nCopia do documento autorizado, nao um resumo gerado:\n\n";
  size_t a=strlen(prefix),b=strlen(r.text);if(a+b>=sizeof q.text)_exit(76);
  memcpy(q.text,prefix,a);memcpy(q.text+a,r.text,b+1);q.path[0]=0;q.capability=AIOS_NOTE_CREATE;if(exchange(&q,&r))_exit(77);
 }else _exit(78);
 close(3);_exit(0);
}
int main(int argc,char **argv){
 if(argc<4||argc>5){fprintf(stderr,"usage: aios-run battery|focus|documents|document DOCUMENTS_ROOT JOB_DIRECTORY [RELATIVE_DOCUMENT]\n");return 2;}
 const char *task=argv[1],*document=argc==5?argv[4]:"";unsigned grants=0;
 if(!strcmp(task,"battery"))grants=AIOS_BATTERY_READ;
 else if(!strcmp(task,"focus"))grants=AIOS_BATTERY_READ|AIOS_BRIGHTNESS_SET;
 else if(!strcmp(task,"documents"))grants=AIOS_DOCUMENTS_LIST;
 else if(!strcmp(task,"document")&&aios_safe_relative(document))grants=AIOS_DOCUMENT_READ|AIOS_NOTE_CREATE;
 else return 2;
 if(strcmp(task,"document")&&argc!=4)return 2;
 umask(077);signal(SIGPIPE,SIG_IGN);signal(SIGTERM,cancel_task);signal(SIGINT,cancel_task);
 int job=open(argv[3],O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);struct stat st;
 if(job<0||fstat(job,&st)||st.st_uid!=geteuid()||(st.st_mode&0077)){if(job>=0)close(job);fprintf(stderr,"Private job directory required\n");return 2;}
 if(state(job,"PREPARANDO","Verificando isolamento; nenhuma API remota")){close(job);return 1;}
 int audit=openat(job,"audit.jsonl",O_WRONLY|O_APPEND|O_CREAT|O_NOFOLLOW|O_CLOEXEC,0600);
 if(audit<0){state(job,"FALHOU","Nao foi possivel registrar as acoes");close(job);return 1;}
 char jail[1024];if(snprintf(jail,sizeof jail,"%s/empty",argv[3])>=(int)sizeof jail||mkdirat(job,"empty",0700)){state(job,"FALHOU","Use uma pasta nova para cada tarefa");close(audit);close(job);return 1;}
 struct aios_policy policy={.grants=grants,.brightness_target=35,.documents_fd=-1,.battery_fd=-1,.backlight_fd=-1};snprintf(policy.document,sizeof policy.document,"%s",document);
 policy.documents_fd=open(argv[2],O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);
 policy.battery_fd=open("/sys/class/power_supply/battery",O_RDONLY|O_DIRECTORY|O_CLOEXEC);
 policy.backlight_fd=open("/sys/class/backlight/panel0-backlight",O_RDONLY|O_DIRECTORY|O_CLOEXEC);
 int channel[2];if(socketpair(AF_UNIX,SOCK_SEQPACKET|SOCK_CLOEXEC,0,channel)){state(job,"FALHOU","Canal local indisponivel");return 1;}
 pid_t child=fork();
 if(child==0){int ipc=channel[1];if(ipc!=3){if(dup2(ipc,3)<0)_exit(69);}long limit=sysconf(_SC_OPEN_MAX);if(limit<4||limit>1048576)_exit(68);for(int i=0;i<limit;i++)if(i!=3)close(i);worker(task,document,jail);}
 close(channel[1]);int okay=child>0,ready=0;char detail[512]="Executor nao iniciou";long long deadline=now_ms()+15000;
 if(child>0){
  for(;;){
   if(cancelled){okay=0;snprintf(detail,sizeof detail,"Cancelado; acoes ja concluidas permanecem");break;}
   if(now_ms()>=deadline){okay=0;snprintf(detail,sizeof detail,"Limite de 15 segundos atingido");break;}
   struct pollfd pollfd={.fd=channel[0],.events=POLLIN};int n=poll(&pollfd,1,100);if(n<0&&errno==EINTR)continue;if(n<0){okay=0;break;}if(!n)continue;
   struct aios_request q;ssize_t got=recv(channel[0],&q,sizeof q,MSG_TRUNC);
   if(got==0)break;
   if(got!=(ssize_t)sizeof q){okay=0;snprintf(detail,sizeof detail,"Mensagem invalida do executor");break;}
   struct aios_response r={0};
   if(!ready){if(q.version!=1||q.capability||!memchr(q.text,0,sizeof q.text)||strcmp(q.text,"SANDBOX_READY")){okay=0;break;}ready=1;r.ok=1;state(job,"EXECUTANDO","Isolamento ativo; demonstracao local");}
   else{
    aios_call(&policy,&q,&r);
    char record[192];int size=snprintf(record,sizeof record,"{\"tool\":\"%s\",\"ok\":%s,\"call\":%u}\n",tool_name(q.capability),r.ok?"true":"false",policy.calls);
    if(aios_write_all(audit,record,(size_t)size)||fsync(audit)){okay=0;snprintf(detail,sizeof detail,"Falha no registro da tarefa");break;}
    if(!r.ok){okay=0;snprintf(detail,sizeof detail,"%s: %.120s",tool_name(q.capability),r.text);}
    else if(q.capability==AIOS_DOCUMENT_READ)snprintf(detail,sizeof detail,"Documento autorizado lido: %d bytes",r.value);
    else if(q.capability==AIOS_DOCUMENTS_LIST)snprintf(detail,sizeof detail,"Documentos encontrados: %d",r.value);
    else snprintf(detail,sizeof detail,"%.500s",r.text);
   }
   if(write(channel[0],&r,sizeof r)!=(ssize_t)sizeof r){okay=0;break;}
   if(!okay)break;
  }
  if(!okay)kill(child,SIGKILL);
  /* The worker is bounded; wait with a deadline even after IPC closes. */
  int status=0;pid_t result;
  while((result=waitpid(child,&status,WNOHANG))==0&&now_ms()<deadline&&!cancelled)usleep(10000);
  if(result==0){kill(child,SIGKILL);while(waitpid(child,&status,0)<0&&errno==EINTR){}okay=0;}
  if(result<0||!WIFEXITED(status)||WEXITSTATUS(status)!=0)okay=0;
 }
 if(!ready){okay=0;snprintf(detail,sizeof detail,"Sandbox indisponivel: nenhuma ferramenta executada");}
 if(cancelled){okay=0;snprintf(detail,sizeof detail,"Cancelado; acoes ja concluidas permanecem");}
 state(job,okay?"CONCLUIDA":cancelled?"CANCELADA":"FALHOU",detail);
 if(policy.documents_fd>=0)close(policy.documents_fd);if(policy.battery_fd>=0)close(policy.battery_fd);if(policy.backlight_fd>=0)close(policy.backlight_fd);close(channel[0]);close(audit);close(job);
 return okay?0:1;
}
