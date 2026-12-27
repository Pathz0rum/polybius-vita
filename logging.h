#include <stdarg.h>
#define LOGNAME ROOT "runtime.log"
#define OLDLOG ROOT "runtime.previous.log"
static unsigned logBytes;
static void rotateLog(void) {
    SceIoStat st;
    if (sceIoGetstat(LOGNAME, &st) >= 0) {
        sceIoRemove(OLDLOG);
        sceIoRename(LOGNAME, OLDLOG);
    }
    logBytes = 0;
}
static void record(const char *fmt, ...) {
    if (logBytes >= 2097152) rotateLog();
    FILE *out = fopen(LOGNAME, "a");
    if (!out) return;
    va_list args;
    va_start(args, fmt);
    fprintf(out, "%lu ms ", (unsigned long)(sceKernelGetProcessTimeWide()/1000));
    int len = vfprintf(out, fmt, args);
    va_end(args);
    fputc('\n',out);
    fclose(out);
    logBytes += 32+(len>0?len:0);
}
static struct {
    unsigned frames,steps,draws,vertices,edges,shipEdges,enemyEdges,faces,clipped,drops,missing,objects,peakObjects,peakFaces;
    unsigned minFree,slow,firstDrop,firstMissing;
    uint64_t start,logic,upload,draw,swap,wait;
} statWindow;
static int objectID;
static volatile int audioPort=-999, audioError;
static void resetStats(uint64_t now) {
    memset(&statWindow,0,sizeof statWindow);
    statWindow.minFree=~0u;
    statWindow.start=now;
}
static void logFrame(uint64_t start,uint64_t logic,uint64_t upload,uint64_t draw,uint64_t swap,
                     int menu,int ticks,int marker) {
    uint64_t end=sceKernelGetProcessTimeWide();
    if (!statWindow.start) resetStats(start);
    unsigned elapsed=(unsigned)(end-statWindow.start);
    unsigned duration=(unsigned)(end-start);
    if (duration>statWindow.slow) statWindow.slow=duration;
    unsigned freeBytes=vita2d_pool_free_space();
    if(freeBytes<statWindow.minFree)statWindow.minFree=freeBytes;
    statWindow.logic+=logic-start;statWindow.upload+=upload-logic;
    statWindow.draw+=draw-upload;statWindow.swap+=swap-draw;statWindow.wait+=end-swap;
    unsigned n=++statWindow.frames;
    if (marker||elapsed>=1000000||done) {
        record("%s menu=%d tick=%d sync=%d pc=%d level=%d bg=%d lives=%d shield=%d score_raw=%d base=%d "
               "wide=%d reduced=%d frames=%u span_us=%u fps_x10=%u steps=%u rate=%d "
               "max_us=%u avg_us logic=%u canvas=%u render=%u swap=%u wait=%u "
               "objects_max=%u draws_avg=%u vertices_avg=%u edges_avg=%u ship_edges_avg=%u enemy_edges_avg=%u primitives_max=%u clipped_total=%u "
               "pool_min_bytes=%u dropped_batches=%u first_drop_obj=%u missing_tex_batches=%u first_missing_tex=%u "
               "audio_port=%d audio_error=%d",
               marker?"MARK":"PERF",menu,ticks,frame,pc,I(81),I(69),I(74),I(29),I(52),I(75),
               wide,reduced,n,elapsed,(unsigned)(10000000ULL*n/(elapsed?elapsed:1)),statWindow.steps,rate,
               statWindow.slow,(unsigned)(statWindow.logic/n),(unsigned)(statWindow.upload/n),
               (unsigned)(statWindow.draw/n),(unsigned)(statWindow.swap/n),(unsigned)(statWindow.wait/n),
               statWindow.peakObjects,statWindow.draws/n,statWindow.vertices/n,statWindow.edges/n,statWindow.shipEdges/n,statWindow.enemyEdges/n,statWindow.peakFaces,
               statWindow.clipped,statWindow.minFree,statWindow.drops,statWindow.firstDrop,
               statWindow.missing,statWindow.firstMissing,audioPort,audioError);
        if(marker){
            record("CAM position=%.2f,%.2f,%.2f roll=%.2f light=%08x backdrop=%08x",cam.x,cam.y,cam.z,angles.z,light,back);
            int count=0;
            static char dump[32768];int used=0;
            for(int i=1;i<3100;i++){
                Obj *o=objects+i;
                if(!o->exists||(o->hide&&i!=20&&i!=30&&i!=31&&i!=32&&i!=1000))continue;
                if(used>32000)break;
                count++;
                used+=snprintf(dump+used,sizeof dump-used,"obj=%d hidden=%d model=%.63s pos=%.2f,%.2f,%.2f rot=%.1f,%.1f,%.1f scale=%.2f,%.2f,%.2f tex=%d locked=%d solid=%d ghost=%d\n",
                    i,o->hide,o->mesh?o->mesh->name:"primitive",o->pos.x,o->pos.y,o->pos.z,
                    o->rot.x,o->rot.y,o->rot.z,o->scale.x,o->scale.y,o->scale.z,o->part[0].tex,o->locked,o->solid,o->ghost);
            }
            record("SCENE entries=%d truncated=%d\n%.*s",count,used>32000,used,dump);
        }
        resetStats(sceKernelGetProcessTimeWide());
    }
}
