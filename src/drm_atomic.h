static uint32_t prop_id(uint32_t object,uint32_t type,const char *name,uint64_t *value){
 struct drm_mode_obj_get_properties req={.obj_id=object,.obj_type=type};
 if(ioctl(drmfd,DRM_IOCTL_MODE_OBJ_GETPROPERTIES,&req)<0||req.count_props>256)return 0;
 uint32_t ids[256];uint64_t vals[256];req.props_ptr=(uintptr_t)ids;req.prop_values_ptr=(uintptr_t)vals;
 if(ioctl(drmfd,DRM_IOCTL_MODE_OBJ_GETPROPERTIES,&req)<0)return 0;
 for(unsigned i=0;i<req.count_props;i++){
  struct drm_mode_get_property p={.prop_id=ids[i]};
  if(ioctl(drmfd,DRM_IOCTL_MODE_GETPROPERTY,&p)==0&&!strcmp(p.name,name)){if(value)*value=vals[i];return ids[i];}
 }return 0;
}
static uint32_t plane=0,blob=0;
static int reset_done=0;
static int atomic_power_off(void){
 if(!plane)return -1;
 uint32_t objects[]={connector_id,crtc_id,plane};uint32_t counts[]={1,2,2};uint64_t vals[]={0,0,0,0,0};
 uint32_t props[]={prop_id(connector_id,DRM_MODE_OBJECT_CONNECTOR,"CRTC_ID",NULL),prop_id(crtc_id,DRM_MODE_OBJECT_CRTC,"ACTIVE",NULL),prop_id(crtc_id,DRM_MODE_OBJECT_CRTC,"MODE_ID",NULL),prop_id(plane,DRM_MODE_OBJECT_PLANE,"FB_ID",NULL),prop_id(plane,DRM_MODE_OBJECT_PLANE,"CRTC_ID",NULL)};
 for(unsigned i=0;i<5;i++)if(!props[i])return -1;
 struct drm_mode_atomic off={.flags=DRM_MODE_ATOMIC_ALLOW_MODESET,.count_objs=3,.objs_ptr=(uintptr_t)objects,.count_props_ptr=(uintptr_t)counts,.props_ptr=(uintptr_t)props,.prop_values_ptr=(uintptr_t)vals};
 if(ioctl(drmfd,DRM_IOCTL_MODE_ATOMIC,&off)<0){perror("ATOMIC PANEL OFF");return -1;}
 fprintf(stderr,"ATOMIC PANEL OFF OK\n");return 0;
}
static int atomic_present(void){
 if(!plane){
  struct drm_set_client_cap cap={.capability=DRM_CLIENT_CAP_ATOMIC,.value=1};
  if(ioctl(drmfd,DRM_IOCTL_SET_CLIENT_CAP,&cap)<0){perror("ATOMIC CAP");return -1;}
  struct drm_mode_get_plane_res res={0};
  if(ioctl(drmfd,DRM_IOCTL_MODE_GETPLANERESOURCES,&res)<0||res.count_planes>64)return -1;
  uint32_t planes[64];res.plane_id_ptr=(uintptr_t)planes;
  if(ioctl(drmfd,DRM_IOCTL_MODE_GETPLANERESOURCES,&res)<0)return -1;
  struct drm_mode_card_res cards={0};ioctl(drmfd,DRM_IOCTL_MODE_GETRESOURCES,&cards);if(cards.count_crtcs>32)return -1;
  uint32_t crtcs[32],cons[64],enc[64],fbs[64];if(cards.count_connectors>64||cards.count_encoders>64||cards.count_fbs>64)return -1;
  cards.crtc_id_ptr=(uintptr_t)crtcs;cards.connector_id_ptr=(uintptr_t)cons;cards.encoder_id_ptr=(uintptr_t)enc;cards.fb_id_ptr=(uintptr_t)fbs;
  if(ioctl(drmfd,DRM_IOCTL_MODE_GETRESOURCES,&cards)<0)return -1;
  unsigned index=0;while(index<cards.count_crtcs&&crtcs[index]!=crtc_id)index++;
  if(index>=cards.count_crtcs)return -1;
  for(unsigned i=0;i<res.count_planes;i++){
   struct drm_mode_get_plane p={.plane_id=planes[i]};uint64_t type=0;
   if(ioctl(drmfd,DRM_IOCTL_MODE_GETPLANE,&p)<0||!(p.possible_crtcs&(1u<<index)))continue;
   prop_id(p.plane_id,DRM_MODE_OBJECT_PLANE,"type",&type);
   if(type==1){plane=p.plane_id;break;}
  }
  if(!plane){fprintf(stderr,"Nenhum plano primario compativel\n");return -1;}
  struct drm_mode_create_blob req={.data=(uintptr_t)&mode,.length=sizeof mode};
  if(ioctl(drmfd,DRM_IOCTL_MODE_CREATEPROPBLOB,&req)<0)return -1;blob=req.blob_id;
 }
 if(!reset_done){atomic_power_off();usleep(500000);reset_done=1;}
 uint32_t objects[]={connector_id,crtc_id,plane};uint32_t counts[]={1,2,10};uint32_t props[13];
 uint64_t vals[]={crtc_id,blob,1,fb_id,crtc_id,0,0,(uint64_t)width<<16,(uint64_t)height<<16,0,0,width,height};
 const char *names[]={"CRTC_ID","MODE_ID","ACTIVE","FB_ID","CRTC_ID","SRC_X","SRC_Y","SRC_W","SRC_H","CRTC_X","CRTC_Y","CRTC_W","CRTC_H"};
 for(unsigned i=0;i<13;i++){
  unsigned obj=i<1?0:i<3?1:2;uint32_t type=obj==0?DRM_MODE_OBJECT_CONNECTOR:obj==1?DRM_MODE_OBJECT_CRTC:DRM_MODE_OBJECT_PLANE;
  props[i]=prop_id(objects[obj],type,names[i],NULL);if(!props[i]){fprintf(stderr,"Propriedade ausente %s\n",names[i]);return -1;}
 }
 struct drm_mode_atomic req={.flags=DRM_MODE_ATOMIC_ALLOW_MODESET,.count_objs=3,.objs_ptr=(uintptr_t)objects,.count_props_ptr=(uintptr_t)counts,.props_ptr=(uintptr_t)props,.prop_values_ptr=(uintptr_t)vals};
 req.flags|=DRM_MODE_ATOMIC_TEST_ONLY;
 if(ioctl(drmfd,DRM_IOCTL_MODE_ATOMIC,&req)<0){perror("ATOMIC TEST");return -1;}
 req.flags=DRM_MODE_ATOMIC_ALLOW_MODESET;
 if(ioctl(drmfd,DRM_IOCTL_MODE_ATOMIC,&req)<0){perror("ATOMIC COMMIT");return -1;}
 fprintf(stderr,"ATOMIC COMMIT OK plane=%u crtc=%u connector=%u\n",plane,crtc_id,connector_id);return 0;
}
