#define PAGE_APPS 24
#define PAGE_BROWSER 20
#define PAGE_APPEARANCE 21
#define PAGE_UPDATE 22
#define PAGE_FILE_ACTIONS 23
static int theme_choice=0,wallpaper_choice=0,text_size_pct=100;
static int lock_enabled=1,device_locked=0,fold_enabled=1,cover_enabled=1,fold_closed=-1;
static uint32_t *wallpaper_pixels=NULL;
static int theme_bypass=0;
static char current_build[64]="Previa";
static uint32_t theme_color(uint32_t c){
 if(!theme_choice)return c;
 if(c==0xb9c8ff)return theme_choice==1?0x79dfbc:0xd4b5ff;
 if(c==0x101720)return theme_choice==1?0x0a1413:0x15121f;
 if(c==0x192330)return theme_choice==1?0x152725:0x241f34;
 if(c==0x26334b)return theme_choice==1?0x22413a:0x3a2d52;
 return c;
}
static int fold_screen_request(int on);
static int next_dialog_submit(int kind,const char *value);

static int system_update_busy(void);
static void execute_power_action(void);

static void record_navigation(int from,int to);
