/* Lokal saja: tanpa jaringan. Hanya menyentuh /data/pes99. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <dirent.h>
#include <stdarg.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <ps4/klog.h>
#include "savedata.h"
#include "log.h"
#define IMG "/data/pes99/work/sdimg_EDIT"
static int g=-1;
void log_init(void){g=open("/data/pes99/log.txt",O_CREAT|O_WRONLY|O_TRUNC,0666);}
void garlic_log(const char*f,...){char b[1024];va_list a;va_start(a,f);int n=vsnprintf(b,sizeof b,f,a);va_end(a);if(n>(int)sizeof b-1)n=sizeof b-1;if(g>=0&&n>0)write(g,b,n);if(n>0){write(1,b,n);klog_printf("[pes99] %s",b);}}
void log_flush(void){if(g>=0)fsync(g);}
static char buf[1<<16];
static long cp(const char*s,const char*d,int flags){
  int a=open(s,O_RDONLY);if(a<0){garlic_log("open %s errno %d\n",s,errno);return -1;}
  int b=open(d,flags,0666);if(b<0){garlic_log("open %s errno %d\n",d,errno);close(a);return -1;}
  long t=0;int n;while((n=read(a,buf,sizeof buf))>0){int o=0;while(o<n){int w=write(b,buf+o,n-o);if(w<=0){garlic_log("write errno %d\n",errno);close(a);close(b);return -1;}o+=w;}t+=n;}
  if(n<0){garlic_log("read errno %d\n",errno);t=-1;}
  fsync(b);close(a);close(b);return t;}
static void walk(const char*s,const char*d){
  DIR*D=opendir(s);if(!D){garlic_log("opendir %s errno %d\n",s,errno);return;}
  mkdir(d,0777);struct dirent*e;
  while((e=readdir(D))){if(!strcmp(e->d_name,".")||!strcmp(e->d_name,".."))continue;
    char*p=malloc(1024),*q=malloc(1024);snprintf(p,1024,"%s/%s",s,e->d_name);snprintf(q,1024,"%s/%s",d,e->d_name);
    struct stat st;if(stat(p,&st)==0){if(S_ISDIR(st.st_mode))walk(p,q);else{long n=cp(p,q,O_CREAT|O_WRONLY|O_TRUNC);garlic_log("OUT %s size=%lld copied=%ld\n",p,(long long)st.st_size,n);}}
    free(p);free(q);}
  closedir(D);}
int main(void){
  syscall(SYS_thr_set_name,-1,"pes99.elf");
  klog_printf("[pes99] main\n");int m1=mkdir("/data/pes99",0777),e1=errno,m2=mkdir("/data/pes99/out",0777),e2=errno;log_init();garlic_log("uid %d mkdir %d/%d %d/%d log fd %d errno %d\n",getuid(),m1,e1,m2,e2,g,errno);
  garlic_log("start\n");
  struct stat si,sm;int enc=stat("/data/pes99/in/EDIT00000000",&si)==0;
  if(stat(IMG,&sm)||stat(IMG ".bin",&sm)){garlic_log("no image\nDONE FAIL\n");return 1;}
  savedata_init();log_flush();
  int r=save_mount(IMG);
  if(r){garlic_log("mount fail %d\nDONE FAIL\n",r);log_flush();return 1;}
  const char*m=save_get_mount_point();int ok=1;
  if(enc){char p[256];snprintf(p,sizeof p,"%s/EDIT00000000",m);struct stat so;
    if(stat(p,&so)||so.st_size!=si.st_size){garlic_log("size mismatch\n");ok=0;}
    else{long n=cp("/data/pes99/in/EDIT00000000",p,O_WRONLY);garlic_log("IN %ld\n",n);ok=n==si.st_size;sync();}
    walk(m,"/data/pes99/verify");
  }else walk(m,"/data/pes99/out");
  r=save_unmount();sync();
  garlic_log("DONE %s umount=%d\n",ok&&!r?"OK":"FAIL",r);log_flush();return 0;}
