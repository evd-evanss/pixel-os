#define _GNU_SOURCE
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <X11/keysym.h>
#include <X11/extensions/XTest.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <signal.h>
#define W 360
#define H 620
struct frame {uint32_t magic,width,height,sequence;uint32_t data[W*H];};
static Display *display;static char clipboard[2048];static Atom selection,utf8,targets;static int enter_pending=0;
static long long now_ms(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return (long long)t.tv_sec*1000+t.tv_nsec/1000000;}
static void key(KeySym sym,int pressed){KeyCode code=XKeysymToKeycode(display,sym);if(code)XTestFakeKeyEvent(display,code,pressed,CurrentTime);}
static void focus_browser(void){Window root=DefaultRootWindow(display),parent,*children=NULL;unsigned count=0;if(XQueryTree(display,root,&root,&parent,&children,&count)){for(unsigned i=count;i>0;i--){XWindowAttributes attr;if(XGetWindowAttributes(display,children[i-1],&attr)&&attr.map_state==IsViewable&&attr.width>=200&&attr.height>=200){XSetInputFocus(display,children[i-1],RevertToParent,CurrentTime);break;}}if(children)XFree(children);}}
static void chord(KeySym modifier,KeySym sym){focus_browser();key(modifier,1);key(sym,1);key(sym,0);key(modifier,0);XFlush(display);}
static void click(int x,int y,int button){XTestFakeMotionEvent(display,DefaultScreen(display),x,y,CurrentTime);XTestFakeButtonEvent(display,button,True,CurrentTime);XTestFakeButtonEvent(display,button,False,CurrentTime);XFlush(display);}
static void state(const char *s){FILE *f=fopen("/tmp/browser.state","w");if(f){fputs(s,f);fclose(f);}}
static void paste(Window owner,const char *text,int url){snprintf(clipboard,sizeof clipboard,"%s",text);XSetSelectionOwner(display,selection,owner,CurrentTime);if(url){chord(XK_Control_L,XK_l);usleep(50000);chord(XK_Control_L,XK_a);}chord(XK_Control_L,XK_v);enter_pending=url;}
static void selection_request(XSelectionRequestEvent *r){XEvent reply={0};reply.xselection.type=SelectionNotify;reply.xselection.display=display;reply.xselection.requestor=r->requestor;reply.xselection.selection=r->selection;reply.xselection.target=r->target;reply.xselection.time=r->time;reply.xselection.property=None;Atom property=r->property?r->property:r->target;
 if(r->target==targets){Atom supported[]={targets,utf8,XA_STRING};XChangeProperty(display,r->requestor,property,XA_ATOM,32,PropModeReplace,(unsigned char *)supported,3);reply.xselection.property=property;}
 else if(r->target==utf8||r->target==XA_STRING){XChangeProperty(display,r->requestor,property,r->target,8,PropModeReplace,(unsigned char *)clipboard,(int)strlen(clipboard));reply.xselection.property=property;}
 XSendEvent(display,r->requestor,False,0,&reply);XFlush(display);
}
int main(void){signal(SIGPIPE,SIG_IGN);display=XOpenDisplay(":0");if(!display){state("FALHA NA TELA DO NAVEGADOR");return 1;}Window root=DefaultRootWindow(display);Window owner=XCreateSimpleWindow(display,root,-1,-1,1,1,0,0,0);selection=XInternAtom(display,"CLIPBOARD",False);utf8=XInternAtom(display,"UTF8_STRING",False);targets=XInternAtom(display,"TARGETS",False);
 int fd=open("/tmp/browser.frame",O_RDWR|O_CREAT|O_NOFOLLOW,0600);if(fd<0||ftruncate(fd,sizeof(struct frame)))return 2;
 struct frame *frame=mmap(NULL,sizeof *frame,PROT_READ|PROT_WRITE,MAP_SHARED,fd,0);close(fd);if(frame==MAP_FAILED)return 3;frame->magic=0x57454231;frame->width=W;frame->height=H;
 unlink("/tmp/browser.control");if(mkfifo("/tmp/browser.control",0600))return 4;int input=open("/tmp/browser.control",O_RDWR|O_NONBLOCK);if(input<0)return 5;
 state("NAVEGADOR PRONTO");char buf[4096];size_t used=0;long long last_frame=0,enter_at=0,clear_at=0;
 for(;;){while(XPending(display)){XEvent event;XNextEvent(display,&event);if(event.type==SelectionRequest)selection_request(&event.xselectionrequest);}
 ssize_t n=read(input,buf+used,sizeof buf-1-used);if(n>0){used+=(size_t)n;buf[used]=0;char *line=buf,*end;
 while((end=strchr(line,'\n'))){*end=0;int x,y;if(sscanf(line,"C %d %d",&x,&y)==2){if(x>=0&&x<W&&y>=0&&y<H)click(x,y,1);}
 else if(sscanf(line,"S %d",&y)==1){if(y>12)y=12;if(y< -12)y=-12;for(int i=0;i<abs(y);i++)click(W/2,H/2,y>0?5:4);}
 else if(!strncmp(line,"U ",2)){paste(owner,line+2,1);enter_at=now_ms()+350;clear_at=now_ms()+2000;}
 else if(!strncmp(line,"T ",2)){paste(owner,line+2,0);clear_at=now_ms()+2000;}
 else if(!strcmp(line,"B"))chord(XK_Alt_L,XK_Left);
 else if(!strcmp(line,"R"))chord(XK_Control_L,XK_r);
 else if(!strcmp(line,"E")){key(XK_Return,1);key(XK_Return,0);XFlush(display);}
 line=end+1;}
 size_t left=used-(size_t)(line-buf);memmove(buf,line,left);used=left;if(used>=sizeof buf-1)used=0;
 }
 long long now=now_ms();if(enter_pending&&now>=enter_at){key(XK_Return,1);key(XK_Return,0);XFlush(display);enter_pending=0;}if(clear_at&&now>=clear_at){memset(clipboard,0,sizeof clipboard);clear_at=0;}
 if(now-last_frame>=300){XImage *image=XGetImage(display,root,0,0,W,H,AllPlanes,ZPixmap);if(image){frame->sequence++;__sync_synchronize();for(int y=0;y<H;y++)for(int x=0;x<W;x++)frame->data[y*W+x]=(uint32_t)XGetPixel(image,x,y)&0x00ffffff;__sync_synchronize();frame->sequence++;XDestroyImage(image);}last_frame=now;}
 usleep(20000);
 }
}
