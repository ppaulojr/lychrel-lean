import sys, numpy as np, random
sys.argv=[sys.argv[0]]
import addinv as A
def rref(M, p):
    M=M.copy()%p; r=0; piv=[]
    for col in range(M.shape[1]):
        nz=[i for i in range(r,M.shape[0]) if M[i,col]]
        if not nz: continue
        i=nz[0]; M[[r,i]]=M[[i,r]]; M[r]=(M[r]*pow(int(M[r,col]),-1,p))%p
        for j in range(M.shape[0]):
            if j!=r and M[j,col]: M[j]=(M[j]-M[j,col]*M[r])%p
        piv.append(col); r+=1
        if r==M.shape[0]: break
    return M[:r], piv
def show(kind,p,mp,dom,flag):
    info,sch,B,ords,T,K=A.run(kind,p,0,0,mp,1,dom,flag,verbose=False)
    m=mp
    # visible cells
    vis=np.zeros(sch.ncols,bool); rng=random.Random(5); cnt=0
    while cnt<20000:
        n=rng.randint(8,30)
        x=A.rand_digits(n,rng) if dom=='all' else A.F(A.rand_digits(n-rng.randint(0,1),rng))[0]
        y,o=A.F(x)
        if flag is not None and o!=flag: continue
        cnt+=1
        for j in sch.vec(y): vis[j]=True
    TK=np.array(T+list(K.values()))*vis
    Wv=B*vis
    # basis of Wv modulo TK: rref of [TK; Wv], keep rows whose pivot isn't a TK pivot
    R,piv=rref(np.vstack([TK,Wv]),m)
    RT,pivT=rref(TK,m)
    extra=[R[i] for i in range(len(R)) if piv[i] not in pivT]
    print(info['scheme'],dom,'flag',flag,'m',m,'extra',len(extra))
    for v in extra:
        v=np.where(v>m//2,v-m,v)
        parts=[]
        for key in sch.keys:
            b=sch.index[key]; sz=10 if key[0]=='M' else 100
            blk=v[b:b+sz]
            if np.any(blk):
                if sz==100:
                    ent=[(a,t,int(blk[10*a+t])) for a in range(10) for t in range(10) if blk[10*a+t]]
                    parts.append((key,ent))
                else:
                    parts.append((key,[(d,int(blk[d])) for d in range(10) if blk[d]]))
        print('  vector:')
        for key,ent in parts: print('    ',key,ent)
show('outer',1,10007,'all',0)
