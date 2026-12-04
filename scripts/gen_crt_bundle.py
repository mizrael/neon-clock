import base64,re,struct,sys
def tlv(b,i):
    tag=b[i]; l=b[i+1]; j=i+2
    if l&0x80:
        n=l&0x7f; l=int.from_bytes(b[j:j+n],'big'); j+=n
    return tag,j,j+l
def children(b,start,end):
    i=start
    while i<end:
        tag,s,e=tlv(b,i); yield tag,i,s,e; i=e
pems=re.findall(r'-----BEGIN CERTIFICATE-----(.*?)-----END CERTIFICATE-----',open(sys.argv[1]).read(),re.S)
out=[]
for p in pems:
    der=base64.b64decode(''.join(p.split()))
    _,s,e=tlv(der,0); _,ts,te=tlv(der,s)
    f=list(children(der,ts,te))
    if f[0][0]==0xA0: f=f[1:]
    subj=der[f[4][1]:f[4][3]]; spki=der[f[5][1]:f[5][3]]
    out.append((subj,spki))
out.sort(key=lambda x:x[0])
b=struct.pack('>H',len(out))+b''.join(struct.pack('>HH',len(n),len(k))+n+k for n,k in out)
open(sys.argv[2],'wb').write(b); print(len(out),'certs',len(b),'bytes')
