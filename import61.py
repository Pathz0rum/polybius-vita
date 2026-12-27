"""Import a stock 6.1 archive. Python 3.9+, little endian."""
import hashlib,sys,struct,zipfile,pathlib,array
from struct import unpack_from as read,pack
z=zipfile.ZipFile(sys.argv[1])
out=pathlib.Path(sys.argv[2])
out.mkdir(exist_ok=True,parents=True)
b=z.read('POLYBIUS v6-1/POLYBIUS 6-1.EXE')
if hashlib.sha256(b).hexdigest()!='e446e0a756c41d0bdbf35263a661cb1de4e5f878fdeb7401a8cb0e74f614b13e':
    sys.exit('Different executable. This decoder is specific to v6.1.')
i=0x17f000
a={}
while i<len(b):
 n,=struct.unpack_from('<I',b,i);k=b[i+4:i+3+n].decode();i+=4+n
 n,=struct.unpack_from('<I',b,i);a[k]=b[i+4:i+4+n];i+=4+n
d=next(iter(a.values()))
w=struct.unpack('<%di'%(len(d)//4),d);c=w[3597:50257];l=w[50257:]
s=d[5624:13486].split(b'\0')
def fmt(x):
 for start,tag in [(37000,'@'),(23000,'s'),(21000,'f'),(19000,'#'),(17000,'S'),(15000,'F'),(13000,'I'),(12000,'c'),(11000,'b'),(10000,'a')]:
  if x>=start:
   j=x-start
   if tag=='#':return str(w[1024+j])
   if tag=='f':return str(round(struct.unpack_from('<f',d,5448+4*j)[0],4))
   if tag=='s':return repr(s[j])
   return tag+str(j)
 return str(x)
ops=[i for i,x in enumerate(c) if x<10000]
lines=[(i,l[i],c[i],' '.join(map(fmt,c[i+1:j]))) for i,j in zip(ops,ops[1:])]

with (out/'listing.txt').open('w') as f:
    for row in lines: print('%05d L%04d %4d %s'%row,file=f)
def model(v):
    # 3DS main/editor/object/triangular mesh chunks
    result=bytearray()
    def chunks(i,end):
        while i+6<=end:
            tag,n=read('<HI',v,i)
            assert n>=6 and i+n<=end
            yield tag,i+6,i+n
            i+=n
    def visit(i,end):
        for tag,j,k in chunks(i,end):
            if tag in (0x4d4d,0x3d3d):visit(j,k)
            if tag==0x4000:visit(v.index(0,j)+1,k)
            if tag!=0x4100:continue
            parts={t:p for t,p,q in chunks(j,k)}
            if not {0x4110,0x4120}<=parts.keys():continue
            p=parts[0x4110]
            vertices=[read('<fff',v,p+2+12*h) for h in range(read('<H',v,p)[0])]
            uv=[]
            if 0x4140 in parts:
                p=parts[0x4140]
                uv=[read('<ff',v,p+2+8*h) for h in range(read('<H',v,p)[0])]
            p=parts[0x4120]
            faces=read('<H',v,p)[0]
            result.extend(pack('<II',len(vertices),faces))
            for h,(x,y,z) in enumerate(vertices):
                u,t=uv[h] if h<len(uv) else (0,0)
                result.extend(pack('<5f',x,z,y,u,1-t))
            for h in range(faces):
                result.extend(v[p+2+8*h:p+10+8*h])
    visit(0,len(v))
    assert result
    return result
def audio(v):
    fmt,ch,rate,_,block,bits=read('<HHIIHH',v,20)
    pos=12
    while v[pos:pos+4]!=b'data':
        pos+=8+((read('<I',v,pos+4)[0]+1)&~1)
        assert pos<len(v)
    raw=v[pos+8:pos+8+read('<I',v,pos+4)[0]]
    header=pack('<II',rate,ch)
    if fmt==1:
        if bits==16:return header+raw
        assert bits==8
        return header+array.array('h',((x-128)*256 for x in raw)).tobytes()
    assert fmt==2 and ch==1
    pcm=array.array('h')
    for i in range(0,len(raw)-6,block):
        mode,step,x,y=read('<BHhh',raw,i)
        m,n=read('<hh',v,42+4*mode)
        pcm.extend((y,x))
        for val in raw[i+7:i+block]:
            for r in (val>>4,val&15):
                t=int((x*m+y*n)/256)+step*(r if r<8 else r-16)
                y,x=x,max(-32768,min(32767,t))
                pcm.append(x)
                step=max(16,step*[230,230,230,230,307,409,512,614,768,614,512,409,307,230,230,230][r]//256)
    return header+pcm.tobytes()
with (out/'poly61.bin').open('wb') as f:
    f.write(b'P61A'+d)
    def put(k,v):
        f.write(pack('<64sI',k.encode(),len(v))+v)
    for k,v in a.items():
        k=k.lower().replace('\\','/')
        if k.endswith('.wav'):put(k,audio(v))
        if k.endswith('.3ds'):put(k,model(v))
        if k.endswith('.bmp'):put(k,v)
    for k in z.namelist():
        if k.lower().endswith('.dat'):put(k.split('/',1)[1].lower(),z.read(k))
if hashlib.sha256((out/'poly61.bin').read_bytes()).hexdigest()!='1eface19a28937e0823a34a8cb56b91fb8ac85eb55d2c16db441156743c90dca':sys.exit('Pack mismatch. Use the untouched ZIP and little-endian Python.')
print('Imported',len(c)-1,'words',len(lines),'instructions')

