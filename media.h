typedef struct {
    float x, y, z;
} V;
typedef struct {
    V pos, rot;
    int tex, hide, plane;
    U color;
} Limb;
typedef struct {
    int locked, cylinder, exists, hide, ghost, solid, n;
    File *mesh;
    V pos, rot, scale, base;
    float w, h, u, v, du, dv;
    Limb part[64];
} Obj;
static Obj objects[3100];
static V cam, angles;
static int dirtyCanvas=1;
static int bitmap, cropw = 400, croph = 400;
static U canvas[400 * 400], ink, bg, solid[6000], light = ~0u, back;
static File *images[6000];
typedef struct {
    File *f;
    int playing, loop, speed, vol;
    double pos;
} Sound;
static Sound sounds[1024];
static int soundlist[1024], ns;
static void mix(short *out, int len) {
    int sum[1024] = {0};
    for (int j = 0; j < ns; j++) {
        Sound *s = sounds + soundlist[j];
        if (!s->playing)
            continue;
        int *head = (int *)s->f->p, ch = head[1], n = (s->f->n - 8) / (ch * 2);
        short *pcm = (short *)(head + 2);
        double inc = (s->speed ? s->speed : head[0]) / 48000.;
        for (int i = 0; i < len; i++) {
            if (s->pos >= n) {
                if (s->loop)
                    s->pos -= n;
                else {
                    s->playing = 0;
                    break;
                }
            }
            int k = (int)s->pos * ch;
            int next = k + ch < n * ch ? k + ch : s->loop ? 0 : k;
            float frac = (float)(s->pos - (int)s->pos);
            for (int c = 0; c < 2; c++) {
                int h = c % ch;
                float v = pcm[k + h] + frac * (pcm[next + h] - pcm[k + h]);
                sum[2 * i + c] += (int)(v * s->vol / 510.f);
            }
            s->pos += inc;
        }
    }
    for (int i = 0; i < len * 2; i++)
        out[i] = sum[i] > 32767 ? 32767 : sum[i] < -32768 ? -32768 : sum[i];
}
static void dot(int x, int y) {
    if ((unsigned)x < 400 && (unsigned)y < 400)
        canvas[400 * y + x] = ink;
}
static Obj *create(int id) {
    Obj *o = objects + id;
    memset(o, 0, sizeof *o);
    o->exists = 1;
    o->scale = (V){1, 1, 1};
    o->du = o->dv = 1;
    return o;
}
static int media(int op, int *arg) {
    int p[8] = {0};
    for (int i = 0; i < 8 && arg[i] >= 10000 && arg[i] < 24000; i++)
        p[i] = arg[i];
    int a = iv[p[0]], b = iv[p[1]], c = iv[p[2]], d = iv[p[3]], e = iv[p[4]];
    float x = fv[p[1]], y = fv[p[2]], z = fv[p[3]];
    Obj *o = objects + ((unsigned)a < 3100 ? a : 0), *q = objects + ((unsigned)b < 3100 ? b : 0);
    Limb *l = o->part + (b & 63);
    Sound *s = sounds + (a & 1023);
    switch (op) {
    case 224:
    case 1501:
    case 1005:
        break;
    case 1006:
        bitmap = a;
        break;
    case 227:
        ink = a;
        bg = b;
        break;
    case 212:
        if (bitmap == 1)
            for (int i = 0; i < 160000; i++)
                canvas[i] = bg | 0xff000000;
        break;
    case 208:
        for (int j = b; j <= d; j++)
            for (int i = a; i <= c; i++)
                dot(i, j);
        break;
    case 210:
    case 216:
        for (int i = 0; i < 1600; i++)
            dot(a + c * cosf(i * .003927f), b + (op == 210 ? c : d) * sinf(i * .003927f));
        break;
    case 219:
        if (a == 1000) {
            dirtyCanvas=1;
            cropw = d;
            croph = e;
            break;
        }
        if (a >= 0 && a < 6000)
            solid[a] = bg | 0xff000000;
        break;
    case 220:
        if (b >= 0 && b < 6000)
            images[b] = find(sv[p[0]]);
        break;
    case 3001:
        if ((unsigned)b < 1024) {
            File *f = find(sv[p[0]]);
            if (f && !sounds[b].f)
                soundlist[ns++] = b;
            sounds[b] = (Sound){.f = f, .vol = 255};
        }
        break;
    case 3003:
    case 3007:
        if (s->f) {
            s->playing = 1;
            s->pos = 0;
            s->loop = op == 3007;
        }
        break;
    case 3004:
        s->playing = 0;
        break;
    case 3008:
        if (b >= 0 && b <= 100)
            s->vol = (int)(b * 2.55);
        break;
    case 3009:
        s->speed = b;
        break;
    case 3051:
        iv[p[0]] = sounds[b & 1023].f != NULL;
        break;
    case 3052:
        iv[p[0]] = sounds[b & 1023].playing;
        break;
    case 7000:
        if ((unsigned)b < 3100)
            create(b)->mesh = find(sv[p[0]]);
        break;
    case 7002:
    case 7004:
        break;
    case 7011:
        l->plane = 1;
        if (b > o->n && b < 64)
            o->n = b;
        break;
    case 7012:
        l->tex = c;
        break;
    case 7013:
        l->pos = (V){y, z, fv[p[4]]};
        break;
    case 7014:
        l->rot = (V){y, z, fv[p[4]]};
        break;
    case 7018:
        l->color = c;
        break;
    case 7019:
    case 7020:
        l->hide = op == 7019;
        break;
    case 7021:
        o->pos = (V){x, y, z};
        break;
    case 7022:
        o->rot = (V){x, y, z};
        break;
    case 7023:
    case 7024:
        o->hide = op == 7023;
        break;
    case 7025:
    case 7026:
        o->ghost = op == 7025;
        break;
    case 7028:
        o->rot.x = x;
        break;
    case 7029:
        o->rot.y = x;
        break;
    case 7030:
        o->rot.z = x;
        break;
    case 7031:
        o->scale = (V){x * .01f, y * .01f, z * .01f};
        break;
    case 7032:
        o->locked = 1;
        break;
    case 7035:
        o->part[0].tex = b;
        break;
    case 7037:
    case 7076:
        break;
    case 7040:
    case 7048:
    case 7049:
        o->solid = b;
        break;
    case 7044:
        if ((unsigned)a < 3100) {
            o = create(a);
            o->cylinder = 1;
            o->solid = 1;
            o->w = o->h = x;
        }
        break;
    case 7046:
        if ((unsigned)a < 3100) {
            o = create(a);
            o->w = x;
            o->h = y;
            o->solid = 1;
        }
        break;
    case 7051:
        cam = (V){fv[p[0]], x, y};
        break;
    case 7052:
        angles = (V){0, 0, 0};
        break;
    case 7053:
        angles = (V){fv[p[0]], x, y};
        break;
    case 7057:
        angles.z = fv[p[0]];
        break;
    case 7201:
        o->u += x;
        o->v += y;
        break;
    case 7203:
        o->du = x;
        o->dv = y;
        break;
    case 7511:
        iv[p[0]] = q->exists;
        break;
    case 7512:
        fv[p[0]] = q->pos.x;
        break;
    case 7513:
        fv[p[0]] = q->pos.y;
        break;
    case 7514:
        fv[p[0]] = q->pos.z;
        break;
    case 7517:
        fv[p[0]] = q->rot.z;
        break;
    case 7545:
        fv[p[0]] = angles.z;
        break;
    case 7616:
        o->rot.z = atan2f(o->pos.x - x, y - o->pos.y) / RAD;
        break;
    case 7617:
        o->pos.x -= sinf(o->rot.z * RAD) * x;
        o->pos.y += cosf(o->rot.z * RAD) * x;
        break;
    case 7618:
        o->base = o->rot;
        o->rot = (V){0};
        break;
    case 7674:
        iv[p[0]] = fabsf(q->pos.x) < 200 && fabsf(q->pos.y) < 150;
        break;
    case 7911:
        break;
    case 7912:
        light = a;
        break;
    case 7921:
        break;
    case 7924:
        back = a;
        break;
    default:
        return 0;
    }
    return 1;
}
