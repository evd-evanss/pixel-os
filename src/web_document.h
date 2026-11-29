#define WEB_ROWS 1024
#define WEB_LINKS 64
struct web_line {int32_t link;char text[129];};
struct web_document {uint32_t magic,line_count,link_count;char urls[WEB_LINKS][513];struct web_line lines[WEB_ROWS];};
