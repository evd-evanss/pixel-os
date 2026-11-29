#define _GNU_SOURCE
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>
#include "web_document.h"
static struct web_document doc={.magic=0x57524431};static char line[129];static size_t used=0;static int cols=0,link=-1,space=0;
static void flush_line(void){if(used&&doc.line_count<WEB_ROWS){line[used]=0;doc.lines[doc.line_count].link=link;memcpy(doc.lines[doc.line_count++].text,line,used+1);}used=0;cols=0;space=0;}
static void wrap_line(void){size_t split=used;while(split&&line[split-1]!=' ')split--;if(!split){flush_line();return;}char rest[129];size_t count=used-split;memcpy(rest,line+split,count);used=split-1;flush_line();memcpy(line,rest,count);used=count;cols=0;for(size_t j=0;j<count;j++)if(((unsigned char)line[j]&0xc0)!=0x80)cols++;}
static void append(const char *s,int n){if(n==1&&isspace((unsigned char)*s)){space=used>0;return;}if(space&&used){if(cols>=25)flush_line();else{line[used++]=' ';cols++;}}space=0;if(cols>=26||used+(size_t)n>=sizeof line)wrap_line();if(doc.line_count>=WEB_ROWS)return;memcpy(line+used,s,(size_t)n);used+=(size_t)n;cols++;}
static int codepoint(unsigned cp,char out[4]){if(cp==160)cp=' ';if(cp<32||cp>0x10ffff||(cp>=0xd800&&cp<=0xdfff))cp='?';if(cp<128){out[0]=(char)cp;return 1;}if(cp<2048){out[0]=(char)(0xc0|(cp>>6));out[1]=(char)(0x80|(cp&63));return 2;}if(cp<65536){out[0]=(char)(0xe0|(cp>>12));out[1]=(char)(0x80|((cp>>6)&63));out[2]=(char)(0x80|(cp&63));return 3;}out[0]=(char)(0xf0|(cp>>18));out[1]=(char)(0x80|((cp>>12)&63));out[2]=(char)(0x80|((cp>>6)&63));out[3]=(char)(0x80|(cp&63));return 4;}
static int entity(const char *s,unsigned *cp){const char *end=strchr(s,';');if(!end||end-s>14)return 0;char name[16];size_t n=(size_t)(end-s-1);memcpy(name,s+1,n);name[n]=0;
 if(name[0]=='#'){char *tail;unsigned long value=strtoul(name+(name[1]=='x'||name[1]=='X'?2:1),&tail,name[1]=='x'||name[1]=='X'?16:10);if(*tail)return 0;*cp=(unsigned)value;}
 else{const char *names[]={"amp","lt","gt","quot","apos","nbsp","aacute","eacute","iacute","oacute","uacute","atilde","otilde","ccedil"};const unsigned values[]={38,60,62,34,39,160,225,233,237,243,250,227,245,231};int found=0;for(unsigned i=0;i<sizeof values/sizeof values[0];i++)if(!strcmp(name,names[i])){*cp=values[i];found=1;break;}if(!found)return 0;}return (int)(end-s+1);}
static void resolve_url(const char *base,const char *href,char out[513]){out[0]=0;if(!*href||href[0]=='#'||strchr(href,'\n')||strchr(href,'\r'))return;if(!strncasecmp(href,"http://",7)||!strncasecmp(href,"https://",8)){snprintf(out,513,"%.512s",href);return;}if(strchr(href,':'))return;const char *scheme=strstr(base,"://");if(!scheme)return;
 if(!strncmp(href,"//",2)){snprintf(out,513,"%.*s:%s",(int)(scheme-base),base,href);return;}
 const char *path=strchr(scheme+3,'/');size_t host=path?(size_t)(path-base):strlen(base);
 if(href[0]=='/'){snprintf(out,513,"%.*s%s",(int)host,base,href);return;}
 char clean[513];snprintf(clean,sizeof clean,"%.512s",base);char *query=strchr(clean,'?');if(query)*query=0;char *hash=strchr(clean,'#');if(hash)*hash=0;
 if(href[0]=='?'){snprintf(out,513,"%s%s",clean,href);return;}
 char *slash=strrchr(clean,'/');if(!slash||slash<clean+host)snprintf(out,513,"%.*s/%s",(int)host,base,href);else{slash[1]=0;snprintf(out,513,"%s%s",clean,href);}
}
static int anchor(const char *tag,const char *base){const char *p=tag;while(*p){if(!strncasecmp(p,"href",4)&&(p==tag||isspace((unsigned char)p[-1]))){p+=4;while(isspace((unsigned char)*p))p++;if(*p++!='=')continue;while(isspace((unsigned char)*p))p++;char quote=*p=='\''||*p=='"'?*p++:0;char value[513];size_t n=0;while(*p&&n<512&&(quote?*p!=quote:!isspace((unsigned char)*p)&&*p!='>')){if(*p=='&'){unsigned cp;int len=entity(p,&cp);if(len&&cp<128){value[n++]=(char)cp;p+=len;continue;}}value[n++]=*p++;}value[n]=0;char url[513];resolve_url(base,value,url);if(!url[0]||doc.link_count>=WEB_LINKS)return -1;unsigned index=doc.link_count++;snprintf(doc.urls[index],513,"%s",url);return (int)index;}p++;}return -1;}
int main(int argc,char **argv){if(argc!=4)return 1;FILE *f=fopen(argv[1],"rb");if(!f)return 2;if(fseek(f,0,SEEK_END))return 2;long size=ftell(f);if(size<0||size>2097152)return 2;rewind(f);char *html=calloc((size_t)size+1,1);if(!html)return 2;size_t n=fread(html,1,(size_t)size,f);fclose(f);html[n]=0;
 int skip=0;const char *p=html;
 while(*p&&doc.line_count<WEB_ROWS){if(*p=='<'){if(!strncmp(p,"<!--",4)){const char *end=strstr(p+4,"-->");p=end?end+3:p+strlen(p);continue;}const char *end=strchr(p,'>');if(!end)break;char tag[1024];size_t len=(size_t)(end-p-1);if(len>=sizeof tag)len=sizeof tag-1;memcpy(tag,p+1,len);tag[len]=0;char name[32];size_t k=0;while(tag[k]&&!isspace((unsigned char)tag[k])&&tag[k]!='/'&&k<31){name[k]=(char)tolower((unsigned char)tag[k]);k++;}name[k]=0;
 if(!strncasecmp(tag,"/script",7)||!strncasecmp(tag,"/style",6)||!strncasecmp(tag,"/head",5))skip=0;
 else if(!strcmp(name,"script")||!strcmp(name,"style")||!strcmp(name,"head"))skip=1;
 if(!skip){if(tag[0]=='/'&&!strncasecmp(tag+1,"a",1)&&(tag[2]==0||isspace((unsigned char)tag[2]))){flush_line();link=-1;}
 else if(!strcmp(name,"a")){flush_line();link=anchor(tag,argv[2]);}
 else if(!strcmp(name,"br")||!strcmp(name,"p")||!strcmp(name,"div")||!strcmp(name,"li")||!strcmp(name,"h1")||!strcmp(name,"h2")||!strcmp(name,"h3")||!strncasecmp(tag,"/p",2)||!strncasecmp(tag,"/div",4)||!strncasecmp(tag,"/h",2))flush_line();}
 p=end+1;continue;}
 if(skip){p++;continue;}if(*p=='&'){unsigned cp;int len=entity(p,&cp);if(len){char out[4];int bytes=codepoint(cp,out);append(out,bytes);p+=len;continue;}}
 unsigned char c=(unsigned char)*p;int bytes=c>=0xf0?4:c>=0xe0?3:c>=0xc0?2:1;for(int i=1;i<bytes;i++)if(!p[i]||((unsigned char)p[i]&0xc0)!=0x80){bytes=1;break;}append(p,bytes);p+=bytes;
 }
 flush_line();free(html);if(!doc.line_count){link=-1;const char *message="Esta pagina nao tem texto legivel neste modo.";while(*message)append(message++,1);flush_line();}
 f=fopen(argv[3],"wb");if(!f)return 3;int ok=fwrite(&doc,1,sizeof doc,f)==sizeof doc;fclose(f);return ok?0:3;}
