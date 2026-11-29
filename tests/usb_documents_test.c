#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <assert.h>
static char docroot[1024];
#define DOC_ROOT docroot
#include "../src/usb_documents.h"
static void encode(const char *s,char *out){for(size_t i=0;i<strlen(s);i++)sprintf(out+i*2,"%02x",(unsigned char)s[i]);}
int main(void){char tmp[]="/tmp/flip-doc-test-XXXXXX",outside[]="/tmp/flip-doc-outside-XXXXXX";assert(mkdtemp(tmp)&&mkdtemp(outside));snprintf(docroot,sizeof docroot,"%s",tmp);
 char hex[1024],path[2048],cmd[4096];encode("Arquivo com espaço.txt",hex);assert(!doc_path(hex,path,sizeof path,1));snprintf(cmd,sizeof cmd,"docput %s 0 614140313233c3a7",hex);assert(doc_command(cmd));FILE *f=fopen(path,"r");assert(f);char content[64];assert(fgets(content,sizeof content,f));fclose(f);assert(!strcmp(content,"aA@123ç"));
 snprintf(cmd,sizeof cmd,"docget %s 0 1024",hex);assert(doc_command(cmd));snprintf(cmd,sizeof cmd,"docdone %s",hex);assert(doc_command(cmd));unlink(path);
 encode("vazio.txt",hex);snprintf(cmd,sizeof cmd,"docnew %s",hex);assert(doc_command(cmd));snprintf(path,sizeof path,"%s/vazio.txt",tmp);struct stat st;assert(!stat(path,&st)&&st.st_size==0);unlink(path);
 encode("../fora",hex);assert(doc_path(hex,path,sizeof path,1));snprintf(path,sizeof path,"%s/link",tmp);assert(!symlink(outside,path));encode("link/arquivo",hex);assert(doc_path(hex,path,sizeof path,1));unlink(path);
 assert(doc_path("610062",path,sizeof path,1));rmdir(tmp);rmdir(outside);puts("PASS: USB exact UTF8 bytes, empty file, listing-safe paths, traversal/NUL/symlink rejected");}
