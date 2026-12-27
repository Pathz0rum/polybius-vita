#include "render.h"
static vita2d_texture *dynamic;
static int quiet = 1;
// Keep consecutive segments in a single GXM draw, flushing at material
// boundaries. The transient pool remains valid through the display fence.
static vita2d_color_vertex *batch;
static int lineCount;
static void flushLines(void){
    if(lineCount){
        vita2d_draw_array(SCE_GXM_PRIMITIVE_TRIANGLES,batch,lineCount);
        statWindow.draws++;statWindow.vertices+=lineCount;
        lineCount=0;batch=NULL;
    }
}
static void lines(U col,Vertex *v,uint16_t *p,int n){
    statWindow.faces+=n;
    for(int i=0;i<n;i++,p+=2){
        Vertex a=v[p[0]],b=v[p[1]];
        if(a.z<.1f||b.z<.1f||(a.x<0&&b.x<0)||(a.y<0&&b.y<0)||
          (a.x>=960&&b.x>=960)||(a.y>=544&&b.y>=544)){statWindow.clipped++;continue;}
        // Use filled triangles on SGX. Extend endpoints slightly to join
        // adjacent edges, keeping width constant after projection.
        float dx=b.x-a.x,dy=b.y-a.y,len2=dx*dx+dy*dy;
        if(!(len2>1e-8f && len2<1e20f)){statWindow.clipped++;continue;}
        if(!batch){
            int size=1536*sizeof *batch;
            if(vita2d_pool_free_space()>size+256)batch=vita2d_pool_memalign(size,8);
            if(!batch){if(!statWindow.drops++)statWindow.firstDrop=objectID;return;}
        }
        float scale=.625f/sqrtf(len2);
        float x=dx*scale,y=dy*scale;
        a.x-=x*.5f;a.y-=y*.5f;b.x+=x*.5f;b.y+=y*.5f;
        vita2d_color_vertex *q=batch+lineCount;
        q[0]=(vita2d_color_vertex){a.x+y,a.y-x,.5f,col};
        q[1]=(vita2d_color_vertex){b.x+y,b.y-x,.5f,col};
        q[2]=(vita2d_color_vertex){b.x-y,b.y+x,.5f,col};
        q[3]=q[0];q[4]=q[2];
        q[5]=(vita2d_color_vertex){a.x-y,a.y+x,.5f,col};
        statWindow.edges++;
        if(objectID==30)statWindow.shipEdges++;
        if(objectID>=101&&objectID<=130)statWindow.enemyEdges++;
        lineCount+=6;
        if(lineCount==1536)flushLines();
    }
}
static void submit(int id, U col, Vertex *v, uint16_t *idx, int count, int wire) {
    vita2d_texture *tex = id == 1000 ? dynamic : images[id] ? images[id]->tex : NULL;
    int size = count * 3 * (tex ? 20 : 16);
    statWindow.faces+=count;
    if(!tex&&(id==1000||(id>0&&id<5000&&!solid[id]))){
        if(!statWindow.missing++)statWindow.firstMissing=id;
    }
    void *buf=size+256>vita2d_pool_free_space()?NULL:vita2d_pool_memalign(size,8);
    if(!buf){
        if(!statWindow.drops++)statWindow.firstDrop=objectID;
        return;
    }
    int n = 0;
    for (int i = 0; i < count; i++, idx += 4) {
        if (v[idx[0]].z < .1f || v[idx[1]].z < .1f || v[idx[2]].z < .1f){statWindow.clipped++;continue;}
        for (int j = 0; j < 3; j++) {
            Vertex a = v[idx[j]];
            if (tex)
                ((vita2d_texture_vertex *)buf)[n++] = (vita2d_texture_vertex){a.x, a.y, .5f, a.u, a.v};
            else
                ((vita2d_color_vertex *)buf)[n++] = (vita2d_color_vertex){a.x, a.y, .5f, col};
        }
    }
    if (!n)
        return;
    statWindow.draws++;statWindow.vertices+=n;
    if (tex)
        vita2d_draw_array_textured(tex, SCE_GXM_PRIMITIVE_TRIANGLES, buf, n, col);
    else
        vita2d_draw_array(SCE_GXM_PRIMITIVE_TRIANGLES, buf, n);
}
static void textures(void) {
    dynamic = vita2d_create_empty_texture(400, 400);
    int loaded=0;record("canvas_alloc=%d",dynamic!=NULL);
    for (int i = 0; i < nf; i++) {
        File *f = files + i;
        if (!strstr(f->name, ".bmp"))
            continue;
        int w, h;
        U *pixels = decode(f, &w, &h);
        vita2d_texture *t = f->tex = vita2d_create_empty_texture(w, h);
        if (t && pixels) {
            loaded++;
            Byte *dst = vita2d_texture_get_datap(t);
            for (int j = 0; j < h; j++)
                memcpy(dst + j * vita2d_texture_get_stride(t), pixels + j * w, 4 * w);
            vita2d_texture_set_filters(t, SCE_GXM_TEXTURE_FILTER_LINEAR, SCE_GXM_TEXTURE_FILTER_LINEAR);
            sceGxmTextureSetUAddrMode(&t->gxm_tex, SCE_GXM_TEXTURE_ADDR_REPEAT);
            sceGxmTextureSetVAddrMode(&t->gxm_tex, SCE_GXM_TEXTURE_ADDR_REPEAT);
        }
        else record("texture failure %s %dx%d",f->name,w,h);
        free(pixels);
    }
    record("bitmap textures=%d expected=85",loaded);
}
static SceUID lock;
static int soundthread(SceSize n, void *args) {
    int port = sceAudioOutOpenPort(SCE_AUDIO_OUT_PORT_TYPE_MAIN, 512, 48000, SCE_AUDIO_OUT_MODE_STEREO);
    audioPort=port;
    if (port < 0)
        return 0;
    short samples[1024];
    for (;;) {
        sceKernelWaitSema(lock, 1, NULL);
        if (quiet)
            memset(samples, 0, sizeof samples);
        else
            mix(samples, 512);
        sceKernelSignalSema(lock, 1);
        int result=sceAudioOutOutput(port,samples);
        if(result<0)audioError=result;
        if(result<0)
            sceKernelDelayThread(10000);
    }
}
static void label(const char *s, int y, int scale, U color) {
    int *glyph = (int *)find("arrays/alphabetfin.dat")->p;
    int x = 480 - strlen(s) * 7 * scale / 2;
    // One colored triangle batch per label instead of one draw per lit pixel.
    size_t capacity=strlen(s)*6*7*6*sizeof(vita2d_color_vertex);
    if(capacity+256>vita2d_pool_free_space())return;
    vita2d_color_vertex *v=vita2d_pool_memalign(capacity,8);
    if(!v)return;
    int n=0;
    for (; *s; s++, x += scale * 7) {
        int k = *s >= 'a' ? *s - 96 : *s >= '0' ? *s - 21 : 38;
        for (int i=1;i<=6;i++)for(int j=1;j<=7;j++){
            if(!glyph[k+41*(i+j*7)])continue;
            float left=x+i*scale,top=y+j*scale;
            vita2d_color_vertex tl={left,top,.5f,color},tr={left+scale,top,.5f,color};
            vita2d_color_vertex bl={left,top+scale,.5f,color},br={left+scale,top+scale,.5f,color};
            v[n++]=tl;v[n++]=tr;v[n++]=bl;
            v[n++]=bl;v[n++]=tr;v[n++]=br;
        }
    }
    if(n)vita2d_draw_array(SCE_GXM_PRIMITIVE_TRIANGLES,v,n);
}
static void input(SceCtrlData pad, U edge) {
    memset(key, 0, sizeof key);
    scan = 0;
    int codes[] = {30, 32, 17, 31, 57, 4, 6, 11, 10};
    int on[] = {!!(pad.buttons & SCE_CTRL_LEFT) || pad.lx < 70,
                !!(pad.buttons & SCE_CTRL_RIGHT) || pad.lx > 185,
                !!(pad.buttons & SCE_CTRL_UP) || pad.ly < 70,
                !!(pad.buttons & SCE_CTRL_DOWN) || pad.ly > 185,
                !!((pad.buttons|edge) & SCE_CTRL_CROSS),
                !!(edge & SCE_CTRL_SELECT),
                !!(edge & SCE_CTRL_START),
                !!(edge & SCE_CTRL_TRIANGLE),
                !!(edge & SCE_CTRL_SQUARE)};
    for (int j = 0; j < 9; j++)
        if (on[j])
            key[codes[j]] = 1, scan = codes[j];
}
static void trace(const char *s) {
#ifdef REPLAY
    FILE *fp = fopen(ROOT "test.log", "a");
    if (fp) {
        fprintf(fp, "%s\n", s);
        fclose(fp);
    }
#endif
}
int main(void) {
    sceIoMkdir("ux0:data", 0777);
    sceIoMkdir("ux0:data/poly61", 0777);
    rotateLog();record("Polybius61 build 4 start wire=triangles width=1.25");trace("init");
    int initResult=vita2d_init_advanced(8 << 20);record("vita2d_init=%d pool_requested=8388608",initResult);
    vita2d_set_vblank_wait(1);
    trace("load");
    record("opening poly61.bin");if (!load()) {
        record("ERROR pack missing, corrupt or allocation failed files=%d",nf);
        vita2d_pgf *font = vita2d_load_default_pgf();
        for (int i = 0; i < 600; i++) {
            vita2d_start_drawing();
            vita2d_clear_screen();
            if (font)
                vita2d_pgf_draw_text(font, 80, 260, ~0u, 1,
                                     "Missing data. Copy poly61.bin to ux0:data/poly61/");

#ifdef REPLAY
            vita2d_draw_rectangle(0, 0, 960, 544, 0xff000000);
#endif
            vita2d_end_drawing();
            vita2d_swap_buffers();
            vita2d_wait_rendering_done();
        }
        return 1;
    }
    record("pack OK files=%d",nf);trace("textures");
    if(!prepareWires()){record("wire cache allocation failed");return 1;}
    textures();
    trace("ready");
    settings(0);
    sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG);
    lock = sceKernelCreateSema("mix", 0, 1, 1, NULL);
    SceUID th = sceKernelCreateThread("PCM", soundthread, 0x10000100, 32768, 0, 0, NULL);
    trace("audio");
    int started=th>=0?sceKernelStartThread(th,0,NULL):th;
    record("audio thread=%d start=%d semaphore=%d wide=%d reduced=%d",th,started,lock,wide,reduced);

#ifdef REPLAY
    vita2d_texture *target =
        vita2d_create_empty_texture_rendertarget(960, 544, SCE_GXM_TEXTURE_FORMAT_A8B8G8R8);
#endif
    int menu=1,ticks=0;
    uint64_t phase=0;
#ifdef REPLAY
    int lastTick=-1;
#endif
    U prev = 0, events = 0;
    uint64_t last = sceKernelGetProcessTimeWide();
    int prevMenu=-1;resetStats(last);
    while (!done) {
        statWindow.faces=0;
        uint64_t now = sceKernelGetProcessTimeWide();
        if(now-last>1000000&&frame){record("gap_us=%u",(unsigned)(now-last));menu=1;}
        uint64_t delta=now-last;
        last = now;
        if (!ticks)
            trace("ctrl");
        SceCtrlData pad = {0};
        sceCtrlPeekBufferPositive(0, &pad, 1);
        U edge = pad.buttons & ~prev;
        prev = pad.buttons;
        if (edge & SCE_CTRL_RTRIGGER)
            menu = 1;
        if (menu) {
            if (edge & (SCE_CTRL_LEFT | SCE_CTRL_RIGHT))
                setRotation(screenRotation ^ 1);
            if (edge & SCE_CTRL_TRIANGLE)
                reduced ^= 1;
            if (edge & SCE_CTRL_SQUARE)
                wide ^= 1;
            if (edge & SCE_CTRL_CIRCLE)
                break;
            if (edge & SCE_CTRL_CROSS) {
                menu = 0;
                record("rotation=%s saved=%d",screenRotation?"screen":"ship",settings(1));
            }
            events = 0;
        } else
            events |= edge;
        sceKernelWaitSema(lock, 1, NULL);
        quiet = menu;
        sceKernelSignalSema(lock, 1);
        if(menu!=prevMenu){delta=0;phase=1000000;}
        if(menu!=prevMenu){record("menu=%d tick=%d wide=%d reduced=%d",menu,ticks,wide,reduced);prevMenu=menu;}
        if (!menu) {
            // Clock the VM from elapsed microseconds, independent of presentation.
            // Limit catch-up after stalls and avoid replaying button edges.
            phase+=(delta>100000?100000:delta)*rate;
            if(phase>4000000)phase=4000000;
            while(phase>=1000000){
                phase-=1000000;
                input(pad, events);
                events = 0;
#ifdef REPLAY
                memset(key, 0, sizeof key);
                if (playlevel(ticks)) {
                    trace("Reached level two");
                    done = 1;
                    break;
                }
#endif
                sceKernelWaitSema(lock, 1, NULL);
                if (ticks < 3)
                    trace("tick");
                int ok = step();statWindow.steps++;
                sceKernelSignalSema(lock, 1);
                if (!ok) {
                    done = 1;
                    break;
                }
                ticks++;
#ifdef REPLAY
                if (ticks % 50 == 0) {
                    FILE *f = fopen(ROOT "test.log", "a");
                    if (f) {
                        fprintf(f, "%d %d %d %d %d\n", ticks, pc, I(52), I(75), I(29));
                        fclose(f);
                    }
                }
#endif
            }
        }
        if (!ticks)
            trace("predraw");
        uint64_t logicEnd=sceKernelGetProcessTimeWide();
        if (dynamic && !menu && dirtyCanvas) {
            dirtyCanvas=0;
            U *dst = vita2d_texture_get_datap(dynamic);
            for (int i = 0; i < 160000; i++)
                dst[i] = canvas[i] == 0xff000000 ? 0 : canvas[i];
        }
        uint64_t uploadEnd=sceKernelGetProcessTimeWide();
        vita2d_set_clear_color(reduced ? 0xff000000 : back | 0xff000000);

#ifdef REPLAY
        int snap =
            target && (ticks == 51 || ticks == 311 || ticks == 751 || ticks == 5771) && lastTick!=ticks;
        lastTick=ticks;
        if (snap)
            vita2d_start_drawing_advanced(target, 0);
        else
#endif
            vita2d_start_drawing();
        vita2d_clear_screen();
        if (menu) {
            trace("label");
            label("photosensitivity warning", 70, 5, 0xff71ccff);
            label("flashing lights and patterns may trigger seizures", 157, 2, ~0u);
            label("reduced flashing does not remove all risk", 187, 2, ~0u);
            label(reduced ? "triangle   reduced flashing on" : "triangle   reduced flashing off", 260, 3,
                  0xffb8ff96);
            label(wide ? "square   full width" : "square   original 4 by 3", 300, 3, 0xffb8ff96);
            label(screenRotation ? "left right   rotation screen" : "left right   rotation ship",
                  340, 3, 0xffb8ff96);
            label("cross   continue     circle   exit", 390, 3, ~0u);
            label("start coin   cross fire   r pause", 454, 2, ~0u);
        } else {
            render();
            if (!wide) {
                vita2d_draw_rectangle(0, 0, 117, 544, 0xff000000);
                vita2d_draw_rectangle(843, 0, 117, 544, 0xff000000);
            }
        }

#ifdef REPLAY

        if (snap) {
            vita2d_end_drawing();
            vita2d_wait_rendering_done();
            char path[80];
            sprintf(path, ROOT "frame%d.raw", ticks);
            FILE *f = fopen(path, "wb");
            if (f) {
                static U row[960];
                for (int y = 0; y < 544; y++) {
                    memcpy(row, (U *)vita2d_texture_get_datap(target) + 960 * y, 3840);
                    fwrite(row, 4, 960, f);
                }
                fclose(f);
            }
            vita2d_start_drawing();
        }
        vita2d_draw_rectangle(0, 0, 960, 544, 0xff000000);
#endif
        vita2d_end_drawing();
        uint64_t drawEnd=sceKernelGetProcessTimeWide();
        vita2d_swap_buffers();
        uint64_t swapEnd=sceKernelGetProcessTimeWide();
        vita2d_wait_rendering_done();
        if(statWindow.faces>statWindow.peakFaces)statWindow.peakFaces=statWindow.faces;
        logFrame(now,logicEnd,uploadEnd,drawEnd,swapEnd,menu,ticks,edge&SCE_CTRL_LTRIGGER);
#ifdef REPLAY
        menu = 0;
#endif
    }
    record("exit ticks=%d pc=%d",ticks,pc);sceKernelExitProcess(0);
    return 0;
}
