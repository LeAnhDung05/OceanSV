"""Read the geometry and UVs of the CC0 detail models. No external runtime importer."""
from geometry import ROOT,Shape,np
import json

def mesh_set(source,kind,choices):
    folder=ROOT/'Tools/ArtSource/Understory'
    doc=json.loads((folder/(source+'_2k.gltf')).read_bytes())
    data=(folder/(source+'.bin')).read_bytes()

    def accessor(i):
        a=doc['accessors'][i]
        view=doc['bufferViews'][a['bufferView']]
        dtype=np.dtype({5123:'<u2',5125:'<u4',5126:'<f4'}[a['componentType']])
        size={'SCALAR':1,'VEC2':2,'VEC3':3}[a['type']]
        return np.ndarray((a['count'],size),dtype,buffer=data,
                          offset=view.get('byteOffset',0)+a.get('byteOffset',0),
                          strides=(view.get('byteStride',size*dtype.itemsize),dtype.itemsize))

    result={}
    for i,label in choices.items():
        primitive=doc['meshes'][i]['primitives'][0]
        mesh=Shape()
        # glTF Y up to north/east/up, keep winding and glTF's top-left UV origin.
        attrs=primitive['attributes']
        coords=accessor(attrs['POSITION'])[:,[0,2,1]].astype(float)*[100,-100,100]
        uv=accessor(attrs['TEXCOORD_0'])
        h=coords[:,2].max()
        if kind==9:
            # Rest the scans partly in the ground; comparable silhouette to the collider.
            lo,hi=coords.min(0),coords.max(0)
            coords=(coords-(lo+hi)*.5)*([193.,161.,116.]/(hi-lo))
            coords[:,2]+=4
        for q,t in zip(coords,uv):
            rise=np.clip(q[2]/h,0.,1.)
            color=np.array([.88,.97,.81])*(.65+.35*rise) if kind!=9 else np.array([.88,.93,.86])
            mesh.v(q,color,kind,t,0 if kind==9 else rise*(.34 if kind==10 else .17))
        mesh.indices=accessor(primitive['indices']).reshape(-1,3)
        result[label]=mesh
    return result

def build():
    models=mesh_set('rock_moss_set_02',9,{0:'StoneA',1:'StoneB',2:'StoneC',4:'StoneD'})
    models.update(mesh_set('fern_02',10,{0:'WildFern',1:'WildFernB',2:'WildFernC'}))
    models.update(mesh_set('grass_medium_02',11,{0:'GrassA',2:'GrassB',4:'GrassC'}))
    return models
