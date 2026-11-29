#include <stdio.h>
#include <string.h>
extern int PKCS5_PBKDF2_HMAC_SHA1(const char *,int,const unsigned char *,int,int,int,unsigned char *);
int main(void){char ssid[129]={0},pass[129]={0};unsigned char key[32]={0};int rc=1;
 if(!fgets(ssid,sizeof ssid,stdin)||!fgets(pass,sizeof pass,stdin))goto end;
 ssid[strcspn(ssid,"\r\n")]=0;pass[strcspn(pass,"\r\n")]=0;
 size_t n=strlen(pass),s=strlen(ssid);if(n<8||n>63||!s||s>32)goto end;
 if(PKCS5_PBKDF2_HMAC_SHA1(pass,(int)n,(const unsigned char *)ssid,(int)s,4096,32,key)!=1)goto end;
 for(int i=0;i<32;i++)printf("%02x",key[i]);putchar('\n');rc=0;
 end:memset(pass,0,sizeof pass);memset(key,0,sizeof key);return rc;
}
