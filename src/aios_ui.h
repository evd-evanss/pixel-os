/* First AIOS task surface. All tasks are explicitly local demonstrations. */
#define PAGE_AIOS 25
static int aios_pending=-1,aios_running=0,aios_selected=-1;
static pid_t aios_job=-1;
static char aios_document[512]="",aios_job_directory[768]="";
static char aios_phase[64]="PRONTO",aios_detail[512]="Sem API de IA configurada";
static long long aios_last_poll=0;
static const char *aios_tasks[]={"battery","documents","focus","document"};
static void aios_offer(int which){if(aios_running||system_update_busy()){show_notice("AGUARDE A TAREFA ATUAL");return;}aios_pending=which;page=PAGE_AIOS;controls_dirty=1;}
static void aios_offer_document(const char *path){
 size_t n=strlen(documents_root);
 if(strncmp(path,documents_root,n)||path[n]!='/'||strlen(path+n+1)>=sizeof aios_document){show_notice("ESCOLHA UM TEXTO EM DOCUMENTOS");return;}
 snprintf(aios_document,sizeof aios_document,"%s",path+n+1);aios_offer(3);
}
static void aios_start(void){
 if(aios_pending<0||aios_pending>3||aios_running||system_update_busy())return;
 int chosen=aios_pending;aios_pending=-1;
#ifdef LAB_PREVIEW
 (void)chosen;snprintf(aios_phase,sizeof aios_phase,"PREVIEW");snprintf(aios_detail,sizeof aios_detail,"Nenhuma tarefa foi executada");
#else
 if(access("/lab/aios-run",X_OK)){snprintf(aios_phase,sizeof aios_phase,"INDISPONIVEL");snprintf(aios_detail,sizeof aios_detail,"Runtime AIOS ainda nao instalado");controls_dirty=1;return;}
 const char *base=storage_available?"/persist/aios":"/tmp/aios";
 if(mkdir(base,0700)&&errno!=EEXIST){show_notice("FALHA AO PREPARAR A TAREFA");return;}
 struct stat st;if(lstat(base,&st)||!S_ISDIR(st.st_mode)||(st.st_mode&0077)||st.st_uid!=geteuid()){show_notice("PASTA DE TAREFAS INSEGURA");return;}
 snprintf(aios_job_directory,sizeof aios_job_directory,"%s/task-XXXXXX",base);
 if(!mkdtemp(aios_job_directory)){show_notice("FALHA AO CRIAR A TAREFA");return;}
 pid_t child=fork();
 if(child==0){int null=open("/dev/null",O_RDWR);if(null>=0){dup2(null,0);dup2(null,1);dup2(null,2);if(null>2)close(null);}
  if(chosen==3)execl("/lab/aios-run","/lab/aios-run",aios_tasks[chosen],documents_root,aios_job_directory,aios_document,(char*)NULL);
  else execl("/lab/aios-run","/lab/aios-run",aios_tasks[chosen],documents_root,aios_job_directory,(char*)NULL);_exit(127);
 }
 if(child<0){show_notice("FALHA AO INICIAR EXECUTOR");return;}
 aios_job=child;aios_running=1;aios_selected=chosen;snprintf(aios_phase,sizeof aios_phase,"PREPARANDO");snprintf(aios_detail,sizeof aios_detail,"Verificando o isolamento do executor");
#endif
 controls_dirty=1;
}
static void aios_stop(void){
#ifndef LAB_PREVIEW
 if(aios_job>0)kill(aios_job,SIGTERM);
#endif
 if(aios_running){snprintf(aios_phase,sizeof aios_phase,"CANCELANDO");controls_dirty=1;}
}
static void aios_tick(long long now){
 if(!aios_running||now-aios_last_poll<200)return;aios_last_poll=now;
#ifndef LAB_PREVIEW
 char path[1024];snprintf(path,sizeof path,"%s/status.txt",aios_job_directory);FILE *f=fopen(path,"r");
 if(f){char phase[64]={0},detail[512]={0};if(fgets(phase,sizeof phase,f)&&fgets(detail,sizeof detail,f)){phase[strcspn(phase,"\r\n")]=0;detail[strcspn(detail,"\r\n")]=0;if(strcmp(phase,aios_phase)||strcmp(detail,aios_detail)){snprintf(aios_phase,sizeof aios_phase,"%s",phase);snprintf(aios_detail,sizeof aios_detail,"%s",detail);controls_dirty=1;}}fclose(f);}
 int status=0;pid_t result=waitpid(aios_job,&status,WNOHANG);
 if(result==aios_job||(result<0&&errno==ECHILD)){
  aios_running=0;aios_job=-1;controls_dirty=1;
  f=fopen(path,"r");if(f){if(fgets(aios_phase,sizeof aios_phase,f))aios_phase[strcspn(aios_phase,"\r\n")]=0;if(fgets(aios_detail,sizeof aios_detail,f))aios_detail[strcspn(aios_detail,"\r\n")]=0;fclose(f);}
  if(strcmp(aios_phase,"CONCLUIDA")&&strcmp(aios_phase,"FALHOU")&&strcmp(aios_phase,"CANCELADA")){snprintf(aios_phase,sizeof aios_phase,"FALHOU");snprintf(aios_detail,sizeof aios_detail,"Executor terminou sem resultado final");}
  if(aios_selected==2){int raw;if(!read_int_file("/sys/class/backlight/panel0-backlight/brightness",&raw)){brightness_pct=clamp_int((raw*100+brightness_max/2)/brightness_max,5,100);prefs_changed();}}
  files_loaded=0;
 }
#else
 (void)now;
#endif
}
static void aios_detail_lines(int y,const char *message){
 const char *p=message;for(int row=0;row<4&&*p;row++){char line[100];int n=0,count=0;while(*p&&count<44){unsigned char c=(unsigned char)*p;if((c&192)!=128)count++;line[n++]=*p++;if(n>90)break;}line[n]=0;text(34,y+row*22,line,1,0x9ba8bc);}
}
static void draw_aios(void){
 text(22,130,"AIOS",3,0xeaf2ef);text(22,174,"DEMONSTRACAO LOCAL . SEM IA REMOTA",1,0xb9c8ff);
 if(aios_pending>=0){
  roundrect(20,210,320,235,18,0x192330);text(34,234,"Permissoes desta tarefa",2,0xeaf2ef);
  if(aios_pending==0){text(34,282,"Consultar percentual de bateria",1,0xb9c8ff);text(34,320,"Nenhuma alteracao no sistema",1,0x9ba8bc);}
  else if(aios_pending==1){text(34,282,"Listar nomes em Documentos",1,0xb9c8ff);text(34,320,"Nao permite ler o conteudo",1,0x9ba8bc);}
  else if(aios_pending==2){text(34,282,"Consultar bateria",1,0xb9c8ff);text(34,316,"ALTERAR BRILHO PARA 35%",1,0xffd29b);text(34,354,"Pode ajustar de novo no Centro",1,0x9ba8bc);}
  else{ text(34,282,"Ler SOMENTE o texto selecionado",1,0xb9c8ff);text(34,316,"Criar uma copia em Documentos/AIOS",1,0xffd29b);aios_detail_lines(356,aios_document);}
  roundrect(20,488,320,62,14,0x26334b);text(36,511,"Autorizar e executar",2,0xb9c8ff);roundrect(20,578,320,62,14,0x192330);text(36,601,"Cancelar",2,0xeaf2ef);
  text(22,700,"Sem chave, cobranca ou envio de dados.",1,0x9ba8bc);return;
 }
 roundrect(20,206,320,145,18,0x192330);text(34,228,aios_phase,2,0xb9c8ff);aios_detail_lines(266,aios_detail);
 if(aios_running){roundrect(20,390,320,64,14,0x553b3b);text(36,414,"Parar tarefa",2,0xffd29b);text(22,507,"Acoes ja concluidas permanecem.",1,0x9ba8bc);return;}
 const char *labels[]={"Consultar bateria","Listar documentos","Aplicar brilho 35%"};
 for(int i=0;i<3;i++){int y=382+i*86;roundrect(20,y,320,64,14,0x26334b);text(36,y+24,labels[i],2,0xb9c8ff);}
 text(22,679,"Para copiar um texto: Arquivos > Acoes",1,0x9ba8bc);text(22,710,"O executor ainda nao usa um modelo.",1,0x9ba8bc);
}
static void aios_tap(int x,int y){
 (void)x;if(aios_pending>=0){if(y>=488&&y<=550)aios_start();else if(y>=578&&y<=640){aios_pending=-1;controls_dirty=1;}return;}
 if(aios_running){if(y>=390&&y<=454)aios_stop();return;}
 for(int i=0;i<3;i++)if(y>=382+i*86&&y<=446+i*86){aios_offer(i);return;}
}
