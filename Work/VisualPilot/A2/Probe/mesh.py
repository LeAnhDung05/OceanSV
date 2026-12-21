from pathlib import Path
import struct,numpy as np
base=Path(__file__).resolve().parents[1]
def read(name='Content/Art/Island.osm'):
 with (base/'Trial'/name).open('rb') as f:
    assert f.read(4)==b'OSM2'
    for _ in range(struct.unpack('<I',f.read(4))[0]):
        k,n,m=struct.unpack('<24sII',f.read(32))
        yield k.rstrip(b'\0').decode(),np.fromfile(f,'<f4',n*13).reshape(n,13),np.fromfile(f,'<u4',m).reshape(-1,3)
if __name__=='__main__':
 for k,v,f in read():
    if k not in ('Bamboo','MossSlab','Taro','Banana','ShadeGrass','Sedge','FineGrass','GrassA','GrassB','WoodSorrel','BambooMat','Litter','WildFernC','SunDaisy'):continue
    print(k,len(v),len(f),v[:,:3].min(0),v[:,:3].max(0),np.unique(v[:,8]),'r=',np.linalg.norm(v[:,:2],axis=1).max())
    if k=='Bamboo':
        t=v[v[:,8]==7]
        for i in np.where((t[:,2]<-84.99)&(t[:,6]==0))[0]:
            rows=t[i:i+21*32,:3].reshape(-1,8,3).mean(axis=1)
            p=np.array([np.interp(30,rows[:,2],a)for a in rows[:,:2].T])
            c,s=np.cos(6.09009),np.sin(6.09009)
            print('stem @ 35cm',np.array([-63.069829,-91.886527])+np.array([[c,-s],[s,c]])@p*.0116876)
