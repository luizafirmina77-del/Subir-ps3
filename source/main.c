#include <string.h>
#include <sysutil/sysutil.h>
#include <io/pad.h>
#include <tiny3d.h>

static volatile int running = 1;
static void cb(u64 s, u64 p, void *u){(void)p;(void)u;if(s==SYSUTIL_EXIT_GAME)running=0;}

typedef struct{float x,y,w;}Plat;
static void rect(float x,float y,float w,float h,u32 c){
    tiny3d_SetPolygon(TINY3D_QUADS);
    tiny3d_VertexColor(c);
    tiny3d_VertexPos(x,y,1); tiny3d_VertexPos(x+w,y,1);
    tiny3d_VertexPos(x+w,y+h,1); tiny3d_VertexPos(x,y+h,1);
    tiny3d_End();
}

int main(void){
    sysUtilRegisterCallback(SYSUTIL_EVENT_SLOT0,cb,NULL);
    ioPadInit(7);
    tiny3d_Init(1024*1024);

    Plat pl[155]; unsigned int seed=7;
    for(int i=0;i<155;i++){
        seed=seed*16807%2147483647;
        pl[i].x=80+(seed%620); pl[i].y=430-i*90;
        pl[i].w=i>100?90:130;
    }
    pl[0].x=340; pl[0].w=180;

    float px=400,py=380,vx=0,vy=0,camY=0;
    int ground=0,prevX=0;

    while(running){
        sysUtilCheckCallback();
        padInfo info; padData pad;
        memset(&pad,0,sizeof(pad));
        ioPadGetInfo(&info);
        if(info.status[0])ioPadGetData(0,&pad);

        float move=0;
        if(pad.BTN_LEFT)move-=1;
        if(pad.BTN_RIGHT)move+=1;
        if(pad.ANA_L_H>150)move=1;
        if(pad.ANA_L_H<105)move=-1;
        vx=move*(pad.BTN_R2?7.0f:4.5f);

        if(pad.BTN_CROSS&&!prevX&&ground){vy=-13;ground=0;}
        prevX=pad.BTN_CROSS;

        vy+=0.55f; if(vy>16)vy=16;
        float oldY=py;
        px+=vx; py+=vy;
        if(px<0)px=0; if(px>818)px=818;

        ground=0;
        for(int i=0;i<155;i++){
            if(vy>=0&&px+30>pl[i].x&&px<pl[i].x+pl[i].w&&
               oldY+50<=pl[i].y+8&&py+50>=pl[i].y){
                py=pl[i].y-50; vy=0; ground=1;
            }
        }
        if(py>430){py=430;vy=0;ground=1;px=400;}

        float target=py-300;
        if(target<camY)camY=target;
        if(py-camY>430)camY=py-430;

        tiny3d_Project2D();
        tiny3d_Clear(0x87ceebff,TINY3D_CLEAR_ALL);
        tiny3d_AlphaTest(1,0x10,TINY3D_ALPHA_FUNC_GEQUAL);

        for(int i=0;i<155;i++){
            float sy=pl[i].y-camY;
            if(sy>-40&&sy<560)rect(pl[i].x,sy,pl[i].w,18,0x2dc653ff);
        }
        rect(px,py-camY,30,50,0xff5a36ff);
        rect(px+6,py-camY-18,18,18,0xe8b08aff);

        tiny3d_Flip();
    }
    return 0;
}