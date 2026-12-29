#include <vulkan/vulkan.h>
typedef struct{char n[96];u64 u;double d;}Ent; typedef struct{void**vt;Ent e[256];int n;}P;
static int dbg;
static Ent*pf(P*p,const char*n,int mk){for(int i=0;i<p->n;i++)if(!strcmp(p->e[i].n,n))return p->e+i;if(!mk||p->n>255)return 0;Ent*e=p->e+p->n++;memset(e,0,sizeof*e);strncpy(e->n,n,95);return e;}
static void su(P*p,const char*n,u64 v){Ent*e=pf(p,n,1);e->u=v;e->d=(double)v;} static void sd(P*p,const char*n,double v){Ent*e=pf(p,n,1);e->d=v;e->u=(u64)(long)v;}
static W void Su(P*p,const char*n,u64 v){su(p,n,v);} static W void Si(P*p,const char*n,u32 v){su(p,n,v);} static W void Sf(P*p,const char*n,float v){sd(p,n,v);} static W void Sd(P*p,const char*n,double v){sd(p,n,v);}
#define GE Ent*e=pf(p,n,0);if(dbg)fprintf(stderr,"[get %s%s]\n",n,e?"":" ausente");if(!e)return 0xBAD00000;
static W u32 Gu(P*p,const char*n,u64*o){GE*o=e->u;return 1;} static W u32 Gi(P*p,const char*n,u32*o){GE*o=e->u;return 1;} static W u32 Gf(P*p,const char*n,float*o){GE*o=e->d;return 1;} static W u32 Gd(P*p,const char*n,double*o){GE*o=e->d;return 1;}
static W void Rs(P*p){p->n=0;}
static void*vt[]={Su,Su,Su,Si,Si,Sd,Sf,Su,Gu,Gu,Gu,Gi,Gi,Gd,Gf,Gu,Rs};
typedef struct{VkImageView view;VkImage image;VkImageSubresourceRange range;VkFormat f;u32 w,h;}IV; typedef struct{IV iv;int type;u8 rw;}Res;
static W void lg(const char*f,int line,const char*fn,const char*fmt,u64 a,u64 b,u64 c){fprintf(stderr,"[log %s:%d %s] %s | %llx %llx\n",strrchr(f,'/')?strrchr(f,'/')+1:f,line,fn,fmt,a,b);}
static VkDevice D;static VkPhysicalDevice PD;static VkQueue Q;static VkCommandPool cp;

#define CK(x) do{int z_=(x);if(z_){printf("FALHA %s = %d\n",#x,z_);fflush(stdout);return 5;}}while(0)
static u32 mt(u32 bits,u32 want){VkPhysicalDeviceMemoryProperties m;vkGetPhysicalDeviceMemoryProperties(PD,&m);for(u32 i=0;i<m.memoryTypeCount;i++)if(bits>>i&1&&(m.memoryTypes[i].propertyFlags&want)==want)return i;puts("FALHA memoria");exit(6);}
static Res mk(u32 w,u32 h,VkFormat f,int rw){VkImage im=0;VkDeviceMemory m=0;VkImageView v=0;VkImageCreateInfo ci={14,0,0,1,f,{w,h,1},1,1,1,0,15,0,0,0,0};
 if(vkCreateImage(D,&ci,0,&im))exit(6);VkMemoryRequirements r;vkGetImageMemoryRequirements(D,im,&r);VkMemoryAllocateInfo ai={5,0,r.size,mt(r.memoryTypeBits,1)};
 if(vkAllocateMemory(D,&ai,0,&m)||vkBindImageMemory(D,im,m,0))exit(6);VkImageViewCreateInfo vi={15,0,0,im,1,f,{0},{1,0,1,0,1}};if(vkCreateImageView(D,&vi,0,&v))exit(6);
 Res o;memset(&o,0,sizeof o);o.iv=(IV){v,im,{1,0,1,0,1},f,w,h};o.rw=rw;return o;}
static VkBuffer hb(u64 n,void**p){VkBuffer b;VkBufferCreateInfo ci={12,0,0,n,3};if(vkCreateBuffer(D,&ci,0,&b))exit(6);VkMemoryRequirements r;vkGetBufferMemoryRequirements(D,b,&r);VkDeviceMemory m;VkMemoryAllocateInfo ai={5,0,r.size,mt(r.memoryTypeBits,6)};if(vkAllocateMemory(D,&ai,0,&m)||vkBindBufferMemory(D,b,m,0)||vkMapMemory(D,m,0,n,0,p))exit(6);return b;}
static VkCommandBuffer beg(void){VkCommandBuffer cb;VkCommandBufferAllocateInfo ba={40,0,cp,0,1};if(vkAllocateCommandBuffers(D,&ba,&cb))exit(6);VkCommandBufferBeginInfo bi={42,0,1};vkBeginCommandBuffer(cb,&bi);return cb;}
static int sub(VkCommandBuffer cb){int r=vkEndCommandBuffer(cb);if(r)return r;VkFence f;VkFenceCreateInfo fi={8};if((r=vkCreateFence(D,&fi,0,&f)))return r;VkSubmitInfo si={4};si.commandBufferCount=1;si.pCommandBuffers=&cb;if((r=vkQueueSubmit(Q,1,&si,f)))return r;return vkWaitForFences(D,1,&f,1,20000000000ull);}
static void bar(VkCommandBuffer cb,VkImage i,int from,int to){VkImageMemoryBarrier b={45,0,0x18000,0x18000,from,to,~0u,~0u,i,{1,0,1,0,1}};vkCmdPipelineBarrier(cb,0x10000,0x10000,0,0,0,0,0,1,&b);}
static double ms(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec*1e3+t.tv_nsec/1e6;}
static int vkpart(void){
  static const u8 pat[]={0x8D,0x88,0xC0,0xFE,0xFF,0xFF,0x83,0xF9,0x70};int hits=0;
  for(u32 i=0x1006;i<0xd6000;i++)if(img[i-6]==0xff&&img[i-5]==0x15&&!memcmp(img+i,pat,9)){hits++;img[i-6]=0xb8;*(u32*)(img+i-5)=0x170;img[i-1]=0x90;}
  if(hits!=1){puts("FALHA arch-pattern");return 3;}
  if(getenv("DLLLOG"))for(int k=0;k<2;k++){u8*t=img+(k?0xe160:0xdf30);t[0]=0x48;t[1]=0xb8;*(void**)(t+2)=lg;t[10]=0xff;t[11]=0xe0;}
  u32 w,h;int mx;FILE*f=fopen(g_in,"rb");if(!f||fscanf(f,"P6 %u %u %d",&w,&h,&mx)!=3||mx!=255||w>1920||h>1080){puts("FALHA entrada");return 2;}fgetc(f);u8*rgb=malloc(w*h*3);if(fread(rgb,3,w*h,f)!=w*h){puts("FALHA entrada");return 2;}fclose(f);
  gipa=(void*)vkGetInstanceProcAddr;VkInstance I;VkApplicationInfo app={0,0,"poc",1,0,0,VK_API_VERSION_1_3};VkInstanceCreateInfo ic={1,0,0,&app};CK(vkCreateInstance(&ic,0,&I));g_inst=I;
  VkPhysicalDevice pds[8];u32 n=8;vkEnumeratePhysicalDevices(I,&n,pds);for(u32 i=0;i<n;i++){VkPhysicalDeviceProperties pr;vkGetPhysicalDeviceProperties(pds[i],&pr);if(SIM||pr.vendorID==0x10de){PD=pds[i];printf("Vulkan: %s\n",pr.deviceName);break;}}
  if(!PD){puts("FALHA sem placa NVIDIA");return 4;}
  u32 qn=16,qf=0;VkQueueFamilyProperties qp[16];vkGetPhysicalDeviceQueueFamilyProperties(PD,&qn,qp);while(qf<qn&&(qp[qf].queueFlags&3)!=3)qf++;
  float q=1;VkDeviceQueueCreateInfo qi={2,0,0,qf,1,&q};VkPhysicalDeviceVulkan13Features f13={VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};f13.synchronization2=1;
  VkPhysicalDeviceVulkan12Features f12={VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES,&f13};f12.bufferDeviceAddress=1;f12.timelineSemaphore=1;f12.shaderFloat16=1;f12.storageBuffer8BitAccess=1;
  VkPhysicalDeviceFeatures2 f2={VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,&f12};f2.features.shaderInt64=1;f2.features.shaderInt16=1;
  const char*ex[]={"VK_KHR_push_descriptor","VK_NVX_binary_import","VK_NVX_image_view_handle"};VkDeviceCreateInfo di={3,&f2,0,1,&qi,0,0,SIM?1:3,ex};CK(vkCreateDevice(PD,&di,0,&D));g_dev=D;
  vkGetDeviceQueue(D,qf,0,&Q);VkCommandPoolCreateInfo pi={39,0,2,qf};CK(vkCreateCommandPool(D,&pi,0,&cp));
  static P p;p.vt=vt;
  W u32(*init)(u64,const u16*,void*,void*,void*,int,P*)=exp_("NVSDK_NGX_VULKAN_Init_Ext");W u32(*cr)(void*,int,P*,void**)=exp_("NVSDK_NGX_VULKAN_CreateFeature");W u32(*ev)(void*,void*,P*,void*)=exp_("NVSDK_NGX_VULKAN_EvaluateFeature");
  static u16 dir[]={'C',':','\\',0};u32 r=init(0x1000000,dir,I,PD,D,0x15,&p);printf("Init_Ext -> %x\n",r);fflush(stdout);if((r>>20)==0xbad)return 3;
  p.n=0;su(&p,"CreationNodeMask",1);su(&p,"VisibilityNodeMask",1);const char*dm[]={"DLSSNR.Width","DLSSNR.InputWidth","DLSSNR.OutputWidth","DLSSNR.Output.Width"},*dh[]={"DLSSNR.Height","DLSSNR.InputHeight","DLSSNR.OutputHeight","DLSSNR.Output.Height"};for(int i=0;i<4;i++){su(&p,dm[i],w);su(&p,dh[i],h);}su(&p,"DLSSNR.Upscaling",0);sd(&p,"DLSSNR.Scale",1);sd(&p,"DLSSNR.ScalingRatio",1);su(&p,"DLSSNR.Hint.Render.Preset",getenv("LF_NR_PRESET")?atoi(getenv("LF_NR_PRESET")):0);su(&p,"DLSS.Feature.Create.Flags",0);
  void*ft=0;VkCommandBuffer cb=beg();r=cr(cb,18,&p,&ft);printf("CreateFeature -> %x\n",r);fflush(stdout);if((r>>20)==0xbad||!ft)return 4;CK(sub(cb));puts("criacao concluida na placa");fflush(stdout);
  Res a=mk(w,h,37,0),m=mk(w,h,83,0),o=mk(w,h,37,1);u8*up,*dn;u64 sz=(u64)w*h*4;VkBuffer ub=hb(sz*2,(void**)&up),db=hb(sz,(void**)&dn);memset(up,0,sz*2);for(u32 i=0;i<w*h;i++){memcpy(up+i*4,rgb+i*3,3);up[i*4+3]=255;}
  for(int k=0;k<3;k++){ double t0=ms();cb=beg();VkBufferImageCopy c1={0,w,h,{1,0,0,1},{0},{w,h,1}},c2=c1;c2.bufferOffset=sz;int from=k?1:0;
   bar(cb,a.iv.image,from,1);bar(cb,m.iv.image,from,1);bar(cb,o.iv.image,from,1);vkCmdCopyBufferToImage(cb,ub,a.iv.image,1,1,&c1);vkCmdCopyBufferToImage(cb,ub,m.iv.image,1,1,&c2);bar(cb,a.iv.image,1,1);bar(cb,m.iv.image,1,1);
   p.n=0;su(&p,"DLSSNR.Color",(u64)&a);su(&p,"DLSSNR.Output",(u64)&o);su(&p,"DLSSNR.MVec",(u64)&m);const char*rs[]={"Color","MVec","Output"};for(int i=0;i<3;i++){char z[64];sprintf(z,"DLSSNR.%sSubrectBaseX",rs[i]);su(&p,z,0);sprintf(z,"DLSSNR.%sSubrectBaseY",rs[i]);su(&p,z,0);sprintf(z,"DLSSNR.%sSubrectWidth",rs[i]);su(&p,z,w);sprintf(z,"DLSSNR.%sSubrectHeight",rs[i]);su(&p,z,h);}
   sd(&p,"DLSSNR.MVecScaleX",1);sd(&p,"DLSSNR.MVecScaleY",1);su(&p,"DLSSNR.Enabled",1);su(&p,"DLSSNR.Reset",k==0);sd(&p,"DLSSNR.Intensity",1);sd(&p,"DLSSNR.LocalToneStrength",.5);sd(&p,"DLSSNR.LocalStructureStrength",1);sd(&p,"DLSSNR.SkinStructureStrength",-1);su(&p,"DLSSNR.UseAutoMask",1);su(&p,"DLSSNR.Style",1);su(&p,"DLSSNR.UICorrection",0);
   r=ev(cb,ft,&p,0);if((r>>20)==0xbad){printf("FALHA EvaluateFeature %x\n",r);return 4;}
   bar(cb,o.iv.image,1,1);vkCmdCopyImageToBuffer(cb,o.iv.image,1,db,1,&c1);bar(cb,o.iv.image,1,1);CK(sub(cb));printf("quadro %d: %.1f ms\n",k,ms()-t0);fflush(stdout);}
  double d=0;for(u64 i=0;i<sz;i++)if(i%4!=3)d+=abs(dn[i]-up[i]);f=fopen(g_out,"wb");if(!f){puts("FALHA saida");return 2;}fprintf(f,"P6\n%u %u\n255\n",w,h);for(u32 i=0;i<w*h;i++)fwrite(dn+i*4,1,3,f);fclose(f);
  vkDeviceWaitIdle(D);printf("NATIVO OK %ux%u diff_media=%.3f\n",w,h,d/(w*h*3.0));fflush(stdout);_exit(0);
}
