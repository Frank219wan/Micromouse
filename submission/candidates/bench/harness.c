#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
typedef struct { int x, y; } HPoint;
HPoint H_PACK[64]; int H_NPACK;
static int W[16][16]; /* bit0 N, bit1 E, bit2 S, bit3 W */
static int sx, sy, sh, smoves, sturns, crashed, scollected;
static const int DXh[4]={0,1,0,-1}, DYh[4]={1,0,-1,0};
static int wall(int d){ return (W[sy][sx]>>d)&1; }
int API_mazeWidth(){return 16;} int API_mazeHeight(){return 16;}
int API_wallFront(){return wall(sh);} int API_wallRight(){return wall((sh+1)%4);} int API_wallLeft(){return wall((sh+3)%4);}
static void hcollect(void){ while(scollected<H_NPACK && H_PACK[scollected].x==sx && H_PACK[scollected].y==sy) scollected++; }
int API_moveForward(){ if(wall(sh)){crashed=1;return 0;} sx+=DXh[sh]; sy+=DYh[sh]; smoves++; hcollect(); return 1; }
void API_turnRight(){sh=(sh+1)%4;sturns++;} void API_turnLeft(){sh=(sh+3)%4;sturns++;}
void API_setWall(int x,int y,char d){(void)x;(void)y;(void)d;} void API_clearWall(int x,int y,char d){(void)x;(void)y;(void)d;}
void API_setColor(int x,int y,char c){(void)x;(void)y;(void)c;} void API_clearColor(int x,int y){(void)x;(void)y;}
void API_clearAllColor(){} void API_setText(int x,int y,char*s){(void)x;(void)y;(void)s;} void API_clearText(int x,int y){(void)x;(void)y;}
void API_clearAllText(){} int API_wasReset(){return 0;} void API_ackReset(){}
int mouse_main(void);
int main(int argc,char**argv){
  FILE*f=fopen(argv[1],"r"); int n; if(fscanf(f,"%d",&n)!=1) return 1;
  for(int c=0;c<n;c++){ char name[256]; int cnt,rm,rt;
    if(fscanf(f,"%255s %d %d %d",name,&cnt,&rm,&rt)!=4) return 1; H_NPACK=cnt;
    for(int i=0;i<cnt;i++) if(fscanf(f,"%d %d",&H_PACK[i].x,&H_PACK[i].y)!=2) return 1;
    for(int y=0;y<16;y++)for(int x=0;x<16;x++) if(fscanf(f,"%d",&W[y][x])!=1) return 1;
    int p[2]; if(pipe(p)) return 1; fflush(stdout);
    pid_t pid=fork();
    if(pid==0){ close(p[0]); if(!getenv("DBG")) freopen("/dev/null","w",stderr);
      sx=sy=sh=smoves=sturns=crashed=scollected=0; hcollect();
      mouse_main();
      int ok = !crashed && scollected==H_NPACK && sx==15 && sy==15;
      char buf[128]; int l=snprintf(buf,sizeof buf,"%d %d %d\n",ok,smoves,sturns); if(write(p[1],buf,l)<0){} _exit(0);}
    close(p[1]); char buf[128]={0}; ssize_t r=read(p[0],buf,127); (void)r; close(p[0]); waitpid(pid,0,0);
    printf("%s %d %d %d %s",name,cnt,rm,rt,buf);
  }
  return 0;
}
