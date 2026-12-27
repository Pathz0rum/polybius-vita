// Run in a scratch directory containing only poly61.bin. Writes preferences.
#define ROTATION_TEST
#define main original_main
#include "../main.c"
#undef main
#include <assert.h>
int main(int argc,char **argv){
    assert(argc==2 && load());
    int mode=atoi(argv[1]);
    settings(0);
    if(mode!=0)assert(wide && reduced);
    assert(screenRotation==(mode==3));
    for(int i=0;i<400;i++){
        memset(key,0,sizeof key);
        if(mode==4){
            if(i==45)key[11]=1;
            if(pc==33234){
                if(I(171)==4&&!I(26))key[32]=1;
                else if(I(171)==19)key[57]=1;
                else key[31]=1;
            }
            if(i==180){assert(screenRotation==1);puts("Diagnostics saved Screen");return 0;}
        }else{
            key[6]=i==45;key[57]=i==62;key[32]=i>=300;
            if(i==300){
                assert(pc==2944 && I(26)==screenRotation);
                if(mode==2)setRotation(1);
            }
            if(i==345){
                printf("mode %d rotation %d roll %.2f ship %.2f %.2f\n",mode,I(26),angles.z,objects[30].pos.x,objects[30].pos.y);
                assert(fabsf(angles.z-(screenRotation?90:0))<.1f);
                assert(fabsf(objects[30].pos.y-(screenRotation?155:115))<1);
                if(mode==3)setRotation(0);
                assert(settings(1));
            }
        }
        assert(step());
    }
    assert(angles.z==0 || mode==2);
    return 0;
}
