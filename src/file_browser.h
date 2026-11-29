#define FILE_ITEMS_MAX 256
#define FILE_VISIBLE_ROWS 9
struct file_item{char name[256];int directory;};
static struct file_item file_items[FILE_ITEMS_MAX];
static int file_count=0,file_selected=0,file_offset=0,files_loaded=0;
static char file_path[512]="/";
static int file_item_compare(const void *a,const void *b){
 const struct file_item *x=a,*y=b;
 if(x->directory!=y->directory)return y->directory-x->directory;
 return strcmp(x->name,y->name);
}
static void files_load(void){
 DIR *d=opendir(file_path);struct dirent *e;file_count=0;
 if(!d){show_notice("PASTA INDISPONIVEL");files_loaded=1;return;}
 while((e=readdir(d))&&file_count<FILE_ITEMS_MAX){
  if(e->d_name[0]=='.')continue;
  struct file_item *item=&file_items[file_count];snprintf(item->name,sizeof item->name,"%s",e->d_name);
  struct stat st;char path[1024];snprintf(path,sizeof path,"%s%s%s",file_path,strcmp(file_path,"/")?"/":"",item->name);
  item->directory=stat(path,&st)==0&&S_ISDIR(st.st_mode);file_count++;
 }closedir(d);qsort(file_items,(size_t)file_count,sizeof file_items[0],file_item_compare);
 file_selected=clamp_int(file_selected,0,file_count?file_count-1:0);file_offset=0;files_loaded=1;
}
static void files_step(int delta){
 if(!files_loaded)files_load();if(!file_count)return;
 file_selected=clamp_int(file_selected+delta,0,file_count-1);
 if(file_selected<file_offset)file_offset=file_selected;
 if(file_selected>=file_offset+FILE_VISIBLE_ROWS)file_offset=file_selected-FILE_VISIBLE_ROWS+1;
 controls_dirty=1;
#ifndef LAB_PREVIEW
 fprintf(stderr,"FILES selected=%d offset=%d\n",file_selected,file_offset);
#endif
}
static void files_parent(void){
 if(!strcmp(file_path,"/"))return;
 char *slash=strrchr(file_path,'/');if(slash==file_path)file_path[1]=0;else if(slash)*slash=0;
 file_selected=0;files_loaded=0;files_load();controls_dirty=1;
}
static void refresh_file_listing(void){files_loaded=0;controls_dirty=1;}
static void files_open(int row){
 if(!files_loaded)files_load();int index=file_offset+row;if(index<0||index>=file_count)return;
 file_selected=index;
 if(file_items[index].directory){
  size_t used=strlen(file_path),extra=strlen(file_items[index].name)+(used>1?1:0);
  if(used+extra>=sizeof file_path){show_notice("CAMINHO MUITO LONGO");return;}
  if(used>1)strcat(file_path,"/");strcat(file_path,file_items[index].name);
  file_selected=0;files_loaded=0;files_load();
 }else{char path[1024];snprintf(path,sizeof path,"%s%s%s",file_path,strcmp(file_path,"/")?"/":"",file_items[index].name);open_note_file(path);}
 controls_dirty=1;
}
static void draw_files(void){
 if(!files_loaded)files_load();
 char path_label[49];snprintf(path_label,sizeof path_label,"%.48s",file_path);
 for(char *p=path_label;*p;p++)if(*p>='a'&&*p<='z')*p-=32;
 text(22,158,path_label,1,0x8ea9a8);
 roundrect(20,178,320,340,18,0x17252b);
 if(!file_count)text(36,215,"PASTA VAZIA",2,0x8ea9a8);
 for(int row=0;row<FILE_VISIBLE_ROWS;row++){
  int index=file_offset+row;if(index>=file_count)break;int y=194+row*33;
  if(index==file_selected)roundrect(28,y-4,304,31,7,0x29484a);
  char label[23];snprintf(label,sizeof label,"%.21s",file_items[index].name);
  for(char *p=label;*p;p++)if(*p>='a'&&*p<='z')*p-=32;
  text(38,y+4,label,2,index==file_selected?0x75e0c1:0xeaf2ef);
  if(file_items[index].directory)text(304,y+7,"D",1,0x8ea9a8);
 }
 text(22,529,"VOLUME: ANTERIOR E PROXIMO",1,0x8ea9a8);
 
 roundrect(20,555,154,60,12,0x26334b);text(35,579,"NOVO TEXTO",2,0xb9c8ff);roundrect(186,555,154,60,12,0x26334b);text(196,579,"NOVA PASTA",2,0xb9c8ff);
 roundrect(20,635,154,50,12,0x26334b);text(35,653,"Opcoes",2,0xb9c8ff);roundrect(186,635,154,50,12,0x26334b);text(210,653,"Colar",2,0xb9c8ff);
}
