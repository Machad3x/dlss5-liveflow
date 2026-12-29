// Experiment: runs nvngx_dlssnr.dll (310.9.16) in a Linux process, without Wine. RTX 30 only. Not part of the build.
// gcc -O1 -w -o native_probe native_probe.c -lvulkan -ldl ; ./native_probe <dll> <in.ppm> <out.ppm>
// SIM=1: no NVIDIA GPU, the CUDA kernels are recorded by stubs instead of launched.
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <wchar.h>
#include <unistd.h>
#include <fcntl.h>
#include <time.h>
#include <pthread.h>
#include <signal.h>
#include <malloc.h>
#include <sys/mman.h>
#include <sys/syscall.h>
#include <asm/prctl.h>
#include <dlfcn.h>
#define W __attribute__((ms_abi))
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64;
static u8 *img; static u64 isize; static const char *names[4096]; static int nn; static u32 lasterr;
static W u64 missing(u64 i){ fprintf(stderr,"[sem impl] %s\n",names[i]); return 0; }
static void *thunk(const char *n,void *h){ static u8 *p; static int off=4096; if(off+32>4096){p=mmap(0,4096,7,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);off=0;}
  u8*t=p+off; off+=32; int i=nn++; names[i]=n; t[0]=0x48;t[1]=0xb9;*(u64*)(t+2)=i; t[10]=0x48;t[11]=0xb8;*(void**)(t+12)=h; t[20]=0xff;t[21]=0xe0; return t; }
static W void *HeapAlloc_(void*h,u32 f,u64 n){return f&8?calloc(1,n?n:1):malloc(n?n:1);} static W int HeapFree_(void*h,u32 f,void*p){free(p);return 1;}
static W void *HeapReAlloc_(void*h,u32 f,void*p,u64 n){return realloc(p,n);} static W u64 HeapSize_(void*h,u32 f,void*p){return malloc_usable_size(p);}
static W void *GetProcessHeap_(void){return (void*)1;}
static void *tls[256]; static u32 ntls=1;
static W u32 FlsAlloc_(void*c){return ntls++;} static W u32 TlsAlloc_(void){return ntls++;} static W void*TlsGet(u32 i){lasterr=0;return tls[i];} static W int TlsSet(u32 i,void*v){tls[i]=v;return 1;}
static W int one(void){return 1;} static W u64 zero(void){return 0;} static W void nop(void){}
static W void *ptrid(void*p){return p;}
static W u32 GetLastError_(void){return lasterr;} static W void SetLastError_(u32 e){lasterr=e;}
static W void qpc(u64*o){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);*o=t.tv_sec*1000000000ull+t.tv_nsec;} static W int qpf(u64*o){*o=1000000000;return 1;}
static W int QPC(u64*o){qpc(o);return 1;}
static W u32 pid(void){return getpid();} static W u32 tid(void){return syscall(SYS_gettid);}
static W void startup(u8*s){memset(s,0,104);*(u32*)s=104;}
static W void *stdh(u32 n){return (void*)(uintptr_t)(-(int)n);}
static W u32 filetype(void*h){return 2;}
static W char *cmdA(void){return "poc";} static u16 wcmd[]={'p','o','c',0}; static W u16*cmdW(void){return wcmd;}
static u16 wenv[]={'A','=','1',0,0}; static W u16*envW(void){return wenv;}
static W u32 acp(void){return 1252;}
static W int validcp(u32 c){return 1;}
static W int cpinfo(u32 c,u8*o){memset(o,0,20);*(u32*)o=1;o[4]='?';return 1;}
static W int mb2w(u32 cp,u32 f,const u8*s,int n,u16*d,int dn){if(n<0)n=strlen((char*)s)+1; if(!dn)return n; int i=0;for(;i<n&&i<dn;i++)d[i]=s[i];return i;}
static W int w2mb(u32 cp,u32 f,const u16*s,int n,u8*d,int dn,void*a,int*b){if(n<0){n=0;while(s[n])n++;n++;} if(!dn)return n; int i=0;for(;i<n&&i<dn;i++)d[i]=s[i];return i;}
static W int strtype(u32 t,const u16*s,int n,u16*o){for(int i=0;i<n;i++)o[i]=0;return 1;}
static W int lcmap(void*l,u32 f,const u16*s,int n,u16*d,int dn){if(!dn)return n;for(int i=0;i<n&&i<dn;i++)d[i]=s[i];return n;}
static W void ods(const char*s){fprintf(stderr,"[dll] %s",s);}
static W u32 modnameA(void*m,char*o,u32 n){strncpy(o,m==img?"C:\\nvngx_dlssnr.dll":"C:\\nvngx.dll.exe",n);return strlen(o);}
static W u32 modnameW(void*m,u16*o,u32 n){const char*s=m==img?"C:\\nvngx_dlssnr.dll":"C:\\nvngx.dll.exe";u32 i=0;for(;s[i]&&i<n-1;i++)o[i]=s[i];o[i]=0;return i;}
static W int gmhex(u32 f,u8*n,void**o){*o=(n>=img&&n<img+isize)?img:(u8*)0x400000;return 1;} static W void*gmh(void*n){return n?(void*)0x8888:(void*)0x400000;}
static W void *la(u32 f,u64 n){return calloc(1,n);} static W void*lf(void*p){free(p);return 0;}
static W void ft(u64*o){*o=time(0)*10000000ull+116444736000000000ull;}
static W u32 regfail(void){return 2;}
static W int writef(void*h,const char*b,u32 n,u32*w,void*o){fwrite(b,1,n,stderr);if(w)*w=n;return 1;}
static W void exitp(u32 c){fprintf(stderr,"[ExitProcess %u]\n",c);_exit(9);}
static W void raise_(u32 c){fprintf(stderr,"[RaiseException %x]\n",c);_exit(8);}
/* resources */
static u32 rsrc; 
static u32 dirfind(u32 dir,const char*n){u8*r=img+rsrc;u16 a=*(u16*)(r+dir+12),b=*(u16*)(r+dir+14);u8*e=r+dir+16;for(int i=0;i<a+b;i++,e+=8){u32 id=*(u32*)e;if(!n)return *(u32*)(e+4);
  if(id>>31){u8*s=r+(id&0x7fffffff);u16 l=*(u16*)s;if((u64)n>65535&&strlen(n)==l){int k=0;while(k<l&&s[2+2*k]==(u8)n[k])k++;if(k==l)return *(u32*)(e+4);}}else if((u64)n==id)return *(u32*)(e+4);}return 0;}
static W void*findres(void*m,const char*n,const char*t){u32 d=dirfind(0,t);if(d)d=dirfind(d&0x7fffffff,n);if(d)d=dirfind(d&0x7fffffff,0);fprintf(stderr,"[FindResource %s -> %x]\n",(u64)n>65535?n:"#",d);return d?img+rsrc+d:0;}
static W void*loadres(void*m,u8*e){return img+*(u32*)e;} static W u32 sizeres(void*m,u8*e){return *(u32*)(e+4);}
/* vulkan: ms_abi -> sysv, inteiros ate 12 args */
typedef u64(*G)(u64,u64,u64,u64,u64,u64,u64,u64,u64,u64,u64,u64);
static int SIM; static u64 fakeh=0x1000; static int cu[8]; static void*(*gipa)(void*,const char*);
static void *vkh[4096]; static int nvk;
static W void *vk_gipa(void*,const char*); static W void*vk_gdpa(void*,const char*);
static W int fk_create(void*d,void*ci,void*a,u64*o){cu[0]++;*o=++fakeh;return 0;}
static W int fk_createf(void*d,void*ci,void*a,u64*o){cu[1]++;*o=++fakeh;return 0;}
static W void fk_launch(void*c,void*i){cu[2]++;} static W u64 fk_h64(void){return ++fakeh;} static W int fk_addr(void*d,u64 v,u64*p){p[2]=0x100000;p[3]=65536;return 0;}
static void*vkwrap(const char*n,void*f){ /* thunk: empurra args */
  static u8*p;static int off=1<<16; if(!p)p=mmap(0,1<<16,7,MAP_PRIVATE|MAP_ANONYMOUS,-1,0),off=0; u8*t=p+off,*q=t;off+=256;
  #define B(...) do{u8 z[]={__VA_ARGS__};memcpy(q,z,sizeof z);q+=sizeof z;}while(0)
  B(0x55,0x48,0x89,0xe5,0x57,0x56); /*push rbp;mov rbp,rsp;push rdi;push rsi*/
  B(0x48,0x81,0xec,0xa0,0,0,0); for(int i=0;i<10;i++){int r=6+i; if(r<8)B(0x0f,0x29,0x44|((r&7)<<3),0x24,i*16>127?0:i*16);else if(i*16<128)B(0x44,0x0f,0x29,0x44|((r&7)<<3),0x24,i*16);else{B(0x44,0x0f,0x29,0x84|((r&7)<<3),0x24);*(u32*)q=i*16;q+=4;}}
  for(int k=11;k>=6;k--)B(0xff,0x75,0x30+8*(k-4)); /* push [rbp+0x30+..] args 7..12 */
  B(0x48,0x89,0xcf,0x48,0x89,0xd6,0x4c,0x89,0xc2,0x4c,0x89,0xc9,0x4c,0x8b,0x45,0x30,0x4c,0x8b,0x4d,0x38,0x31,0xc0);
  B(0x49,0xbb);*(void**)q=f;q+=8;B(0x41,0xff,0xd3,0x48,0x83,0xc4,0x30);
  for(int i=0;i<10;i++){int r=6+i;if(r<8)B(0x0f,0x28,0x44|((r&7)<<3),0x24,i*16);else if(i*16<128)B(0x44,0x0f,0x28,0x44|((r&7)<<3),0x24,i*16);else{B(0x44,0x0f,0x28,0x84|((r&7)<<3),0x24);*(u32*)q=i*16;q+=4;}}
  B(0x48,0x81,0xc4,0xa0,0,0,0,0x5e,0x5f,0x5d,0xc3); return t;}
#include <vulkan/vulkan.h>
static VkDevice g_dev; static const char*g_in,*g_out;
static W void props2(VkPhysicalDevice p,VkPhysicalDeviceProperties2*o){vkGetPhysicalDeviceProperties2(p,o);for(VkBaseOutStructure*b=o->pNext;b;b=b->pNext){if(b->sType==VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ID_PROPERTIES){VkPhysicalDeviceIDProperties*x=(void*)b;x->deviceLUIDValid=1;x->deviceLUID[0]=1;x->deviceNodeMask=1;}if(b->sType==VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_PROPERTIES){VkPhysicalDeviceVulkan11Properties*x=(void*)b;x->deviceLUIDValid=1;x->deviceLUID[0]=1;x->deviceNodeMask=1;}}}
static W int enumext(VkPhysicalDevice p,const char*l,u32*c,VkExtensionProperties*o){u32 cap=*c;int r=vkEnumerateDeviceExtensionProperties(p,l,c,o);if(!o){*c+=2;return r;}
 strcpy(o[*c].extensionName,"VK_NVX_binary_import");o[*c].specVersion=2;++*c;strcpy(o[*c].extensionName,"VK_NVX_image_view_handle");o[*c].specVersion=3;++*c;return 0;}
static void*vkfind(void*i,const char*n){ static struct{const char*n;void*f;}fk[]={{"vkCreateCuModuleNVX",fk_create},{"vkCreateCuFunctionNVX",fk_createf},{"vkCmdCuLaunchKernelNVX",fk_launch},{"vkDestroyCuModuleNVX",nop},{"vkDestroyCuFunctionNVX",nop},{"vkGetImageViewHandleNVX",fk_h64},{"vkGetImageViewHandle64NVX",fk_h64},{"vkGetImageViewAddressNVX",fk_addr},{"vkGetInstanceProcAddr",vk_gipa},{"vkGetDeviceProcAddr",vk_gdpa}};
  if(!strncmp(n,"vkGetPhysicalDeviceProperties2",30))return props2; if(SIM&&!strcmp(n,"vkEnumerateDeviceExtensionProperties"))return enumext; for(int k=SIM?0:8;k<10;k++)if(!strcmp(n,fk[k].n))return fk[k].f; void*f=g_dev?(void*)vkGetDeviceProcAddr(g_dev,n):0; if(!f)f=gipa(i,n); if(!f){fprintf(stderr,"[vk ausente] %s\n",n);return 0;} return vkwrap(strdup(n),f);}
static void*g_inst; static W void*vk_gipa(void*i,const char*n){return vkfind(i,n);} static W void*vk_gdpa(void*d,const char*n){return vkfind(g_inst,n);}
static int weq(const u16*w,const char*s){while(*s&&(*w|32)==(*s|32))w++,s++;return !*s;}
static W void*llw(const u16*n){char b[128];int i=0;for(;n[i]&&i<127;i++)b[i]=n[i];b[i]=0;fprintf(stderr,"[LoadLibrary %s]\n",b);if(strstr(b,"vulkan-1"))return (void*)0x7777;lasterr=126;return 0;}
static W const char*wv(void){return "10.0";}
static W void*gpa(void*m,const char*n){if((u64)n>65535&&!strcmp(n,"wine_get_version"))return wv;if(m==(void*)0x7777)return vkfind(g_inst,n);fprintf(stderr,"[GetProcAddress %s]\n",(u64)n>65535?n:"#");return 0;}
static struct{const char*n;void*f;}T[]={{"HeapAlloc",HeapAlloc_},{"HeapFree",HeapFree_},{"HeapReAlloc",HeapReAlloc_},{"HeapSize",HeapSize_},{"GetProcessHeap",GetProcessHeap_},{"FlsAlloc",FlsAlloc_},{"TlsAlloc",TlsAlloc_},{"FlsGetValue",TlsGet},{"TlsGetValue",TlsGet},{"FlsSetValue",TlsSet},{"TlsSetValue",TlsSet},{"FlsFree",one},{"TlsFree",one},
{"InitializeCriticalSectionEx",one},{"InitializeCriticalSectionAndSpinCount",one},{"EnterCriticalSection",nop},{"LeaveCriticalSection",nop},{"DeleteCriticalSection",nop},{"TryEnterCriticalSection",one},{"InitializeSRWLock",nop},{"AcquireSRWLockExclusive",nop},{"ReleaseSRWLockExclusive",nop},{"InitializeSListHead",nop},{"InterlockedFlushSList",zero},{"EncodePointer",ptrid},{"DecodePointer",ptrid},
{"GetLastError",GetLastError_},{"SetLastError",SetLastError_},{"QueryPerformanceCounter",QPC},{"QueryPerformanceFrequency",qpf},{"GetCurrentProcessId",pid},{"GetCurrentThreadId",tid},{"GetStartupInfoW",startup},{"GetStdHandle",stdh},{"GetFileType",filetype},{"GetCommandLineA",cmdA},{"GetCommandLineW",cmdW},{"GetEnvironmentStringsW",envW},{"FreeEnvironmentStringsW",one},{"GetACP",acp},{"GetOEMCP",acp},{"IsValidCodePage",validcp},{"GetCPInfo",cpinfo},{"MultiByteToWideChar",mb2w},{"WideCharToMultiByte",w2mb},{"GetStringTypeW",strtype},{"LCMapStringEx",lcmap},{"LCMapStringW",lcmap},{"IsProcessorFeaturePresent",one},{"OutputDebugStringA",ods},{"GetModuleFileNameA",modnameA},{"GetModuleFileNameW",modnameW},{"GetModuleHandleExA",gmhex},{"GetModuleHandleExW",gmhex},{"GetModuleHandleW",gmh},{"GetModuleHandleA",gmh},{"LocalAlloc",la},{"LocalFree",lf},{"GetSystemTimeAsFileTime",ft},{"RegOpenKeyExW",regfail},{"RegQueryValueExW",regfail},{"WriteFile",writef},{"ExitProcess",exitp},{"RaiseException",raise_},{"FindResourceA",findres},{"LoadResource",loadres},{"LockResource",ptrid},{"SizeofResource",sizeres},{"LoadLibraryW",llw},{"LoadLibraryExW",llw},{"GetProcAddress",gpa},{"FreeLibrary",one},{"VerSetConditionMask",one},{"VerifyVersionInfoW",one},{"IsDebuggerPresent",zero},{"CreateEventW",one},{"SetEvent",one},{"ResetEvent",one},{"CloseHandle",one},{"WaitForSingleObjectEx",zero},{"SetUnhandledExceptionFilter",zero},{"Sleep",nop},{"GetConsoleWindow",zero}};
static void segv(int s,siginfo_t*i,void*c){ucontext_t*u=c;u64 r=u->uc_mcontext.gregs[REG_RIP];fprintf(stderr,"[sinal %d addr %p rip rva %lx]\n",s,i->si_addr,(long)(r-(u64)img));fprintf(stderr,"rcx=%llx rbx=%llx\n",u->uc_mcontext.gregs[REG_RCX],u->uc_mcontext.gregs[REG_RBX]);u64*sp=(u64*)u->uc_mcontext.gregs[REG_RSP];for(int k=0;k<400;k++){u64 q=sp[k]-(u64)img;if(q>0x1000&&q<0xd6400)fprintf(stderr," pilha %x\n",(u32)q);}_exit(7);}
static void*exp_(const char*n){u8*nt=img+*(u32*)(img+0x3c);u8*e=img+*(u32*)(nt+0x88);u32 c=*(u32*)(e+24);u32*N=(u32*)(img+*(u32*)(e+32));u16*O=(u16*)(img+*(u32*)(e+36));u32*A=(u32*)(img+*(u32*)(e+28));for(u32 i=0;i<c;i++)if(!strcmp((char*)img+N[i],n))return img+A[O[i]];return 0;}
#include "vkreal.h"
int main(int c,char**v){ setvbuf(stderr,0,_IONBF,0);
  int fd=open(v[1],O_RDONLY);u8 h[4096];pread(fd,h,4096,0);u8*nt=h+*(u32*)(h+0x3c);isize=*(u32*)(nt+0x50);u64 base=*(u64*)(nt+0x30);
  img=mmap(0,isize,7,MAP_PRIVATE|MAP_ANONYMOUS|MAP_NORESERVE,-1,0);memcpy(img,h,4096);u16 ns=*(u16*)(nt+6);u8*s=nt+24+*(u16*)(nt+20);
  for(int i=0;i<ns;i++,s+=40){u64 o=*(u32*)(s+20),n=*(u32*)(s+16),va=*(u32*)(s+12);while(n){ssize_t r=pread(fd,img+va,n,o);if(r<=0)break;va+=r;o+=r;n-=r;}}
  u8*N=img+(nt-h);rsrc=*(u32*)(N+0x88+16);u64 delta=(u64)img-base;u8*r=img+*(u32*)(N+0x88+40),*re=r+*(u32*)(N+0x88+44);
  while(r<re){u32 pg=*(u32*)r,sz=*(u32*)(r+4);if(!sz)break;for(u32 k=8;k<sz;k+=2){u16 x=*(u16*)(r+k);if(x>>12==10)*(u64*)(img+pg+(x&4095))+=delta;}r+=sz;}
  for(u8*d=img+*(u32*)(N+0x88+8);*(u32*)(d+12);d+=20){u64*t=(u64*)(img+*(u32*)(d+16));for(;*t;t++){const char*n=(char*)img+*t+2;void*f=0;for(unsigned k=0;k<sizeof T/sizeof*T;k++)if(!strcmp(T[k].n,n))f=T[k].f;*t=(u64)(f?f:thunk(n,missing));}}
  u8*teb=calloc(1,0x4000),*peb=calloc(1,0x2000);*(void**)(teb+8)=(void*)~0ull;*(void**)(teb+0x30)=teb;*(void**)(teb+0x60)=peb;*(void**)(peb+0x20)=calloc(1,0x1000);*(void**)(peb+0x10)=img;*(void**)(peb+0x18)=calloc(1,256);
  u8*td=img+*(u32*)(N+0x88+72);u64 a=*(u64*)td,b=*(u64*)(td+8);void**arr=calloc(64,8);arr[0]=calloc(1,b-a+*(u32*)(td+32)+64);memcpy(arr[0],(void*)a,b-a);*(u32*)*(u64*)(td+16)=0;*(void**)(teb+0x58)=arr;
  static u8 alt[65536];stack_t ss={.ss_sp=alt,.ss_size=65536};sigaltstack(&ss,0);struct sigaction sa={.sa_sigaction=segv,.sa_flags=SA_SIGINFO|SA_ONSTACK};sigaction(SIGSEGV,&sa,0);sigaction(SIGILL,&sa,0);sigaction(SIGTRAP,&sa,0);sigaction(SIGFPE,&sa,0);
  syscall(SYS_arch_prctl,ARCH_SET_GS,teb);
  W int(*ep)(void*,u32,void*)=(void*)(img+*(u32*)(N+0x28));int ok=ep(img,1,0);printf("DllMain -> %d\n",ok);
  W u32(*sv)(void)=exp_("NVSDK_NGX_GetSnippetVersion");printf("GetSnippetVersion -> %x\n",sv?sv():0);fflush(stdout);
  g_in=v[2];g_out=v[3];SIM=getenv("SIM")!=0;if(!ok)return 1;return vkpart(); return 0;}
