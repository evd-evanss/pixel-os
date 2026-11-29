#include <signal.h>
#ifdef __linux__
#include <sys/syscall.h>
#endif
#include "web_document.h"
static char file_clipboard[1024]="",file_action_path[1024]="",file_action_name[256]="";
static int file_clipboard_move=0;
static pid_t file_job=-1,browser_job=-1,update_job=-1,reader_job=-1;
static int browser_reader_mode=1,reader_offset=0,web_history_count=0,web_history_index=-1;
static struct web_document *reader_document=NULL;
static char web_history[16][513];
static int update_verified=0,update_busy=0,update_installed=0,update_phase=0;
static char update_status[80]="Copie um pacote para Atualizacoes",browser_url[513]="https://example.org",browser_status[80]="Navegador ainda nao iniciado";
struct browser_frame {uint32_t magic,width,height,sequence;uint32_t data[360*620];};
static struct browser_frame *browser_frame=NULL;
static long long next_read_ms=-1000;
static int copy_tree(const char *source,const char *dest,int depth,uint64_t *bytes){
 if(depth>16)return -1;struct stat st;if(lstat(source,&st)||S_ISLNK(st.st_mode))return -1;
 if(S_ISDIR(st.st_mode)){if(mkdir(dest,0700))return -1;DIR *d=opendir(source);if(!d)return -1;struct dirent *e;int result=0;
 while((e=readdir(d))){if(!strcmp(e->d_name,".")||!strcmp(e->d_name,".."))continue;char a[2048],b[2048];if(snprintf(a,sizeof a,"%s/%s",source,e->d_name)>=(int)sizeof a||snprintf(b,sizeof b,"%s/%s",dest,e->d_name)>=(int)sizeof b||copy_tree(a,b,depth+1,bytes)){result=-1;break;}}closedir(d);return result;}
 if(!S_ISREG(st.st_mode)||st.st_size<0||*bytes+(uint64_t)st.st_size>256*1024*1024)return -1;
 int in=open(source,O_RDONLY|O_NOFOLLOW|O_CLOEXEC);if(in<0)return -1;int out=open(dest,O_WRONLY|O_CREAT|O_EXCL|O_NOFOLLOW|O_CLOEXEC,0600);if(out<0){close(in);return -1;}
 char buf[32768];int result=0;ssize_t n;while((n=read(in,buf,sizeof buf))>0){ssize_t off=0;while(off<n){ssize_t w=write(out,buf+off,(size_t)(n-off));if(w<=0){result=-1;break;}off+=w;}if(result)break;*bytes+=(uint64_t)n;}if(n<0||fsync(out))result=-1;close(in);close(out);return result;
}
static void discard_created_tree(const char *path,int depth){if(depth>17)return;struct stat st;if(lstat(path,&st))return;if(S_ISDIR(st.st_mode)){DIR *d=opendir(path);if(d){struct dirent *e;while((e=readdir(d))){if(!strcmp(e->d_name,".")||!strcmp(e->d_name,".."))continue;char child[2048];if(snprintf(child,sizeof child,"%s/%s",path,e->d_name)<(int)sizeof child)discard_created_tree(child,depth+1);}closedir(d);}rmdir(path);}else unlink(path);}
static int rename_no_replace(const char *source,const char *dest){
#ifdef __linux__
 return (int)syscall(SYS_renameat2,AT_FDCWD,source,AT_FDCWD,dest,1);
#else
 struct stat st;if(lstat(dest,&st)==0){errno=EEXIST;return -1;}return rename(source,dest);
#endif
}
static void files_actions_open(void){
 if(!files_loaded)files_load();if(file_selected<0||file_selected>=file_count)return;
 snprintf(file_action_name,sizeof file_action_name,"%s",file_items[file_selected].name);
 snprintf(file_action_path,sizeof file_action_path,"%s/%s",file_path,file_action_name);
 if(!document_path(file_action_path)){show_notice("GERENCIE ARQUIVOS EM DOCUMENTOS");return;}page=PAGE_FILE_ACTIONS;controls_dirty=1;
}
static void file_start_operation(const char *source,const char *dest,int move){
 if(file_job>0){show_notice("OPERACAO DE ARQUIVO EM ANDAMENTO");return;}
 if(!document_path(source)||!document_path(dest)||!strcmp(source,dest)){show_notice("CAMINHO INVALIDO");return;}
 char real_source[PATH_MAX],real_dest_parent[PATH_MAX],parent[2048];snprintf(parent,sizeof parent,"%s",dest);char *slash=strrchr(parent,'/');if(!slash)return;*slash=0;
 if(!realpath(source,real_source)||!realpath(parent,real_dest_parent)){show_notice("PASTA INDISPONIVEL");return;}
 size_t n=strlen(real_source);if(!strncmp(real_dest_parent,real_source,n)&&(real_dest_parent[n]==0||real_dest_parent[n]=='/')){show_notice("ESCOLHA UMA PASTA FORA DA ORIGEM");return;}
 struct stat st;if(lstat(dest,&st)==0){show_notice("JA EXISTE UM ARQUIVO COM ESSE NOME");return;}
#ifndef LAB_PREVIEW
 pid_t child=fork();if(child<0)return;
 if(child==0){int result;if(move)result=rename_no_replace(source,dest);else{char temporary[2048];snprintf(temporary,sizeof temporary,"%s/.flip-copy-%ld",parent,(long)getpid());uint64_t bytes=0;struct stat existing;if(lstat(temporary,&existing)==0)_exit(1);result=copy_tree(source,temporary,0,&bytes);if(!result)result=rename_no_replace(temporary,dest);if(result)discard_created_tree(temporary,0);}sync();_exit(result?1:0);}file_job=child;
#else
 (void)move;
#endif
 page=2;show_notice("PROCESSANDO ARQUIVO...");
}
static void files_paste(void){if(!file_clipboard[0]){show_notice("COPIE OU MOVA UM ARQUIVO PRIMEIRO");return;}const char *name=strrchr(file_clipboard,'/');char dest[1024];if(!name)return;snprintf(dest,sizeof dest,"%s/%s",file_path,name+1);file_start_operation(file_clipboard,dest,file_clipboard_move);}
static void files_trash(void){char folder[1024],dest[1536];snprintf(folder,sizeof folder,"%s/Lixeira",documents_root);if(mkdir(folder,0700)&&errno!=EEXIST){show_notice("FALHA AO ABRIR LIXEIRA");return;}snprintf(dest,sizeof dest,"%s/%lld-%s",folder,clock_ms(),file_action_name);file_start_operation(file_action_path,dest,1);}
static int browser_command(const char *command){
#ifndef LAB_PREVIEW
 int fd=open("/tmp/browser.control",O_WRONLY|O_NONBLOCK|O_CLOEXEC|O_NOFOLLOW);if(fd<0){show_notice("AGUARDE O NAVEGADOR INICIAR");return -1;}size_t n=strlen(command);int result=write(fd,command,n)==(ssize_t)n?0:-1;close(fd);return result;
#else
 (void)command;return 0;
#endif
}
static int browser_fetch_url(const char *address,int add_history){
 if(reader_job>0){show_notice("AGUARDE A PAGINA CARREGAR");return -1;}
 char url[513];snprintf(url,sizeof url,"%.512s",address);if(strchr(url,'\n')||strchr(url,'\r')||(strncmp(url,"http://",7)&&strncmp(url,"https://",8))){show_notice("ENDERECO INVALIDO");return -1;}
#ifndef LAB_PREVIEW
 if(access("/persist/browser/usr/bin/curl",X_OK)){show_notice("INSTALE O PACOTE DO NAVEGADOR");return -1;}
 char request[515];snprintf(request,sizeof request,"%s\n",url);if(atomic_save("/tmp/web-request",request,strlen(request))<0)return -1;
 pid_t child=fork();if(child<0)return -1;if(child==0){int fd=open("/tmp/web-job.log",O_WRONLY|O_CREAT|O_TRUNC,0600);if(fd>=0){dup2(fd,1);dup2(fd,2);if(fd>2)close(fd);}execl("/bin/sh","/bin/sh","/lab/web-fetch.sh",(char*)NULL);_exit(127);}reader_job=child;
#endif
 snprintf(browser_url,sizeof browser_url,"%s",url);snprintf(browser_status,sizeof browser_status,"CARREGANDO PAGINA");free(reader_document);reader_document=NULL;reader_offset=0;
 if(add_history){if(web_history_index<web_history_count-1)web_history_count=web_history_index+1;if(web_history_count==16){memmove(web_history,web_history+1,15*sizeof web_history[0]);web_history_count=15;}snprintf(web_history[web_history_count++],513,"%s",url);web_history_index=web_history_count-1;}
 controls_dirty=1;return 0;
}
static void browser_graphics_start(void){
#ifndef LAB_PREVIEW
 int ready=open("/tmp/browser.control",O_WRONLY|O_NONBLOCK|O_CLOEXEC);if(ready>=0){close(ready);return;}
 if(browser_job<=0){pid_t child=fork();if(child==0){execl("/bin/sh","/bin/sh","/lab/browser-start.sh",(char*)NULL);_exit(127);}browser_job=child;}
#endif
}
static void browser_start(void){page=PAGE_BROWSER;if(browser_reader_mode){if(!reader_document)browser_fetch_url(browser_url,1);}else browser_graphics_start();controls_dirty=1;}
static int next_dialog_submit(int kind,const char *value){
 if(kind==10){if(!safe_name(value)){show_notice("NOME INVALIDO");return -1;}char dest[1024];snprintf(dest,sizeof dest,"%s/%s",file_path,value);file_start_operation(file_action_path,dest,1);return 0;}
 if(kind==11){char url[513];if(strchr(value,'\n')||strchr(value,'\r'))return -1;
 if(!strncmp(value,"https://",8)||!strncmp(value,"http://",7))snprintf(url,sizeof url,"%.512s",value);
 else if(strstr(value,"://")){show_notice("USE HTTP OU HTTPS");return -1;}
 else if(strchr(value,' ')||(!strchr(value,'.')&&!strchr(value,'/'))){snprintf(url,sizeof url,"https://lite.duckduckgo.com/lite/?q=");size_t at=strlen(url);for(const unsigned char *p=(const unsigned char *)value;*p&&at+3<sizeof url;p++){if((*p>='a'&&*p<='z')||(*p>='A'&&*p<='Z')||(*p>='0'&&*p<='9'))url[at++]=(char)*p;else{snprintf(url+at,4,"%%%02X",*p);at+=3;}}url[at]=0;}
 else snprintf(url,sizeof url,"https://%.500s",value);
 if(browser_reader_mode){if(browser_fetch_url(url,1))return -1;}else{char request[600];snprintf(request,sizeof request,"U %s\n",url);if(browser_command(request))return -1;snprintf(browser_url,sizeof browser_url,"%s",url);}page=PAGE_BROWSER;controls_dirty=1;return 0;}
 if(kind==12){if(strchr(value,'\n')||strchr(value,'\r'))return -1;char request[256];snprintf(request,sizeof request,"T %s\n",value);if(browser_command(request))return -1;page=PAGE_BROWSER;controls_dirty=1;return 0;}
 return -1;
}
static void appearance_init(void){
#ifndef LAB_PREVIEW
 FILE *build=fopen("/lab/build-id","r");if(build){fgets(current_build,sizeof current_build,build);fclose(build);current_build[strcspn(current_build,"\r\n")]=0;}
 char path[1024];snprintf(path,sizeof path,"%s/Papel-de-parede.rgb",documents_root);int fd=open(path,O_RDONLY|O_NOFOLLOW|O_CLOEXEC);if(fd>=0){struct stat st;if(!fstat(fd,&st)&&S_ISREG(st.st_mode)&&st.st_size==360*880*4){uint32_t *next=malloc(360*880*4);if(next){size_t done=0;while(done<360*880*4){ssize_t n=read(fd,(char *)next+done,360*880*4-done);if(n<=0)break;done+=(size_t)n;}if(done==360*880*4){free(wallpaper_pixels);wallpaper_pixels=next;}else free(next);}}close(fd);}
#endif
}
static int system_update_busy(void){return update_busy;}
static void update_start(int install){
 if(update_busy){show_notice("AGUARDE A ATUALIZACAO");return;}if(install&&!update_verified){show_notice("VERIFIQUE O PACOTE PRIMEIRO");return;}
 if(install){if(note_dirty){note_save();if(note_dirty)return;}save_preferences();battery_stats_save();}
#ifndef LAB_PREVIEW
 pid_t child=fork();if(child<0)return;if(child==0){int fd=open("/tmp/update-helper.log",O_WRONLY|O_CREAT|O_TRUNC,0600);if(fd>=0){dup2(fd,1);dup2(fd,2);if(fd>2)close(fd);}execl("/lab/update-helper","/lab/update-helper",install?"--install":"--verify",(char*)NULL);_exit(127);}update_job=child;
#endif
 update_busy=1;update_phase=install;update_verified=0;update_installed=0;snprintf(update_status,sizeof update_status,"%s",install?"PREPARANDO INSTALACAO":"VERIFICANDO PACOTE");controls_dirty=1;
}
static void next_tick(long long now){
#ifndef LAB_PREVIEW
 if(file_job>0){int status=0;if(waitpid(file_job,&status,WNOHANG)==file_job){file_job=-1;refresh_file_listing();show_notice(WIFEXITED(status)&&!WEXITSTATUS(status)?"OPERACAO CONCLUIDA":"FALHA NA OPERACAO DO ARQUIVO");}}
 if(browser_job>0&&waitpid(browser_job,NULL,WNOHANG)==browser_job)browser_job=-1;
 if(reader_job>0){int status=0;if(waitpid(reader_job,&status,WNOHANG)==reader_job){reader_job=-1;if(WIFEXITED(status)&&!WEXITSTATUS(status)){FILE *f=fopen("/tmp/web-document.bin","rb");if(f){struct web_document *next=malloc(sizeof *next);if(next){int valid=fread(next,1,sizeof *next,f)==sizeof *next&&next->magic==0x57524431&&next->line_count<=WEB_ROWS&&next->link_count<=WEB_LINKS;
 if(valid)for(unsigned i=0;i<next->line_count;i++)if(next->lines[i].text[128]!=0||next->lines[i].link< -1||next->lines[i].link>=(int)next->link_count)valid=0;
 if(valid)for(unsigned i=0;i<next->link_count;i++)if(next->urls[i][512]!=0||(strncmp(next->urls[i],"http://",7)&&strncmp(next->urls[i],"https://",8)))valid=0;
 if(valid){free(reader_document);reader_document=next;}else free(next);}fclose(f);}}controls_dirty=1;}}

 if(update_job>0){int result=0;if(waitpid(update_job,&result,WNOHANG)==update_job){update_job=-1;update_busy=0;int success=WIFEXITED(result)&&WEXITSTATUS(result)==0;update_verified=success&&!update_phase;update_installed=success&&update_phase;controls_dirty=1;}}
 if(now-next_read_ms<400)return;next_read_ms=now;
 if(!browser_frame){int fd=open("/tmp/browser.frame",O_RDONLY|O_CLOEXEC|O_NOFOLLOW);if(fd>=0){struct stat st;if(!fstat(fd,&st)&&S_ISREG(st.st_mode)&&st.st_size==sizeof(struct browser_frame)){void *mapped=mmap(NULL,sizeof(struct browser_frame),PROT_READ,MAP_SHARED,fd,0);if(mapped!=MAP_FAILED)browser_frame=mapped;}close(fd);}}
 FILE *u=fopen("/tmp/update.state","r");if(u){char value[80]={0};fgets(value,sizeof value,u);fclose(u);if(strcmp(value,update_status)){snprintf(update_status,sizeof update_status,"%s",value);controls_dirty=1;}}
 FILE *f=fopen(browser_reader_mode?"/tmp/web-reader.state":"/tmp/browser.state","r");if(f){fgets(browser_status,sizeof browser_status,f);fclose(f);}
 if(wifi_link<3)snprintf(browser_status,sizeof browser_status,"%s",wifi_link?"AGUARDANDO CONEXAO WI-FI":"CONECTE O WI-FI PARA NAVEGAR");
 if(page==PAGE_BROWSER)controls_dirty=1;
#else
 (void)now;
#endif
}
