#define SDL_MAIN_HANDLED
#include "render.h"
#include <SDL2/SDL.h>
static SDL_Renderer *renderer;
static SDL_Surface *surface;
static SDL_Texture *dynamic;
static void flushLines(void){}
static void lines(U col,Vertex *v,uint16_t *p,int count){
    SDL_SetRenderDrawColor(renderer,col&255,(col>>8)&255,(col>>16)&255,col>>24);
    for(int i=0;i<count;i++,p+=2){
        Vertex a=v[p[0]],b=v[p[1]];
        if(a.z>=.1f&&b.z>=.1f)SDL_RenderDrawLineF(renderer,a.x,a.y,b.x,b.y);
    }
}
static void submit(int id, U col, Vertex *v, uint16_t *idx, int count, int wire) {
    File *file = images[id];
    SDL_Texture *tex = NULL;
    if (file) {
        if (!file->tex) {
            int w, h;
            U *buf = decode(file, &w, &h);
            file->tex =
                SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STATIC, w, h);
            SDL_UpdateTexture(file->tex, NULL, buf, w * 4);
            free(buf);
            SDL_SetTextureBlendMode(file->tex, SDL_BLENDMODE_BLEND);
        }
        tex = file->tex;
    } else if (id == 1000)
        tex = dynamic;
    SDL_Color color;
    memcpy(&color, &col, 4);
    for (int i = 0; i < count; i++, idx += 4) {
        SDL_Vertex pts[3];
        for (int j = 0; j < 3; j++) {
            Vertex q = v[idx[j]];
            if (q.z < .1 || fabsf(q.x) > 5000 || fabsf(q.y) > 5000)
                goto skip;
            pts[j] = (SDL_Vertex){{q.x, q.y}, color, {fmaxf(0, fminf(1, q.u)), fmaxf(0, fminf(1, q.v))}};
        }
        if (wire) {
            SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
            for (int j = 0; j < 3; j++)
                SDL_RenderDrawLineF(renderer, pts[j].position.x, pts[j].position.y,
                                    pts[(j + 1) % 3].position.x, pts[(j + 1) % 3].position.y);
        } else
            SDL_RenderGeometry(renderer, tex, pts, 3, NULL, 0);
    skip:;
    }
}
static void capture(int i) {
    if (!renderer) {
        surface = SDL_CreateRGBSurfaceWithFormat(0, 960, 544, 32, SDL_PIXELFORMAT_ABGR8888);
        renderer = SDL_CreateSoftwareRenderer(surface);
        dynamic =
            SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STATIC, 400, 400);
        SDL_SetTextureBlendMode(dynamic, SDL_BLENDMODE_BLEND);
    }
    for (int k = 0; k < 160000; k++)
        if (canvas[k] == 0xff000000)
            canvas[k] = 0;
    SDL_UpdateTexture(dynamic, NULL, canvas, 1600);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    render();
    SDL_RenderPresent(renderer);
    char path[32];
    sprintf(path, "trace%d.bmp", i);
    SDL_SaveBMP(surface, path);
}
