// Wire meshes in the supplied pack frequently contain many coincident
// rings. Weld positions per limb only. UVs for solid draws remain untouched.
typedef struct {Vertex *vertices; uint16_t *pairs; int nv, ne;} Wire;
static Wire *wireCache[256];
static int edgeOrder(const void *a,const void *b){
    U x=*(const U*)a,y=*(const U*)b;
    return (x>y)-(x<y);
}
static int weld(Wire *w,Vertex *v,int nv,uint16_t *tri,int nt) {
    int capacity=1;
    while(capacity<2*nv)capacity*=2;
    int *slots=calloc(capacity,sizeof *slots);
    uint16_t *map=malloc(nv*sizeof *map);
    U *edges=malloc(3*nt*sizeof *edges);
    Vertex *tmp=malloc(nv*sizeof *tmp);
    int count=0,used=0;
    if(!slots||!map||!edges||!tmp)goto fail;
    for(int i=0;i<nv;i++){
        Vertex a=v[i];
        int x=lrintf(a.x*1000),y=lrintf(a.y*1000),z=lrintf(a.z*1000);
        U k=(x*73856093u ^ y*19349663u ^ z*83492791u)&(capacity-1);
        while(slots[k]){
            Vertex b=tmp[slots[k]-1];
            if(lrintf(b.x*1000)==x&&lrintf(b.y*1000)==y&&lrintf(b.z*1000)==z)break;
            k=(k+1)&(capacity-1);
        }
        if(!slots[k]){tmp[used]=a;slots[k]=++used;}
        map[i]=slots[k]-1;
    }
    for(int i=0;i<nt;i++,tri+=4)for(int j=0;j<3;j++){
        U a=map[tri[j]],b=map[tri[(j+1)%3]];
        if(a!=b)edges[count++]=a<b?(a<<16)|b:(b<<16)|a;
    }
    qsort(edges,count,sizeof *edges,edgeOrder);
    int n=0;
    for(int i=0;i<count;i++)if(!i||edges[i]!=edges[i-1])edges[n++]=edges[i];
    w->vertices=malloc(used*sizeof *tmp);
    w->pairs=malloc((n+1)*2*sizeof(uint16_t));
    if(!w->vertices||!w->pairs)goto fail;
    memcpy(w->vertices,tmp,used*sizeof *tmp);
    for(int i=0;i<n;i++){w->pairs[2*i]=edges[i]>>16;w->pairs[2*i+1]=edges[i]&65535;}
    w->nv=used;w->ne=n;
    free(map);free(tmp);free(slots);free(edges);return 1;
fail:
    free(map);free(tmp);free(slots);free(edges);return 0;
}
static int prepareWires(void){
    for(int i=0;i<nf;i++){
        File *f=files+i;
        if(!strstr(f->name,".3ds"))continue;
        Byte *end=f->p+f->n;
        int count=0;
        for(Byte *p=f->p;p<end;){
            U *head=(U*)p;p+=8+head[0]*20+head[1]*8;count++;
        }
        Wire *w=wireCache[i]=calloc(count,sizeof *w);
        if(!w)return 0;
        for(Byte *p=f->p;p<end;){
            U *head=(U*)p;int nv=head[0],nt=head[1];p+=8;
            if(!weld(w++,(Vertex*)p,nv,(uint16_t*)(p+20*nv),nt))return 0;
            p+=20*nv+8*nt;
        }
    }
    return 1;
}
static void lines(U color,Vertex *v,uint16_t *pairs,int n);
static void flushLines(void);
