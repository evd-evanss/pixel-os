static void draw_battery_icon(int x,int y,int pct){
 rect(x,y,21,10,0x819e9b);rect(x+21,y+3,2,4,0x819e9b);rect(x+2,y+2,17,6,0x101720);
 if(pct>=0)rect(x+2,y+2,17*pct/100,6,pct<=15?0xffb69e:0xb9c8ff);
}
static void draw_wifi_icon(void){
 uint32_t color=wifi_link==3?0xb9c8ff:(wifi_link==1||wifi_link==2)?0xffd29b:0x6e8588;
 arc_icon(34,30,12,15,21,color);arc_icon(34,30,7,15,21,color);roundrect(32,28,4,4,2,color);
 if(wifi_link==0)stroke(24,14,44,34,1.5f,0xffb69e);
}
static void draw_status(void){
 draw_wifi_icon();
 roundrect(205,10,135,29,10,0x20373c);
 char line[24];snprintf(line,sizeof line,"%d%%",battery_pct);if(!battery_valid)snprintf(line,sizeof line,"--");
 draw_battery_icon(218,19,battery_pct);text(248,20,line,1,0xeaf2ef);
 if(battery_charging){stroke(291,14,286,23,1.6f,0x75d9b0);stroke(286,23,293,23,1.6f,0x75d9b0);stroke(293,23,288,32,1.6f,0x75d9b0);}
 rect(311,18,15,2,0xb9c8ff);rect(311,23,15,2,0xb9c8ff);rect(311,28,15,2,0xb9c8ff);
}
static void draw_control_center(void){
 char line[64];text(22,130,"Controle",3,0xeaf2ef);
 roundrect(20,175,320,165,18,0x192330);text(38,197,"BRILHO",2,0xeaf2ef);
 snprintf(line,sizeof line,"%d%%",brightness_pct);text(251,198,line,2,0xb9c8ff);
 text(38,234,panel_error?"CONTROLE INDISPONIVEL":"DESLIZE PARA AJUSTAR",1,panel_error?0xffb69e:0x9ba8bc);
 roundrect(38,278,284,10,5,0x30494c);roundrect(38,278,284*brightness_pct/100,10,5,0xb9c8ff);
 int thumb=38+284*brightness_pct/100;roundrect(thumb-8,269,16,28,8,0xdaf5e8);
 text(38,311,eco?"ECONOMIA LIMITA A 35%":"MINIMO 5%   MAXIMO 100%",1,0x9ba8bc);
 roundrect(20,358,154,105,16,eco?0x224a40:0x192330);text(34,382,"ECONOMIA",2,0xeaf2ef);text(34,420,eco?"ATIVA":"DESATIVADA",1,0xb9c8ff);
 roundrect(186,358,154,105,16,0x192330);text(200,382,"BATERIA",2,0xeaf2ef);
 snprintf(line,sizeof line,"%d%%  %s",battery_pct,battery_charging?"CARGA":"EM USO");if(!battery_valid)snprintf(line,sizeof line,"INDISPONIVEL");text(200,420,line,1,0xb9c8ff);
 roundrect(20,478,154,105,16,0x192330);text(34,502,"TELA",2,0xeaf2ef);text(34,540,"APAGAR AGORA",1,0xb9c8ff);
 roundrect(186,478,154,105,16,0x192330);text(200,502,"TEMPO",2,0xeaf2ef);
 if(effective_timeout())snprintf(line,sizeof line,"%d SEGUNDOS",effective_timeout());else snprintf(line,sizeof line,"SEMPRE ACESA");text(200,540,line,1,0xb9c8ff);
 text(22,612,"BRILHO SOMENTE PELO CONTROLE",1,0x9ba8bc);
 text(22,634,"LATERAL APAGA E ACENDE",1,0x9ba8bc);
 text(22,656,"SEGURE PARA ABRIR ENERGIA",1,0x9ba8bc);
 text(22,690,eco?"ECONOMIA REDUZ BRILHO E TEMPO":"SEM ALTERAR A CARGA DA BATERIA",1,0x6e9190);
 
}
#include "battery_ui.h"
static void draw_power_page(void){
 text(22,130,"Energia",3,0xeaf2ef);
 roundrect(20,175,320,77,16,0x26334b);text(36,190,"Bateria",2,0xb9c8ff);char summary[64];if(battery_valid)snprintf(summary,sizeof summary,"%d%% - %s",battery_pct,battery_status);else snprintf(summary,sizeof summary,"LEITURA INDISPONIVEL");text(36,225,summary,1,0xeaf2ef);
 const char *labels[]={"APAGAR TELA","REINICIAR","MODO DOWNLOAD","DESLIGAR"};
 for(int i=0;i<4;i++){int y=270+i*68;roundrect(20,y,320,58,14,i==3?0x3e292b:0x192330);text(38,y+21,labels[i],2,i==3?0xffc8b8:0xeaf2ef);}
 roundrect(20,566,320,44,10,0x26334b);text(76,581,"SUSPENSAO",2,0xb9c8ff);
 
 text(22,750,"REINICIO FORCADO PRESERVADO",1,0x9ba8bc);
}
static void draw_power_confirmation(void){
 const char *names[]={"","REINICIAR","MODO DOWNLOAD","DESLIGAR"};
 text(22,130,"Confirmar",3,0xeaf2ef);roundrect(20,190,320,245,18,0x192330);
 text(38,223,names[clamp_int(power_action,1,3)],2,0xeaf2ef);
 text(38,270,"A SESSAO ATUAL SERA ENCERRADA",1,0x9ba8bc);
 text(38,298,"DOWNLOAD PERMITE RESTAURAR",1,0x9ba8bc);
 roundrect(34,349,292,58,12,0x3c6959);text(87,371,"CONFIRMAR",2,0xeaf2ef);
 roundrect(20,475,320,62,16,0x26334b);text(122,499,"CANCELAR",2,0xb9c8ff);
}
