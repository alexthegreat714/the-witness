"""Unreal Python commandlet. Build a fresh navigable scale study using engine content only."""
import unreal as u
import random, math
rng=random.Random(34)
level=u.get_editor_subsystem(u.LevelEditorSubsystem)
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
dst='/Game/CapernaumShore'
if u.EditorAssetLibrary.does_asset_exist(dst):
    raise RuntimeError('Preserving existing map. Rename or back it up before generating another.')
assert level.new_level(dst)
def add(cls,name,x,y,z,yaw=0,pitch=0):
    obj=actors.spawn_actor_from_class(cls,u.Vector(x,y,z),u.Rotator(roll=0,pitch=pitch,yaw=yaw))
    obj.set_actor_label(name)
    return obj
add(u.PlayerStart,'Start | Facing the landing',-250,0,110,0)
sun=add(u.DirectionalLight,'Morning light',0,0,900,145,-26)
sun.light_component.set_editor_property('mobility',u.ComponentMobility.MOVABLE)
sun.light_component.set_editor_property('atmosphere_sun_light',True)
sun.light_component.set_editor_property('intensity',8.)
add(u.SkyAtmosphere,'Galilee sky',0,0,0)
sky=add(u.SkyLight,'Skylight',0,0,900)
sky.light_component.set_editor_property('mobility',u.ComponentMobility.MOVABLE)
sky.light_component.set_editor_property('real_time_capture',True)
add(u.ExponentialHeightFog,'Lake haze',0,0,0)
meshes={k:u.load_asset('/Engine/BasicShapes/'+k) for k in ('Cube','Cylinder','Sphere')}
palette={'Basalt':(.12,.108,.095),'Timber':(.24,.12,.05),'Plaster':(.63,.51,.35),'Soil':(.39,.283,.157),'Lake':(.028,.185,.24),'Reed':(.47,.30,.13),'Clay':(.42,.148,.063),'Leaf':(.123,.157,.049),'Ridge':(.165,.195,.155)}
assets=u.AssetToolsHelpers.get_asset_tools()
mats={}
for name,color in palette.items():
    path='/Game/Study/M_'+name
    mat=u.load_asset(path) if u.EditorAssetLibrary.does_asset_exist(path) else assets.create_asset('M_'+name,'/Game/Study',u.Material,u.MaterialFactoryNew())
    e=u.MaterialEditingLibrary
    e.delete_all_material_expressions(mat)
    rgb=e.create_material_expression(mat,u.MaterialExpressionConstant3Vector,-360,-20)
    rgb.set_editor_property('constant',u.LinearColor(*color,1.0))
    e.connect_material_property(rgb,'',u.MaterialProperty.MP_BASE_COLOR)
    rough=e.create_material_expression(mat,u.MaterialExpressionConstant,-360,160)
    rough.set_editor_property('r',.22 if name=='Lake' else .86)
    e.connect_material_property(rough,'',u.MaterialProperty.MP_ROUGHNESS)
    # Compile on first rendered load. This builder deliberately has no GPU.
    assert u.EditorAssetLibrary.save_loaded_asset(mat,False)
    mats[name]=mat
def block(kind,x,y,z,w,d,h,shape='Cube',yaw=0):
    a=add(u.StaticMeshActor,kind,x,y,z+h/2,yaw)
    c=a.static_mesh_component
    c.set_static_mesh(meshes[shape])
    c.set_material(0,mats[kind])
    a.set_actor_scale3d(u.Vector(w/100,d/100,h/100))
    return a
block('Soil',-4800,0,-180,14000,18000,180)
block('Lake',29000,0,-138,53600,110000,120)
for i in range(19):
    block('Ridge',rng.randint(26000,33000),(i-9)*4400,-4500,13000,14000,rng.randint(6000,9800),'Sphere')
for i in range(45):
    size=rng.randint(23,118)
    block('Basalt',rng.randint(1880,2340),rng.choice([-1,1])*rng.randint(285,3950),-32,size,size*.84,size*.96,'Sphere')
def house(x,y):
    h=rng.randint(263,316)
    block('Basalt',x,y,0,620,580,h)
    block('Plaster',x,y,h*.58,624,584,h*.42)
    block('Soil',x,y,h,650,612,19)
    sign=-1 if y>0 else 1
    block('Timber',x+92,y+sign*294,0,98,12,207)
    block('Timber',x+92,y+sign*303,207,136,23,18)
    for n in range(-3,4):
        block('Timber',x+n*86,y,h-13,12,662,15)
    for n in range(3):
        block('Clay',x-110+n*35,y+sign*335,0,31,31,43+n*3,'Cylinder')
for y in [-735,735,-1860,1860]:
    for x in [-4930,-4150,-2720,-1910,-430,350]:
        if (x,y) != (-1910,735): house(x,y)
# Baker's courtyard. Passable gate faces the main lane.
for x,w in [(-2250,152),(-1740,360)]:block('Basalt',x,440,0,w,58,145)
block('Basalt',-1910,1060,0,880,54,212)
block('Clay',-1700,900,0,145,145,112,'Sphere')
block('Clay',-2210,687,0,56,56,86,'Cylinder')
for i in range(14):block('Basalt',-1596,498+i*38,0,108,38,19*(i+1))
for x,y in [(980,-790),(-961,1020),(-3570,-679),(-5500,483),(1080,1400),(-1930,914)]:
    block('Timber',x,y,0,31,32,282,'Cylinder')
    for j in range(6):block('Leaf',x+rng.uniform(-112,112),y+rng.uniform(-112,112),rng.randint(217,305),220,220,160,'Sphere')
for y in [-690,615,1375]:
    block('Timber',2040,y,0,694,202,90,'Sphere')
    for side in [-1,1]:
        block('Timber',2040,y+side*97,46,601,12,69)
        for k in range(4):block('Reed',1820+k*135,y,72,21,195,8)
    block('Timber',2140,y,70,11,11,375,'Cylinder')
for i in range(5):block('Reed',1580,-530+i*55,0,48,48,44,'Cylinder')
for x,y,label in [(1350,-260,'01   |   Mend the net'),(-1870,374,'02   |   Bring the catch'),(-4040,-412,'03   |   Listen in the lane')]:
    marker=add(u.TextRenderActor,label,x,y,156,90 if y<0 else -90)
    comp=marker.get_component_by_class(u.TextRenderComponent)
    comp.set_text(label)
    comp.set_world_size(22)
assert level.save_current_level()
u.log('WITNESS_MAP_OK '+str(len(actors.get_all_level_actors())))
