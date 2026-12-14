"""Build textured surfaces with native UE material graphs. Run in Unreal Python."""
import unreal as u
from pathlib import Path
root=Path(__file__).resolve().parents[1]
src=root/'ArtSource'
assets=u.AssetToolsHelpers.get_asset_tools()
lib=u.EditorAssetLibrary
e=u.MaterialEditingLibrary
folder='/Game/Galilee'
def texture(name):
    path=folder+'/Maps/'+name
    if lib.does_asset_exist(path):return u.load_asset(path)
    task=u.AssetImportTask()
    image=src/(name+'.jpg')
    if not image.exists():image=src/(name+'.png')
    task.filename=str(image);task.destination_path=folder+'/Maps'
    task.automated=True;task.save=False;task.factory=u.TextureFactory()
    assets.import_asset_tasks([task])
    obj=task.get_objects()[0]
    if name.endswith('Normal'):
        obj.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_NORMALMAP)
        obj.set_editor_property('srgb',False)
    elif name.endswith('Rough'):
        obj.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_DEFAULT)
        obj.set_editor_property('srgb',False)
    else:
        obj.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_DEFAULT)
        obj.set_editor_property('srgb',True)
    assert lib.save_loaded_asset(obj,False)
    return obj
def surface(name,source,custom=None):
    path=folder+'/Surfaces/M_'+name
    mat=u.load_asset(path) if lib.does_asset_exist(path) else assets.create_asset('M_'+name,folder+'/Surfaces',u.Material,u.MaterialFactoryNew())
    e.delete_all_material_expressions(mat)
    mat.set_editor_property('two_sided',True)
    def node(what,x,y,**kwargs):
        exp=e.create_material_expression(mat,getattr(u,'MaterialExpression'+what),x,y)
        for k,v in kwargs.items():exp.set_editor_property(k,v)
        return exp
    def link(a,b,k,output=''):
        assert e.connect_material_expressions(a,output,b,k),(name,k)
    def prop(a,k,out=''):
        assert e.connect_material_property(a,out,getattr(u.MaterialProperty,'MP_'+k))
    def sample(label,x,y):
        typ={'Normal':'NORMAL','Rough':'LINEAR_COLOR','Color':'COLOR'}[label]
        return node('TextureSample',x,y,texture=texture(source+label),sampler_type=getattr(u.MaterialSamplerType,'SAMPLERTYPE_'+typ))
    vertex=node('VertexColor',-1020,-430)
    if custom:
        custom(name,mat,node,link,prop,sample,vertex)
    elif name=='Water':
        pan=node('Panner',-1170,340,speed_x=.025,speed_y=.012)
        norm=sample('Normal',-875,350);link(pan,norm,'UVs')
        other=sample('Normal',-875,670)
        uv=node('TextureCoordinate',-1520,725,u_tiling=2.6,v_tiling=1.6)
        slow=node('Panner',-1170,700,speed_x=-.021,speed_y=.032);link(uv,slow,'Coordinate');link(slow,other,'UVs')
        add=node('Add',-560,500);link(norm,add,'A');link(other,add,'B')
        norm2=node('Normalize',-270,500);link(add,norm2,'')
        prop(norm2,'NORMAL')
        fr=node('Fresnel',-900,-160,exponent=3.0,base_reflect_fraction=.04)
        sky=node('Constant3Vector',-860,40,constant=u.LinearColor(.008,.044,.103,1))
        mix=node('LinearInterpolate',-380,-235);link(vertex,mix,'A');link(sky,mix,'B');link(fr,mix,'Alpha');prop(mix,'BASE_COLOR')
        prop(node('Constant',-270,90,r=.174),'ROUGHNESS')
        prop(node('Constant',-270,215,r=.245),'SPECULAR')
    elif source:
        c=sample('Color',-900,-150);multiply=node('Multiply',-400,-330);link(c,multiply,'A');link(vertex,multiply,'B');prop(multiply,'BASE_COLOR')
        prop(sample('Normal',-460,350),'NORMAL')
        prop(sample('Rough',-570,30),'ROUGHNESS','R')
    else:
        prop(vertex,'BASE_COLOR');prop(node('Constant',-270,100,r=.73),'ROUGHNESS')
    assert lib.save_loaded_asset(mat,False)
    u.log('GALILEE material '+name)
def run():
    for name in ['Ground','Shore','Rock','Wood','Ashlar','Mud','Lime','Rope','Bark','Hills','Reed','Sail']:
        surface(name,name)
    surface('Botanical',None);surface('Water','Lake')
if __name__=='__main__':run()
