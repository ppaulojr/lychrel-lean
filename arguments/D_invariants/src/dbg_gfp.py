import sys, numpy as np
import gfp as G, addinv as A
info,U,sch=G.run('outer',1,0,0,3,'img',True,verbose=True)
m=3; c=sch.ncols
T,K=A.trivial_and_known(sch,m)
for name,v in K.items():
    for blk in (0,1):
        w=np.zeros(2*c,dtype=np.int64); w[blk*c:(blk+1)*c]=v
        r1=G.gf_rank([u for u in U],m); r2=G.gf_rank([u for u in U]+[w],m)
        print(name,'block',blk,'in U_final:',r1==r2)
