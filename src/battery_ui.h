static void battery_back_button(void){}
static void battery_metric(int x,int y,const char *label,const char *value){text(x,y,label,1,0x9ba8bc);text(x,y+22,value,2,0xeaf2ef);}
static void draw_battery_page(void){
 char line[64],temp[32],volt[32];battery_back_button();text(22,125,"Bateria",3,0xeaf2ef);
 roundrect(20,180,320,190,18,0x192330);
 if(battery_valid)snprintf(line,sizeof line,"%d%%",battery_pct);else snprintf(line,sizeof line,"--");
 text(36,200,line,5,0xb9c8ff);text(36,259,battery_status,1,0xeaf2ef);text(36,285,battery_source,1,0x9ba8bc);
 roundrect(36,326,288,10,5,0x30494c);if(battery_valid)roundrect(36,326,288*battery_pct/100,10,5,battery_pct<=15?0xffb69e:0xb9c8ff);
 roundrect(20,388,320,170,18,0x192330);
 if(battery_temp>=0)snprintf(temp,sizeof temp,"%d.%d C",battery_temp/10,battery_temp%10);else snprintf(temp,sizeof temp,"--");
 if(battery_mv>=0)snprintf(volt,sizeof volt,"%d.%03d V",battery_mv/1000,battery_mv%1000);else snprintf(volt,sizeof volt,"--");
 battery_metric(36,406,"Temperatura",temp);battery_metric(198,406,"Tensao",volt);
 battery_metric(36,482,"Saude",battery_health);battery_metric(198,482,"Economia",eco?"Ativa":"Desligada");
 roundrect(20,583,154,68,14,0x26334b);text(36,607,"Uso",2,0xb9c8ff);
 roundrect(186,583,154,68,14,0x26334b);text(200,607,"Gerenciar",2,0xb9c8ff);
 text(22,689,"Carregamento detectado pelo aparelho.",1,0x9ba8bc);text(22,713,"Leituras atualizadas a cada 5 segundos.",1,0x9ba8bc);
}
static void draw_battery_usage(void){
 battery_back_button();text(22,125,"Uso da bateria",3,0xeaf2ef);
 text(22,164,"Tempo registrado pelo monitor do sistema",1,0x9ba8bc);
 roundrect(20,198,320,204,18,0x192330);char a[32],b[32],c[32],d[32];
 format_duration(a,sizeof a,battery_record.screen_ms);format_duration(b,sizeof b,battery_record.screen_off_ms);format_duration(c,sizeof c,battery_record.charging_ms);format_duration(d,sizeof d,battery_record.unplugged_ms);
 battery_metric(36,218,"Tela ligada",a);battery_metric(198,218,"Tela apagada",b);battery_metric(36,310,"Carregando",c);battery_metric(198,310,"Sem carregador",d);
 text(22,428,"Historico do nivel",2,0xeaf2ef);
 roundrect(20,464,320,168,16,0x192330);
 for(int i=0;i<3;i++){int y=484+i*58;rect(45,y,276,1,0x30404c);}text(27,479,"100",1,0x9ba8bc);text(27,594,"0",1,0x9ba8bc);
 unsigned count=battery_record.count,start=(battery_record.head+BAT_HISTORY-count)%BAT_HISTORY;
 if(count){uint64_t begin=battery_record.history[start].seconds,end=battery_record.history[(battery_record.head+BAT_HISTORY-1)%BAT_HISTORY].seconds;
  int lastx=50,lasty=0;for(unsigned i=0;i<count;i++){struct battery_sample *sample=&battery_record.history[(start+i)%BAT_HISTORY];int x=end>begin?50+(int)((sample->seconds-begin)*266/(end-begin)):50;int y=600-sample->level*116/100;
   if(i)stroke(lastx,lasty,x,y,1.5f,sample->charging?0xb9c8ff:0x75d9b0);roundrect(x-2,y-2,4,4,2,0xb9c8ff);lastx=x;lasty=y;}
 }
 char line[64];snprintf(line,sizeof line,"Usados: %llu p.p.  Ganhos: %llu p.p.",(unsigned long long)battery_record.used_points,(unsigned long long)battery_record.gained_points);text(22,662,line,1,0x9ba8bc);
 format_duration(a,sizeof a,battery_record.observed_ms);snprintf(line,sizeof line,"Periodo monitorado: %s",a);text(22,689,line,1,0x9ba8bc);
 text(22,725,"p.p. = pontos percentuais observados",1,0x9ba8bc);text(22,749,"Sem estimativas de consumo por aplicativo.",1,0x9ba8bc);
}
static void draw_battery_manager(void){
 battery_back_button();text(22,125,"Gerenciar",3,0xeaf2ef);
 roundrect(20,190,320,100,16,eco?0x354563:0x192330);text(36,210,"Economia de energia",2,0xeaf2ef);text(36,249,eco?"Ativada - toque para desligar":"Desligada - toque para ativar",1,0xb9c8ff);
 text(22,312,"Limita brilho a 35% e tela a 30s.",1,0x9ba8bc);
 roundrect(20,355,320,92,16,0x192330);text(36,374,"Apagar tela automaticamente",1,0x9ba8bc);char line[64];int timeout=effective_timeout();if(timeout)snprintf(line,sizeof line,"%d segundos",timeout);else snprintf(line,sizeof line,"Sempre ligada");text(36,402,line,2,0xeaf2ef);
 roundrect(20,469,320,66,14,0x26334b);text(36,493,"Ajustar brilho",2,0xb9c8ff);
 roundrect(20,568,320,66,14,0x26334b);text(36,593,"Zerar estatisticas",2,0xb9c8ff);
 text(22,678,"Historico salvo no armazenamento local.",1,0x9ba8bc);text(22,706,"O controle de carga continua no aparelho.",1,0x9ba8bc);
}
static void battery_tap(int x,int y){
 if(y>=65&&y<=108&&x<130){page=page==PAGE_BATTERY?battery_return_page:PAGE_BATTERY;controls_dirty=1;return;}
 if(page==PAGE_BATTERY&&y>=583&&y<=651)page=x<180?PAGE_BATTERY_USAGE:PAGE_BATTERY_MANAGER;
 else if(page==PAGE_BATTERY_MANAGER){
  if(y>=190&&y<=290){toggle_eco();prefs_changed();}
  else if(y>=355&&y<=447){if(eco)show_notice("ECONOMIA USA 30 SEGUNDOS");else{timeout_secs=timeout_secs==30?60:timeout_secs==60?120:timeout_secs==120?0:30;prefs_changed();}}
  else if(y>=469&&y<=535){return_page=PAGE_BATTERY_MANAGER;page=PAGE_CONTROLS;}
  else if(y>=568&&y<=634)battery_stats_reset();
 }controls_dirty=1;
}
