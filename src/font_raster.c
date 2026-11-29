#define _GNU_SOURCE
#include <ft2build.h>
#include FT_FREETYPE_H
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/resource.h>
#include <string.h>
int main(int argc,char **argv){
 if(argc!=3)return 2;
 struct rlimit cpu={4,4},mem={192*1024*1024,192*1024*1024};setrlimit(RLIMIT_CPU,&cpu);setrlimit(RLIMIT_AS,&mem);
 int fd=open(argv[1],O_RDONLY|O_NOFOLLOW|O_CLOEXEC);struct stat st;
 if(fd<0||fstat(fd,&st)||!S_ISREG(st.st_mode)||st.st_size<12||st.st_size>16*1024*1024){if(fd>=0)close(fd);return 3;}
 unsigned char *input=malloc((size_t)st.st_size);if(!input){close(fd);return 4;}
 size_t done=0;while(done<(size_t)st.st_size){ssize_t n=read(fd,input+done,(size_t)st.st_size-done);if(n<=0){free(input);close(fd);return 4;}done+=(size_t)n;}close(fd);
 FT_Library lib;FT_Face face;if(FT_Init_FreeType(&lib)){free(input);return 5;}
 if(FT_New_Memory_Face(lib,input,(FT_Long)st.st_size,0,&face)){FT_Done_FreeType(lib);free(input);return 6;}
 if(!FT_IS_SCALABLE(face)||FT_Select_Charmap(face,FT_ENCODING_UNICODE)||FT_Set_Pixel_Sizes(face,0,42)){FT_Done_Face(face);FT_Done_FreeType(lib);free(input);return 7;}
 unsigned char advance[191]={0};unsigned char *atlas=calloc(191,48*60);int found=0;
 if(!atlas)return 8;
 for(int i=0;i<191;i++){
  unsigned cp=i<95?(unsigned)i+32:(unsigned)i-95+160;
  FT_UInt glyph=FT_Get_Char_Index(face,cp);if(glyph)found++;
  if(FT_Load_Glyph(face,glyph,FT_LOAD_DEFAULT)||FT_Render_Glyph(face->glyph,FT_RENDER_MODE_NORMAL)){free(atlas);return 9;}
  FT_GlyphSlot g=face->glyph;int a=(int)((g->advance.x+32)/64);advance[i]=(unsigned char)(a<1?1:a>47?47:a);
  FT_Bitmap *b=&g->bitmap;if(b->pixel_mode!=FT_PIXEL_MODE_GRAY&&b->rows){free(atlas);return 10;}
  for(unsigned y=0;y<b->rows;y++)for(unsigned x=0;x<b->width;x++){
   int dx=g->bitmap_left+(int)x,dy=32-g->bitmap_top+(int)y;if(dx<0||dx>=48||dy<0||dy>=60)continue;
   const unsigned char *row=b->pitch>=0?b->buffer+y*b->pitch:b->buffer+(b->rows-1-y)*(-b->pitch);
   atlas[i*48*60+dy*48+dx]=row[x];
  }
 }
 int result=11;
 if(found>=80){int out=open(argv[2],O_WRONLY|O_CREAT|O_TRUNC|O_NOFOLLOW,0600);if(out>=0){FILE *f=fdopen(out,"wb");if(f){if(fwrite("FPF1",1,4,f)==4&&fwrite(advance,1,191,f)==191&&fwrite(atlas,48*60,191,f)==191&&fflush(f)==0&&fsync(out)==0)result=0;fclose(f);}else close(out);}}
 free(atlas);FT_Done_Face(face);FT_Done_FreeType(lib);free(input);return result;
}
