// Project source mesh vertices once per limb. Submit screen-space triangles to GXM.
typedef struct {
    float x, y, z, u, v;
} Vertex;
#include "wire.h"
static void submit(int, U, Vertex *, uint16_t *, int, int);
typedef struct {
    V s, c;
} Rotation;
static Rotation rot(V a) {
    if(a.x==0&&a.y==0&&a.z==0)return (Rotation){{0,0,0},{1,1,1}};
    return (Rotation){{sinf(a.x * RAD), sinf(a.y * RAD), sinf(a.z * RAD)},
                      {cosf(a.x * RAD), cosf(a.y * RAD), cosf(a.z * RAD)}};
}
static inline V turn(V p, Rotation r) {
    float y = p.y * r.c.x - p.z * r.s.x, z = p.y * r.s.x + p.z * r.c.x;
    float x = p.x * r.c.y + z * r.s.y;
    return (V){x * r.c.z - y * r.s.z, x * r.s.z + y * r.c.z, z * r.c.y - p.x * r.s.y};
}
static inline V plus(V a, V b) { return (V){a.x + b.x, a.y + b.y, a.z + b.z}; }
static Rotation view;
static float focus;
static Vertex points[65536];
static Vertex quads[] = {{-.5, .5, 0, 0, 0}, {.5, .5, 0, 1, 0}, {.5, -.5, 0, 1, 1}, {-.5, -.5, 0, 0, 1}};
static uint16_t corners[] = {0, 1, 2, 0, 0, 2, 3, 0};
static int cmp(const void *x, const void *y) {
    Obj *a = *(Obj **)x, *b = *(Obj **)y;
    if(a->locked!=b->locked)return a->locked-b->locked;
    return (a->pos.z < b->pos.z) - (a->pos.z > b->pos.z);
}
static void part(Obj *o, int h, Vertex *src, int nv, uint16_t *faces, int nt, float w, float height) {
    Limb *l = o->part + (h & 63);
    if (l->hide || nv > 65535)
        return;
    Wire *wire=NULL;
    if(o->mesh&&!o->solid){
        wire=wireCache[o->mesh-files]+h;
        nv=wire->nv;src=wire->vertices;
    }
    Rotation lr = rot(l->rot), base = rot(o->base), r = rot(o->rot);
    V offset = {o->pos.x - cam.x, o->pos.y - cam.y, o->pos.z - cam.z};
    if (o->locked)
        offset = o->pos;
    for (int i = 0; i < nv; i++) {
        Vertex v = src[i];
        V a = plus(turn((V){v.x * w, v.y * height, v.z}, lr), l->pos);
        a = turn(a, base);
        a.x *= o->scale.x;
        a.y *= o->scale.y;
        a.z *= o->scale.z;
        a = plus(turn(a, r), offset);
        if (!o->locked)
            a = turn(a, view);
        float f = (o->locked ? 446 : focus) / fmaxf(.1f, a.z);
        points[i] = (Vertex){480 + a.x * f, 272 - a.y * f, a.z, v.u * o->du + o->u, v.v * o->dv + o->v};
    }
    int t = l->tex ? l->tex : o->part[0].tex;
    if ((unsigned)t >= 6000)
        t = 0;
    U col = l->color ? l->color : solid[t] ? solid[t] : 0xffffffff;
    if (t == 1000)
        for (int i = 0; i < nv; i++) {
            points[i].u *= cropw / 400.f;
            points[i].v *= croph / 400.f;
        }
    if (!reduced && light != 0xffffffffu) {
        U rgb = 0;
        for (int j = 0; j < 24; j += 8)
            rgb |= ((((col >> j) & 255) * ((light >> j) & 255)) / 255) << j;
        col = rgb | 0xff000000u;
    }
    if (o->ghost)
        col = (col & 0xffffff) | 0xa0000000;
    if (reduced)
        col = (col & 0xff000000) | ((col >> 1) & 0x7f7f7f);
    if(wire)lines(col,points,wire->pairs,wire->ne);
    else {flushLines();submit(t,col,points,faces,nt,0);}
}
static void render(void) {
    static Obj *order[3100];
    int n = 0;
    view = rot((V){-angles.x, -angles.y, -angles.z});
    focus = 446;
    for (int i = 1; i < 3100; i++) {
        Obj *o = objects + i;
        if (o->exists && !o->hide && !(reduced && i == 500))
            order[n++] = o;
    }
    #ifdef VITA
    if((unsigned)n>statWindow.peakObjects)statWindow.peakObjects=n;
#endif
    qsort(order, n, sizeof *order, cmp);
    for (int j = 0; j < n; j++) {
        Obj *o = order[j];
#ifdef VITA
        objectID=o-objects;
#endif
        if (o->cylinder) {
            Vertex ring[66];
            uint16_t idx[256];
            for (int i = 0; i <= 32; i++) {
                float r = i * 11.25f * RAD;
                for (int j = 0; j < 2; j++)
                    ring[2 * i + j] = (Vertex){o->w * .5f * cosf(r), o->h * (j - .5f),
                                               o->w * .5f * sinf(r), i / 32.f, j};
                if (i < 32)
                    for (int j = 0; j < 8; j++)
                        idx[i * 8 + j] = i * 2 + (int[]){0, 1, 2, 0, 1, 2, 3, 0}[j];
            }
            part(o, 0, ring, 66, idx, 64, 1, 1);
        } else if (o->mesh) {
            Byte *p = o->mesh->p, *end = p + o->mesh->n;
            int h = 0;
            while (p < end) {
                U *head = (U *)p;
                int nv = head[0], nt = head[1];
                p += 8;
                part(o, h++, (Vertex *)p, nv, (uint16_t *)(p + nv * 20), nt, 1, 1);
                p += nv * 20 + nt * 8;
            }
        } else
            for (int h = 0; h <= o->n; h++)
                part(o, h, quads, 4, corners, 2, h >= 3 ? 4 : o->w, h >= 3 ? 6 : o->h);
    }
    flushLines();
}
static U *decode(File *file, int *w, int *h) {
    Byte *p = file->p;
    int offset;
    memcpy(&offset, p + 10, 4);
    memcpy(w, p + 18, 4);
    memcpy(h, p + 22, 4);
    U *out = malloc(*w * *h * 4);
    for (int y = 0; y < *h; y++)
        for (int x = 0; x < *w; x++) {
            Byte *b = p + offset + (*h - y - 1) * ((*w * 3 + 3) & ~3) + 3 * x;
            U v = b[2] + 256 * b[1] + 65536 * b[0];
            out[y * *w + x] = v ? v | 0xff000000 : 0;
        }
    // Small red numerals shrink to roughly 9x13 pixels. Keep red in
    // transparent border samples to avoid black fringes during filtering.
    if(w && *w==20 && *h==30 && strstr(file->name,"poly num")){
        U copy[600];memcpy(copy,out,sizeof copy);
        for(int y=1;y<29;y++)for(int x=1;x<19;x++){
            int k=y*20+x;
            U a=copy[k]&255;
            U side=0;
            for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){
                U m=copy[k+j*20+i]&255;if(m>side)side=m;
            }
            if(a<side/2)a=side/2;
            out[k]=(a<<24)|255u;
        }
    }
    return out;
}
