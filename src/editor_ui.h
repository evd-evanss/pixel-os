static const char *keyboard_key(int row,int col){
 static const char *accent[3][10]={{"á","é","í","ó","ú","ã","õ","ç","â","ê"},{"à","ô","ü","Á","É","Í","Ó","Ú","Ã"},{"Õ","Ç","Â","Ê","À","Ô","Ü"}};
 static char key[2];const char *rows[3];
 if(keyboard_mode==3)return accent[row][col];
 if(keyboard_mode==1){rows[0]="1234567890";rows[1]=".,?!@#$%-";rows[2]="_:/+()=";}
 else if(keyboard_mode==2){rows[0]="&*()[]{}<>";rows[1]="_+=/\\|:;\"";rows[2]="'`~^$!?";}
 else{rows[0]="qwertyuiop";rows[1]="asdfghjkl";rows[2]="zxcvbnm";}
 key[0]=rows[row][col];if(keyboard_shift&&key[0]>='a'&&key[0]<='z')key[0]-=32;key[1]=0;return key;
}
static void keyboard_draw_key(int x,int y,int w,const char *label,int active){roundrect(x,y,w,43,7,active?0x386254:0x263a42);text(x+7,y+15,label,2,0xeaf2ef);}
static void draw_keyboard(void){
 rect(0,550,360,264,0x101f26);rect(12,550,336,1,0x30494c);
 const int counts[]={10,9,7},starts[]={8,25,59};
 for(int row=0;row<3;row++)for(int col=0;col<counts[row];col++)keyboard_draw_key(starts[row]+col*34,570+row*52,30,keyboard_key(row,col),0);
 keyboard_draw_key(8,674,45,keyboard_shift?"ABC":"abc",keyboard_shift);keyboard_draw_key(305,674,47,"DEL",0);
 keyboard_draw_key(8,726,52,keyboard_mode==0?"123":keyboard_mode==1?"#+=":keyboard_mode==2?"áç":"abc",0);
 keyboard_draw_key(66,726,160,"ESPACO",0);keyboard_draw_key(232,726,120,page==PAGE_NOTES?"ENTER":"OK",0);
 text(14,789,"TEXTO UTF8  .  TOQUE PARA DIGITAR",1,0x6e9190);
}
static int keyboard_tap(int x,int y){
 if(y<570||y>769)return 0;
 if(y>=726){if(x<62)keyboard_mode=(keyboard_mode+1)%4;else if(x<228)keyboard_add(" ");else keyboard_submit();controls_dirty=1;return 1;}
 int row=(y-570)/52;if(row>2||(y-570)%52>43)return 1;
 if(row==2&&x<55){keyboard_shift=!keyboard_shift;controls_dirty=1;return 1;}
 if(row==2&&x>=303){keyboard_delete();return 1;}
 const int starts[]={8,25,59},counts[]={10,9,7};int col=(x-starts[row])/34;
 if(x>=starts[row]&&col>=0&&col<counts[row]&&(x-starts[row])%34<=30)keyboard_add(keyboard_key(row,col));
 return 1;
}
static void draw_note_lines(void){
 const char *lines[512];int count=1,columns=0;lines[0]=note_text;
 for(const char *p=note_text;*p&&count<512;p++){
  if(((unsigned char)*p&0xc0)==0x80)continue;
  if(*p=='\n'){lines[count++]=p+1;columns=0;}
  else if(++columns>24){lines[count++]=p;columns=1;}
 }
 int first=count>13?count-13:0,y=186;
 for(int i=first;i<count&&y<492;i++,y+=23){
  const char *a=lines[i],*b=i+1<count?lines[i+1]:note_text+strlen(note_text);char line[128];size_t n=(size_t)(b-a);if(n>=sizeof line)n=sizeof line-1;memcpy(line,a,n);line[n]=0;line[strcspn(line,"\r\n")]=0;text(34,y,line,2,0xeaf2ef);
 }
}
static void draw_notes_page(void){
 roundrect(184,65,94,43,12,0x26334b);text(195,81,"SALVAR",2,0xb9c8ff);
 text(22,131,note_name,2,0xeaf2ef);rect(20,160,320,1,0x30494c);
 roundrect(20,175,320,327,12,0x192330);draw_note_lines();
 char line[64];snprintf(line,sizeof line,"%zu BYTES  .  %s",strlen(note_text),note_dirty?"NAO SALVO":storage_available?"DOCUMENTO LOCAL":"SESSAO EM RAM");text(22,519,line,1,note_dirty?0xffd29b:0x9ba8bc);draw_keyboard();
}
static void draw_input_page(void){
 text(22,125,dialog_title,2,0xeaf2ef);roundrect(20,150,320,170,16,0x192330);
 char visible[129];if(dialog_kind==3&&!password_visible){size_t n=0;for(const unsigned char *p=(const unsigned char *)dialog_text;*p;p++)if((*p&0xc0)!=0x80)n++;if(n>sizeof visible-1)n=sizeof visible-1;memset(visible,'*',n);visible[n]=0;}else snprintf(visible,sizeof visible,"%s",dialog_text);
 size_t length=strlen(visible);const char *tail=visible+(length>24?length-24:0);while(*tail&&((unsigned char)*tail&0xc0)==0x80)tail++;text(36,195,tail,2,0xeaf2ef);
 if(dialog_kind==3){roundrect(36,256,248,42,10,0x26334b);text(48,271,password_visible?"Ocultar senha":"Mostrar senha",1,0xb9c8ff);}else text(36,275,"NOME SEM BARRAS",1,0x9ba8bc);
 roundrect(20,363,154,60,12,0x26334b);text(35,387,"CANCELAR",2,0xb9c8ff);roundrect(186,363,154,60,12,0x386254);text(238,387,"OK",2,0xeaf2ef);draw_keyboard();
}
static void editor_tap(int x,int y){
 if(page==PAGE_INPUT&&dialog_kind==3&&x>=36&&x<=284&&y>=256&&y<=298){password_visible=!password_visible;controls_dirty=1;return;}
 if(page==PAGE_NOTES){
  if(y>=65&&y<=108){if(x>=184&&x<=278)note_save();controls_dirty=1;return;}
  if(y>=121&&y<=158){begin_dialog(1,"NOME DO TEXTO",note_name);return;}
 }else if(page==PAGE_INPUT&&y>=363&&y<=423){if(x<180){memset(dialog_text,0,sizeof dialog_text);page=dialog_return;}else keyboard_submit();controls_dirty=1;return;}
 keyboard_tap(x,y);
}
