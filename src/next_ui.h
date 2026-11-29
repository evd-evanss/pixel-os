static void draw_background(void){
 int logical_height=height*360/width;
 if(wallpaper_choice==3&&wallpaper_pixels){for(int y=0;y<height;y++)for(int x=0;x<width;x++)pixels[y*stride+x]=wallpaper_pixels[(y*880/height)*360+x*360/width]&0xffffff;return;}
 if(wallpaper_choice==1||wallpaper_choice==2){uint32_t top=wallpaper_choice==1?0x101f37:0x24152e,bottom=wallpaper_choice==1?0x184443:0x13253f;for(int y=0;y<height;y++){uint32_t c=blend_color(top,bottom,y*255/height);for(int x=0;x<width;x++)pixels[y*stride+x]=c;}return;}
 rect(0,0,360,logical_height,0x101720);
}
static void lock_clock(char *clock,size_t n,char *date,size_t dn){time_t now=time(NULL);struct tm tm;if(localtime_r(&now,&tm)){strftime(clock,n,"%H:%M",&tm);strftime(date,dn,"%d/%m/%Y",&tm);}else{snprintf(clock,n,"--:--");snprintf(date,dn,"--/--/----");}}
static void draw_lock_screen(void){
 char clock[32],date[32],line[64];lock_clock(clock,sizeof clock,date,sizeof date);text(42,200,clock,7,0xeaf2ef);text(110,292,date,2,0xb9c8ff);
 if(battery_valid)snprintf(line,sizeof line,"%d%%  %s",battery_pct,battery_status);else snprintf(line,sizeof line,"BATERIA INDISPONIVEL");text(45,365,line,1,0xeaf2ef);
 stroke(164,620,180,604,2,0xb9c8ff);stroke(180,604,196,620,2,0xb9c8ff);text(42,657,"Deslize para cima para abrir",1,0xeaf2ef);
 roundrect(110,723,140,50,14,0x26334b);text(128,741,"Energia",2,0xb9c8ff);
}
static void draw_browser_page(void){
 feature_back_button();roundrect(82,65,122,43,12,0x26334b);text(93,81,"Endereco",1,0xb9c8ff);roundrect(212,65,66,43,12,0x26334b);text(219,81,browser_reader_mode?"Layout":"Leitura",1,0xb9c8ff);
 text(10,118,browser_status,1,0x9ba8bc);
 int valid=browser_frame&&browser_frame->magic==0x57454231&&browser_frame->width==360&&browser_frame->height==620;
 if(browser_reader_mode){roundrect(0,140,360,620,0,0x192330);if(reader_document){for(int row=0;row<25;row++){int index=reader_offset+row;if(index>=(int)reader_document->line_count)break;text(12,146+row*24,reader_document->lines[index].text,2,reader_document->lines[index].link>=0?0xb9c8ff:0xeaf2ef);}}else{text(22,200,browser_status,1,0xeaf2ef);text(22,250,"Paginas simples, sem JavaScript.",1,0x9ba8bc);}}
 else if(valid){theme_bypass=1;for(int y=0;y<620;y++)for(int x=0;x<360;x++){uint32_t c=browser_frame->data[y*360+x];rect(x,140+y,1,1,c);}theme_bypass=0;}
 else{roundrect(20,180,320,300,18,0x192330);text(36,220,"Abrindo navegador...",1,0xeaf2ef);text(36,268,"HTML, imagens e HTTPS",1,0x9ba8bc);}
 const char *labels[]={"<","^","v",browser_reader_mode?"Buscar":"Teclas","R"};int starts[]={12,70,128,186,288},widths[]={50,50,50,94,60};
 for(int i=0;i<5;i++){roundrect(starts[i],780,widths[i],48,10,0x26334b);text(starts[i]+12,798,labels[i],1,0xb9c8ff);}
}
static void browser_tap(int x,int y){
 if(y>=65&&y<=108){if(x>=82&&x<=204)begin_dialog(11,"Endereco ou pesquisa",browser_url);else if(x>=212&&x<=278){browser_reader_mode=!browser_reader_mode;if(browser_reader_mode){if(!reader_document)browser_fetch_url(browser_url,0);}else browser_graphics_start();}}
 else if(y>=140&&y<760){if(browser_reader_mode){int row=(y-146)/24,index=reader_offset+row;if(reader_document&&row>=0&&index>=0&&index<(int)reader_document->line_count){int link=reader_document->lines[index].link;if(link>=0)browser_fetch_url(reader_document->urls[link],1);}}
 else{char command[64];snprintf(command,sizeof command,"C %d %d\n",x,y-140);browser_command(command);}}
 else if(y>=780&&y<=828){if(browser_reader_mode){if(x<65){if(web_history_index>0&&reader_job<=0){web_history_index--;browser_fetch_url(web_history[web_history_index],0);}}
 else if(x<184){int max=reader_document&&(int)reader_document->line_count>25?(int)reader_document->line_count-25:0;reader_offset=clamp_int(reader_offset+(x<125?-12:12),0,max);}
 else if(x<285)begin_dialog(11,"Endereco ou pesquisa",browser_url);else browser_fetch_url(browser_url,0);}
 else{if(x<65)browser_command("B\n");else if(x<125)browser_command("S -4\n");else if(x<184)browser_command("S 4\n");else if(x<285)begin_dialog(12,"Digitar na pagina","");else browser_command("R\n");}}controls_dirty=1;
}
static void draw_appearance(void){
 feature_back_button();text(22,125,"Aparencia",3,0xeaf2ef);
 roundrect(20,184,320,64,14,0x26334b);char theme[64];const char *themes[]={"Azul","Verde","Violeta"};snprintf(theme,sizeof theme,"Tema: %s",themes[theme_choice]);text(36,207,theme,2,0xb9c8ff);
 roundrect(20,264,320,64,14,0x26334b);text(36,287,"Papel de parede",2,0xb9c8ff);char line[64];snprintf(line,sizeof line,"Estilo %d de 4",wallpaper_choice+1);text(22,341,line,1,0x9ba8bc);
 roundrect(20,378,320,64,14,0x26334b);snprintf(line,sizeof line,"Tamanho do texto: %d%%",text_size_pct);text(36,402,line,1,0xb9c8ff);
 roundrect(20,462,320,64,14,0x26334b);text(36,487,"Escolher fonte",2,0xb9c8ff);
 roundrect(20,546,320,64,14,0x26334b);text(36,571,lock_enabled?"Bloqueio: ativado":"Bloqueio: desligado",1,0xb9c8ff);
 roundrect(20,630,320,64,14,0x26334b);text(36,655,fold_enabled?"Dobra: automatica":"Dobra: manual",1,0xb9c8ff);
 roundrect(20,714,320,64,14,0x26334b);text(36,739,cover_enabled?"Tela externa: ativada":"Tela externa: desligada",1,0xb9c8ff);
}
static void appearance_tap(int x,int y){
 if(y>=65&&y<=108&&x<130){page=0;return;}
 if(y>=184&&y<=248)theme_choice=(theme_choice+1)%3;
 else if(y>=264&&y<=328){wallpaper_choice=(wallpaper_choice+1)%4;if(wallpaper_choice==3){appearance_init();if(!wallpaper_pixels){wallpaper_choice=0;show_notice("IMPORTE UM PAPEL DE PAREDE PELO USB");}}}
 else if(y>=378&&y<=442)text_size_pct=text_size_pct==90?100:text_size_pct==100?110:90;
 else if(y>=462&&y<=526){font_refresh();page=PAGE_FONTS;}
 else if(y>=546&&y<=610)lock_enabled=!lock_enabled;
 else if(y>=630&&y<=694)fold_enabled=!fold_enabled;
 else if(y>=714&&y<=778)cover_enabled=!cover_enabled;
 prefs_changed();controls_dirty=1;
}
static void draw_file_actions(void){
 feature_back_button();text(22,125,"Arquivo",3,0xeaf2ef);char label[28];snprintf(label,sizeof label,"%.27s",file_action_name);text(22,176,label,1,0x9ba8bc);
 const char *labels[]={"Copiar","Mover","Renomear","Excluir para Lixeira"};for(int i=0;i<4;i++){int y=226+i*84;roundrect(20,y,320,64,14,0x26334b);text(36,y+24,labels[i],i==3?1:2,0xb9c8ff);}
 roundrect(20,574,320,42,12,0x26334b);text(36,589,"AIOS: copiar texto autorizado",1,0xb9c8ff);
 text(22,626,"Copiar/mover: abra a pasta de destino",1,0x9ba8bc);text(22,652,"e toque em Colar.",1,0x9ba8bc);text(22,704,"A Lixeira fica em Documentos.",1,0x9ba8bc);
}
static void file_actions_tap(int x,int y){
 if(y>=65&&y<=108&&x<130){page=2;return;}
 if(y>=574&&y<=616){aios_offer_document(file_action_path);return;}
 if(y>=226&&y<562&&(y-226)%84<64){int action=(y-226)/84;if(action<2){snprintf(file_clipboard,sizeof file_clipboard,"%s",file_action_path);file_clipboard_move=action==1;page=2;show_notice("ESCOLHA A PASTA E TOQUE EM COLAR");}
 else if(action==2)begin_dialog(10,"Novo nome",file_action_name);else files_trash();}controls_dirty=1;
}

static void draw_update_page(void){
 feature_back_button();text(22,125,"Atualizar",3,0xeaf2ef);text(22,164,current_build,1,0x9ba8bc);roundrect(20,190,320,175,18,0x192330);
 text(36,212,"Estado do pacote",1,0x9ba8bc);char first[27],second[27];snprintf(first,sizeof first,"%.26s",update_status);snprintf(second,sizeof second,"%.26s",strlen(update_status)>26?update_status+26:"");text(36,248,first,1,0xeaf2ef);text(36,276,second,1,0xeaf2ef);
 text(36,322,update_verified?"Pacote pronto para instalar":"Pacote assinado do Pixel OS",1,0xb9c8ff);
 roundrect(20,399,320,62,14,0x26334b);text(36,422,"Verificar pacote",2,0xb9c8ff);
 roundrect(20,483,320,62,14,update_verified?0x354563:0x192330);text(36,506,"Instalar atualizacao",1,update_verified?0xb9c8ff:0x9ba8bc);
 if(update_installed){roundrect(20,567,320,62,14,0x26334b);text(36,590,"Reiniciar sistema",2,0xb9c8ff);}
 text(22,663,"Copie IMG, META e SIG para a pasta",1,0x9ba8bc);text(22,689,"Documentos/Atualizacoes pelo USB.",1,0x9ba8bc);text(22,733,"Preferencias e documentos preservados.",1,0x9ba8bc);
}
static void update_tap(int x,int y){
 if(update_busy||aios_running){show_notice("AGUARDE A TAREFA ATUAL");return;}
 if(y>=65&&y<=108&&x<130)page=0;
 else if(y>=399&&y<=461)update_start(0);
 else if(y>=483&&y<=545)update_start(1);
 else if(update_installed&&y>=567&&y<=629){power_action=1;execute_power_action();}
 controls_dirty=1;
}
