// Polybius 6.1 native runtime. Import only a trusted, locally generated pack.
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef VITA
#include <psp2/audioout.h>
#include <psp2/ctrl.h>
#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
#include <vita2d.h>
unsigned int _newlib_heap_size_user = 96 * 1024 * 1024;
#define ROOT "ux0:data/poly61/"
#else
#define ROOT ""
#endif
#define RAD .01745329252f
typedef uint32_t U;
typedef unsigned char Byte;
typedef struct {
    char name[64];
    int n;
    Byte *p;
    void *tex;
} File;
static File files[256];
static int nf;
static union {
    int w[96917];
    float f[96917];
    char str[387668];
} db;
static int *code = db.w + 3597, pc, ret[128], sp, rate = 30, delay, done, frame, reduced, wide;
static int key[256], scan, iv[24000], lastarr;
static float fv[24000];
static char *sv[24000], strings[128][128];
#define I(n) iv[13000 + (n)]
#define F(n) fv[15000 + (n)]
static File *find(const char *s) {
    for (int i = 0; i < nf; i++)
        if (!strcasecmp(files[i].name, s))
            return files + i;
    return NULL;
}
// The decoder below is specific to the verified stock distribution.
static int validpack(FILE *f) {
    static Byte chunk[32768];
    U table[256], crc = ~0u;
    for (U i = 0; i < 256; i++) {
        U x = i;
        for (int k = 0; k < 8; k++)
            x = (x >> 1) ^ ((x & 1) ? 0xedb88320u : 0u);
        table[i] = x;
    }
    size_t total = 0, n;
    while ((n = fread(chunk, 1, sizeof chunk, f))) {
        total += n;
        for (size_t j = 0; j < n; j++)
            crc = table[(crc ^ chunk[j]) & 255] ^ (crc >> 8);
    }
    rewind(f);
    return total == 26882716 && ~crc == 0xd7d5233cu;
}
static int load(void) {
    FILE *f = fopen(ROOT "poly61.bin", "rb");
    char tag[4];
    if (!f || !validpack(f) || !fread(tag, 4, 1, f) || memcmp(tag, "P61A", 4) ||
        !fread(&db, sizeof db, 1, f))
        return 0;
    while (nf < 256) {
        File *a = files + nf;
        if (!fread(a->name, 64, 1, f))
            break;
        if (!fread(&a->n, 4, 1, f) || a->n <= 0 || a->n > 16000000 || !(a->p = calloc(1, a->n + 4)) ||
            !fread(a->p, a->n, 1, f))
            return 0;
        nf++;
    }
    fclose(f);
    for (int i = 0; i < 338; i++)
        iv[19000 + i] = db.w[1024 + i];
    for (int i = 0; i < 44; i++)
        fv[21000 + i] = db.f[1362 + i];
    char *s = db.str + 5624;
    for (int i = 0; i < 677; i++) {
        sv[23000 + i] = s;
        s += strlen(s) + 1;
    }
    for (int i = 0; i < 64; i++) {
        sv[12000 + i] = strings[i];
        sv[17000 + i] = strings[64 + i];
    }
    return nf == 209;
}
typedef struct {
    int x, y, z, n, *v;
    char (*s)[64];
} Array;
static Array arrays[24000];
static void transfer(int id, const char *name, int save) {
    Array *a = arrays + id;
    File *src = find(name);
    if (!src)
        return;
    char path[128];
    snprintf(path, sizeof path, ROOT "%s", strrchr(name, '/') + 1);
    FILE *f = fopen(path, save ? "wb" : "rb");
    if (save && !f)
        return;
    if (a->s) {
        char *s = (char *)src->p;
        for (int j = 0; j < a->n; j++) {
            if (save)
                fprintf(f, "%s\r\n", a->s[j]);
            else if (f) {
                if (fgets(a->s[j], 64, f))
                    a->s[j][strcspn(a->s[j], "\r\n")] = 0;
            } else {
                int n = strcspn(s, "\r\n");
                memcpy(a->s[j], s, n < 63 ? n : 63);
                s += n;
                if (*s == '\r')
                    s++;
                if (*s == '\n')
                    s++;
            }
        }
    } else if (save)
        fwrite(a->v, 4, a->n, f);
    else if (f)
        fread(a->v, 4, a->n, f);
    else
        memcpy(a->v, src->p, src->n < a->n * 4 ? src->n : a->n * 4);
    if (f)
        fclose(f);
}
#include "media.h"
#ifdef VITA
#include "logging.h"
#endif
#if defined(VITA) || defined(ROTATION_TEST)
#include "rotation.h"
#endif
static unsigned seed = 1;
static float wrap(float v) { return v - 360 * floorf(v / 360); }
static int step(void) {
    if (delay > 0) {
        delay -= 1000 / rate;
        return 1;
    }
    for (int fuel = 0; fuel < 3000000; fuel++) {
        int at = pc, op = code[pc++], *p = code + pc;
        while (code[pc] >= 10000)
            pc++;
#define D iv[p[0]]
#define R fv[p[0]]
#define S sv[p[0]]
#define A iv[p[1]]
#define B iv[p[2]]
#define X fv[p[1]]
#define Y fv[p[2]]
#define J(i) pc = p[i] - 37000
        switch (op) {
        case 1:
            if (!D)
                J(1);
            break;
        case 2:
        case 6:
            J(0);
            break;
        case 7:
            D += B;
            if (B > 0 ? D > A : D < A)
                J(3);
            break;
        case 8:
            J(1);
            break;
        case 41:
            if (sp >= 128)
                goto fail;
            ret[sp++] = pc;
            J(0);
            break;
        case 42:
            sp = 0;
            J(0);
            break;
        case 43:
            if (!sp)
                goto fail;
            pc = ret[--sp];
            break;
        case 54:
            R = X * X;
            break;
        case 61:
            D = B ? A / B : 0;
            break;
        case 64:
            R = A / Y;
            break;
        case 65:
            R = B ? X / B : 0;
            break;
        case 66:
            R = Y ? X / Y : 0;
            break;
        case 71:
            D = A * B;
            break;
        case 74:
            R = A * Y;
            break;
        case 75:
            R = X * B;
            break;
        case 76:
            R = X * Y;
            break;
        case 81:
            D = A + B;
            break;
        case 84:
            R = A + Y;
            break;
        case 85:
            R = X + B;
            break;
        case 86:
            R = X + Y;
            break;
        case 87:
            snprintf(S, 128, "%s%s", sv[p[1]], sv[p[2]]);
            break;
        case 91:
            D = A - B;
            break;
        case 94:
            R = A - Y;
            break;
        case 95:
            R = X - B;
            break;
        case 96:
            R = X - Y;
            break;
        case 101:
            D = A == B;
            break;
        case 102:
            D = X == Y;
            break;
        case 103:
            D = !strcmp(sv[p[1]], sv[p[2]]);
            break;
        case 111:
            D = A > B;
            break;
        case 112:
            D = X > Y;
            break;
        case 113:
            D = A >= B;
            break;
        case 115:
            D = A < B;
            break;
        case 116:
            D = X < Y;
            break;
        case 117:
            D = A <= B;
            break;
        case 119:
            D = A != B;
            break;
        case 121:
            D = strcmp(sv[p[1]], sv[p[2]]) != 0;
            break;
        case 123:
            D = A && B;
            break;
        case 124:
            D = A || B;
            break;
        case 131:
            D = A == Y;
            break;
        case 133:
            D = A > Y;
            break;
        case 134:
            D = X > B;
            break;
        case 138:
            D = X < B;
            break;
        case 140:
            D = X <= B;
            break;
        case 151:
            D = A;
            break;
        case 152:
            R = X;
            break;
        case 153:
            memmove(S, sv[p[1]], strlen(sv[p[1]]) + 1);
            break;
        case 154:
            D = (int)X;
            break;
        case 155:
            R = A;
            break;
        case 203:
            D = (Byte)*sv[p[1]];
            break;
        case 213:
            done = 1;
            return 0;
        case 237:
            S[0] = B > 0 && B <= strlen(sv[p[1]]) ? sv[p[1]][B - 1] : 0;
            S[1] = 0;
            break;
        case 250:
            D = scan;
            break;
        case 257:
            R = sqrtf(X);
            break;
        case 259:
            frame++;
            return 1;
        case 312:
            snprintf(S, 128, "%d", A);
            break;
        case 321:
            R = atof(sv[p[1]]);
            break;
        case 331:
            R = cos(X * 0.01745);
            break;
        case 332:
            R = cos(A * 0.01745);
            break;
        case 341:
            R = sin(X * 0.01745);
            break;
        case 342:
            R = sin(A * 0.01745);
            break;
        case 368:
            R = fabsf(X);
            break;
        case 390:
            seed = seed * 214013 + 2531011;
            D = A >= 0 ? ((seed >> 16) & 32767) % (A + 1) : 0;
            break;
        case 391:
            D = 0xff000000u | (A & 255) | ((B & 255) << 8) | ((iv[p[3]] & 255) << 16);
            break;
        case 403:
            break;
        case 407:
            rate = D > 0 && D <= 120 ? D : 60;
            break;
        case 410:
            delay = D - 1000 / rate;
            return 1;
        case 412:
            D++;
            break;
        case 422:
            D--;
            break;
        case 501:
        case 502:
        case 503:
        case 521:
        case 522: {
            Array *a = arrays + p[0];
            int dims = op % 10;
            a->x = A + 1;
            a->y = dims > 1 ? B + 1 : 1;
            a->z = dims > 2 ? iv[p[3]] + 1 : 1;
            a->n = (A + 1) * a->y * a->z;
            if (op >= 521)
                a->s = calloc(a->n, 64);
            else
                a->v = calloc(a->n, 4);
        } break;
        case 561:
        case 562:
        case 571:
        case 572:
        case 661:
        case 662:
        case 663:
        case 671:
        case 672: {
            int read = op >= 600, n = op % 10;
            lastarr = p[read];
            Array *a = arrays + lastarr;
            int idx = iv[p[read + 1]];
            if (n >= 2)
                idx += a->x * iv[p[read + 2]];
            if (n >= 3)
                idx += a->x * a->y * iv[p[read + 3]];
            if (idx < 0 || idx >= a->n)
                idx = 0;
            if (a->s) {
                if (read)
                    strcpy(S, a->s[idx]);
                else
                    snprintf(a->s[idx], 64, "%s", sv[p[n + 1]]);
            } else if (read)
                D = a->v[idx];
            else
                a->v[idx] = iv[p[n + 1]];
        } break;
        case 5001:
        case 5003:
        case 5004:
        case 5006:
            transfer(lastarr, S, op >= 5004);
#if defined(VITA) || defined(ROTATION_TEST)
            if (lastarr == 13022 && arrays[lastarr].n > 4)
                syncRotation(op >= 5004);
#endif
            break;
        case 4501:
        case 4502:
        case 4503:
        case 4504:
        case 4508:
            D = key[(int[]){17, 31, 30, 32, 0, 0, 0, 57}[op - 4501]];
            break;
        case 4509:
            D = key[A & 255];
            break;
        case 4521:
        case 4522:
        case 4523:
        case 4524:
        case 4525:
            D = key[(int[]){30, 32, 17, 31, 57}[op - 4521]];
            break;
        case 7952:
            R = wrap(X);
            break;
        default:
            if (!media(op, p))
                goto fail;
        }
        continue;
    fail:
        #ifdef VITA
        record("VM fault opcode=%d pc=%d",op,at);
#endif
        printf("fault %d at %d\n", op, at);
        return 0;
    }
    #ifdef VITA
    record("VM instruction budget exceeded pc=%d",pc);
#endif
    printf("fuel at %d\n", pc);
    return 0;
}
#undef A
#undef B
#undef S
#undef D
#undef X
#undef Y
#undef R
#include "platform.h"
