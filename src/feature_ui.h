static void feature_back_button(void){}
static void draw_wifi_page(void){
 feature_back_button();roundrect(176,65,102,43,12,0x26334b);text(188,81,"BUSCAR",2,0xb9c8ff);text(22,130,"WI-FI",4,0xeaf2ef);roundrect(20,172,320,44,8,0x20373c);char first[27],second[27];snprintf(first,sizeof first,"%.26s",wifi_status);snprintf(second,sizeof second,"%.26s",strlen(wifi_status)>26?wifi_status+26:"");uint32_t state_color=wifi_link==3?0xb9c8ff:0xffd29b;text(28,178,first,2,state_color);text(28,198,second,2,state_color);
 if(!wifi_count)text(22,240,"TOQUE EM BUSCAR PARA COMECAR",1,0x9ba8bc);
 for(int row=0;row<6;row++){int i=wifi_offset+row;if(i>=wifi_count)break;int y=226+row*62;roundrect(20,y,320,53,11,0x192330);char label[25];snprintf(label,sizeof label,"%.24s",wifi_names[i]);text(32,y+12,label,2,0xeaf2ef);text(32,y+36,wifi_secure[i]?"COM SENHA":"ABERTA",1,0xb9c8ff);}
 roundrect(20,625,154,55,12,0x26334b);text(41,646,"ANTERIOR",2,0xb9c8ff);roundrect(186,625,154,55,12,0x26334b);text(211,646,"PROXIMA",2,0xb9c8ff);
 roundrect(20,715,320,60,12,0x3e292b);text(84,739,"DESCONECTAR",2,0xffc8b8);
}
static void wifi_tap(int x,int y){
 if(y>=65&&y<=108){if(x>=176&&x<=278)launch_network("scan");}
 else if(y>=226&&y<226+6*62){int row=(y-226)/62,index=wifi_offset+row;if(index<wifi_count&&(y-226)%62<53){snprintf(wifi_selected,sizeof wifi_selected,"%s",wifi_names[index]);wifi_selected_secure=wifi_secure[index];if(wifi_selected_secure)begin_dialog(3,"SENHA DO WIFI","");else wifi_submit_password("");}}
 else if(y>=625&&y<=680){if(x<180)wifi_offset=clamp_int(wifi_offset-6,0,wifi_count);else if(wifi_offset+6<wifi_count)wifi_offset+=6;}
 else if(y>=715&&y<=775)launch_network("disconnect");controls_dirty=1;
}
static void draw_audio_page(void){
 feature_back_button();text(22,130,"AUDIO",4,0xeaf2ef);roundrect(20,200,320,170,18,0x192330);char line[64];snprintf(line,sizeof line,"VOLUME %d%%",audio_volume);text(38,229,line,3,0xeaf2ef);
 text(38,288,audio_ready?"VOLUME FISICO DISPONIVEL":"DRIVER EM VERIFICACAO",1,audio_ready?0xb9c8ff:0xffc8b8);
 text(38,322,"ARQUIVOS WAV PCM",1,0x9ba8bc);
 roundrect(20,405,154,62,12,0x26334b);text(76,429,"-",2,0xb9c8ff);roundrect(186,405,154,62,12,0x26334b);text(242,429,"+",2,0xb9c8ff);
 roundrect(20,510,320,62,12,0x26334b);text(72,534,"TESTAR SOM",2,0xb9c8ff);
 text(22,620,audio_ready?"VOLUME NAO MUDA O BRILHO":"SOM AINDA NAO CONFIRMADO",1,0x9ba8bc);
}
static void audio_tap(int x,int y){if(y>=65&&y<=108&&x<130)page=0;else if(y>=405&&y<=467){if(audio_volume_change(x<180?-5:5)<0)show_notice("AUDIO AINDA INDISPONIVEL");}else if(y>=510&&y<=572){if(audio_ready)launch_feature("/lab/audio-player","--test","/tmp/audio-player.log",&audio_job);else show_notice("AGUARDANDO DRIVER DE AUDIO");}controls_dirty=1;}
static void draw_suspend_page(void){
 feature_back_button();text(22,130,"SUSPENSAO",4,0xeaf2ef);roundrect(20,200,320,220,18,0x192330);text(38,230,suspend_verified?"RETORNO VERIFICADO":"TESTE DE RETORNO",2,0xeaf2ef);text(38,285,"DESPERTAR PELO BOTAO LATERAL",1,0x9ba8bc);text(38,315,"RETORNO AUTOMATICO DE RESERVA",1,0x9ba8bc);text(38,350,"A CONEXAO USB PODE REINICIAR",1,0x9ba8bc);
 roundrect(20,475,320,65,16,0x26334b);text(54,500,"TESTAR POR 8S",2,0xb9c8ff);
}
static void suspend_tap(int x,int y){if(y>=65&&y<=108&&x<130)page=0;else if(y>=475&&y<=540){if(suspend_job>0)return;if(note_dirty)note_save();save_preferences();if(set_screen(0)==0&&launch_feature("/lab/suspend-probe","--test","/tmp/suspend.state",&suspend_job)<0)set_screen(1);}controls_dirty=1;}
