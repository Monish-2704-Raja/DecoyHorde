# shared by place.py (street) and depot.py (yard)
les=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem); eas=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
def open_level(LEVEL):
    if E.does_asset_exist(LEVEL): les.load_level(LEVEL); [eas.destroy_actor(a) for a in eas.get_all_level_actors() if not isinstance(a,(unreal.WorldSettings,unreal.Brush)) or isinstance(a,unreal.Volume)]
    else: p('new',les.new_level(LEVEL))
rn=random.Random(77); RO=lambda yaw=0,pitch=0,roll=0:unreal.Rotator(roll=roll,pitch=pitch,yaw=yaw)
def spawn(cls,pos=(0,0,0),yaw=0,pitch=0,roll=0,name=None,tags=(),folder=None):
    a=eas.spawn_actor_from_class(cls,V3(*pos),RO(yaw,pitch,roll))
    if name: a.set_actor_label(name)
    if tags: a.set_editor_property("tags",list(tags))
    if folder: a.set_folder_path(folder)
    return a
def sm(mesh,pos=(0,0,0),yaw=0,pitch=0,roll=0,sc=1,folder="Props",mats=None,shadow=True,collide=True):
    a=spawn(unreal.StaticMeshActor,pos,yaw,pitch,roll,folder=folder); c=a.static_mesh_component
    m=E.load_asset(mesh if mesh.startswith("/") else f"{MESH}/{mesh}"); 
    if not m: p("NO MESH",mesh)
    c.set_static_mesh(m); a.set_actor_label(mesh.split("/")[-1]); a.set_actor_scale3d(V3(*(sc if isinstance(sc,tuple) else (sc,sc,sc))))
    for i,x in (mats or {}).items(): c.set_material(i,E.load_asset(f"{R}/Materials/{x}"))
    if not shadow: c.set_cast_shadow(False)
    if not collide: c.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    return a
def lamp(x,y,yaw,fault,shadow,I=330,col=(1,.66,.34),buzz=False,wall=None,radius=1900):
    if wall: sm("SM_WallLamp",(x,y,wall),yaw,folder="Lamps"); H=wall-8; off=40
    else: sm("SM_LampPost",(x,y,Z),yaw,folder="Lamps"); H=Z+612; off=182
    r=math.radians(yaw); lx,ly=x-off*math.sin(r),y+off*math.cos(r)
    a=spawn(unreal.DecoyLamp,(lx,ly,H),yaw,folder="Lamps"); L=a.get_editor_property("light")
    L.set_editor_property("intensity",I); L.set_editor_property("light_color",unreal.LinearColor(*col,1).to_rgbe() if False else unreal.Color(r=int(255*col[0]**.4545),g=int(255*col[1]**.4545),b=int(255*col[2]**.4545),a=255))
    L.set_editor_property("attenuation_radius",radius); L.set_editor_property("outer_cone_angle",62 if not wall else 74); L.set_editor_property("inner_cone_angle",18); L.set_editor_property("cast_shadows",shadow); L.set_editor_property("source_radius",12); L.set_editor_property("volumetric_scattering_intensity",2.2)
    C=a.get_editor_property("cone"); C.set_static_mesh(E.load_asset(MESH+"/SM_LightCone")); k=(H/620); C.set_relative_scale3d(V3(k,k,k))
    Bu=a.get_editor_property("bulb"); Bu.set_static_mesh(E.load_asset(MESH+"/SM_Bulb"))
    a.set_editor_property("fault",fault); a.set_editor_property("buzz",buzz) if buzz else None
    return a
def light(cls,pos,I,col,radius,yaw=0,pitch=0,shadow=False,cone=None,vol=1.0,src=10,unit="CANDELAS",name=None):
    a=spawn(cls,pos,yaw,pitch,folder="Lights",name=name); L=a.get_component_by_class(unreal.LocalLightComponent); L.set_editor_property("mobility",unreal.ComponentMobility.MOVABLE); L.set_editor_property("intensity_units",getattr(unreal.LightUnits,unit)); L.set_editor_property("intensity",I)
    L.set_editor_property("light_color",unreal.Color(r=int(255*col[0]**.4545),g=int(255*col[1]**.4545),b=int(255*col[2]**.4545),a=255)); L.set_editor_property("attenuation_radius",radius); L.set_editor_property("cast_shadows",shadow); L.set_editor_property("volumetric_scattering_intensity",vol); L.set_editor_property("source_radius",src)
    if cone: L.set_editor_property("outer_cone_angle",cone); L.set_editor_property("inner_cone_angle",cone*.4)
    return a
def zone(tag,pos,ext): a=spawn(unreal.TriggerBox,pos,tags=[tag],name=tag,folder="Game"); a.get_component_by_class(unreal.BoxComponent).set_box_extent(V3(*ext)); return a
def mark(tag,pos,yaw=0,name=None): return spawn(unreal.TargetPoint,pos,yaw,tags=[tag],name=name or tag,folder="Game")
def decal(mat,pos,size,yaw=0,wallyaw=None):
    a=spawn(unreal.DecalActor,pos,yaw,-90 if wallyaw is None else 0,folder="Decals") if wallyaw is None else spawn(unreal.DecalActor,pos,wallyaw,0,rn.uniform(-10,10),folder="Decals")
    a.decal.set_decal_material(E.load_asset(f"{R}/Materials/{mat}")); a.decal.set_editor_property("decal_size",V3(40,size,size)); a.decal.set_editor_property("fade_screen_size",.004)
def shot(n,pos,yaw,pitch=0,fov=80): a=spawn(unreal.CameraActor,pos,yaw,pitch,tags=["Shot","Shot_"+n],name="Shot_"+n,folder="Shots"); k=a.get_component_by_class(unreal.CameraComponent); k.set_field_of_view(fov); k.set_editor_property("constrain_aspect_ratio",False)
PL,SP=unreal.PointLight,unreal.SpotLight
WARM=(1,.56,.24); COLD=(.45,.75,1); 
Z=13; SX0,SX1=1800,2600
def sky(moon=.32,fog=.055):
    m=spawn(unreal.DirectionalLight,(0,0,2500),-128,-38,name="Moon",folder="Lights"); L=m.get_component_by_class(unreal.DirectionalLightComponent); L.set_editor_property("mobility",unreal.ComponentMobility.MOVABLE); L.set_editor_property("intensity",moon); L.set_editor_property("light_color",unreal.Color(r=150,g=186,b=255,a=255)); L.set_editor_property("volumetric_scattering_intensity",.6); L.set_editor_property("atmosphere_sun_light",False); L.set_editor_property("dynamic_shadow_distance_movable_light",5000)
    s=spawn(unreal.SkyLight,(0,0,2600),name="Sky",folder="Lights"); L=s.get_component_by_class(unreal.SkyLightComponent); L.set_editor_property("mobility",unreal.ComponentMobility.MOVABLE); L.set_editor_property("source_type",unreal.SkyLightSourceType.SLS_SPECIFIED_CUBEMAP)
    cub=unreal.load_object(None,"/Engine/EngineResources/GrayLightTextureCube.GrayLightTextureCube"); p("cube",cub); L.set_editor_property("cubemap",cub); L.set_editor_property("intensity",.045); L.set_editor_property("light_color",unreal.Color(r=130,g=165,b=230,a=255)); L.set_editor_property("lower_hemisphere_is_black",False)
    f=spawn(unreal.ExponentialHeightFog,(0,0,-40),name="Fog",folder="Lights"); F=f.get_component_by_class(unreal.ExponentialHeightFogComponent)
    for k,v in dict(fog_density=fog,fog_height_falloff=.09,fog_max_opacity=.97,start_distance=0.0,enable_volumetric_fog=True,volumetric_fog_scattering_distribution=.45,volumetric_fog_extinction_scale=1.1,volumetric_fog_distance=5200.0).items():
        try: F.set_editor_property(k,v)
        except Exception as x: p("fog",k,str(x)[:150])
    for k in ("fog_inscattering_luminance","fog_inscattering_color"):
        try: F.set_editor_property(k,LC(.010,.014,.022,1)); break
        except Exception: pass
    F.set_editor_property("volumetric_fog_albedo",unreal.Color(r=215,g=225,b=240,a=255))
    pp=spawn(unreal.PostProcessVolume,(0,0,0),name="Look",folder="Lights"); pp.set_editor_property("unbound",True); S_=pp.get_editor_property("settings")
    def ps(**k):
        for a,v in k.items():
            try: S_.set_editor_property("override_"+a,True); S_.set_editor_property(a,v)
            except Exception as x: p("pp",a,str(x)[:150])
    X4=unreal.Vector4
    ps(auto_exposure_method=unreal.AutoExposureMethod.AEM_MANUAL,auto_exposure_apply_physical_camera_exposure=False,auto_exposure_bias=float(os.environ.get("EXPO","0.6")),bloom_intensity=.55,bloom_threshold=1.0,vignette_intensity=.5,film_grain_intensity=.28,motion_blur_amount=.12,motion_blur_max=2.0,scene_fringe_intensity=.25,
     color_saturation=X4(1,1,1,.9),color_contrast=X4(1,1,1,1.08),color_gain_shadows=X4(.86,.98,1.14,1),color_gain_highlights=X4(1.08,1.0,.9,1),color_gamma_shadows=X4(.96,1,1.05,1),
     ambient_occlusion_intensity=.7,ambient_occlusion_radius=90.0,lumen_scene_lighting_quality=.75,lumen_final_gather_quality=.5,lumen_reflection_quality=.75,lens_flare_intensity=.25)
    pp.set_editor_property("settings",S_)
SC="/Game/Decoy/Vehicles/SportsCar/"; OF="/Game/Decoy/Vehicles/OffroadCar/"
def paint(mesh,key,mat): return {i:mat for i,x in enumerate(E.load_asset(mesh).get_editor_property("static_materials")) if x.material_interface and key in x.material_interface.get_name()}
PAINT=["M_CarGrey","M_CarBlue","M_CarRust"]

def block(pos,ext,yaw=0):
    """an unseen solid block inside a prop, so that nothing can get through it at any speed"""
    a=spawn(unreal.TriggerBox,pos,yaw,name="Block",folder="Blockers"); c=a.get_component_by_class(unreal.BoxComponent); c.set_box_extent(V3(*ext)); c.set_collision_profile_name("InvisibleWall"); c.set_editor_property("generate_overlap_events",False); return a
SOLID={**{"SM_Container"+c:(.97,.95,.98) for c in ("Red","Blue","Green","Rust")},"SM_YardWall":(1,.6,.98),"SM_Barrier":(.94,.62,.9),"SM_Barricade":(.9,.5,.85),"SM_Sandbags":(.85,.7,.8),"SM_Dumpster":(.93,.9,.8),"SM_Barrel":(.72,.72,.96),"SM_BarrelOpen":(.72,.72,.9),"SM_Bollard":(.7,.7,.95),"SM_Hydrant":(.6,.6,.9),"SM_Bin":(.75,.75,.9),"SM_Tyres":(.5,.6,.8),"SM_Crate":(.95,.95,.97),"SM_Generator":(.93,.85,.7),"SM_TWall":(1,.42,1),"SM_Cot":(.98,.95,.9)}
_sm=sm
def sm(mesh,pos=(0,0,0),yaw=0,pitch=0,roll=0,sc=1,**k):
    a=_sm(mesh,pos,yaw,pitch,roll,sc,**k)
    if mesh in SOLID and not pitch and not roll and k.get("collide",True):
        bb=E.load_asset(f"{MESH}/{mesh}").get_bounds(); f=SOLID[mesh]; s=sc if isinstance(sc,tuple) else (sc,)*3; o=(bb.origin.x*s[0],bb.origin.y*s[1],bb.origin.z*s[2]); r=math.radians(yaw)
        block((pos[0]+o[0]*math.cos(r)-o[1]*math.sin(r),pos[1]+o[0]*math.sin(r)+o[1]*math.cos(r),pos[2]+o[2]),(bb.box_extent.x*f[0]*s[0],bb.box_extent.y*f[1]*s[1],bb.box_extent.z*f[2]*s[2]),yaw)
    if mesh=="SM_LampPost": block((pos[0],pos[1],pos[2]+270),(13,13,270),yaw)
    if mesh=="SM_LightMast": block((pos[0],pos[1],pos[2]+300),(16,16,300),yaw)
    if mesh=="SM_Tower": block((pos[0],pos[1],pos[2]+360),(156,156,360))  # braced on all four sides, nobody climbs it
    if mesh=="SM_Tent":
        for s in (-1,1):
            block((pos[0],pos[1]+s*215,pos[2]+105),(354,9,105))
            for dx in (-356,356): block((pos[0]+dx,pos[1]+s*172,pos[2]+105),(8,46,105))
            for i in range(6): y0,y1=i*38,(i+1)*38; z=320-122*y1/226; block((pos[0],pos[1]+s*(y0+y1)/2,pos[2]+(z+760)/2),(362,19.5,(760-z)/2))
    return a
def car(kind,x,y,yaw,alarm=True,col=None):
    a=spawn(unreal.DecoyCar,(x,y,0),yaw,name=kind,folder="Cars"); g=a.get_editor_property; A=lambda m:E.load_asset(m); M=lambda m:E.load_asset(f"{R}/Materials/{m}")
    if kind=="Sports":
        g("body").set_static_mesh(A(SC+"SM_SportsCar")); g("glass").set_static_mesh(A(SC+"SM_SportsCar_Glass")); wheel=SC+"SM_SportsCar_Wheel"; W_=((136,80),(136,-80),(-128,80),(-128,-80)); wz=34
        for i,m in paint(SC+"SM_SportsCar","Body",col or PAINT[int(x)%3]).items(): g("body").set_material(i,M(m))
        boxes=(("lower",(8,0,47),(218,92,33)),("cabin",(-14,0,92),(92,66,22)))
    else:
        g("body").set_static_mesh(A(OF+"SM_Offroad_Body")); g("body").set_relative_location(V3(0,0,-6),False,False); wheel=OF+"SM_Offroad_Tire"; W_=((148,82),(148,-82),(-134,82),(-134,-82)); wz=44
        for i,m in {0:col or "M_CarOlive",2:col or "M_CarOlive",3:"M_Metal"}.items(): g("body").set_material(i,M(m))
        boxes=(("lower",(10,0,68),(176,80,32)),("cabin",(-24,0,122),(104,70,24)))
    for i,(wx,wy) in enumerate(W_): w=g(f"wheel{i}"); w.set_static_mesh(A(wheel)); w.set_relative_location(V3(wx,wy,wz),False,False); w.set_relative_rotation(RO(0 if wy>0 else 180),False,False)
    for n,c,e in boxes: g(n).set_relative_location(V3(*c),False,False); g(n).set_box_extent(V3(*e))
    a.set_editor_property("alarm_works",alarm); return a
def sports(x,y,yaw,**k): return car("Sports",x,y,yaw,**k)
def offroad(x,y,yaw,**k): return car("Offroad",x,y,yaw,**k)
PK=unreal.DecoyPickupKind
def pickup(kind,pos,amount=0,yaw=0,weapon=None,mesh=None,tags=()):
    a=spawn(unreal.DecoyPickup,pos,yaw,name="Pickup"+kind,folder="Pickups",tags=list(tags)); m=a.get_editor_property("mesh")
    a.set_editor_property("kind",{"gun":PK.WEAPON,"pistol":PK.PISTOL_AMMO,"shells":PK.SHOTGUN_AMMO,"rifle":PK.RIFLE_AMMO,"med":PK.HEALTH,"heavy":PK.HEAVY_AMMO}[kind]); a.set_editor_property("amount",amount)
    if weapon: a.set_editor_property("weapon_class",E.load_asset(f"{R}/Blueprints/{weapon}").generated_class())
    m.set_static_mesh(E.load_asset(MESH+"/"+(mesh or {"pistol":"SM_AmmoPistol","shells":"SM_AmmoShells","rifle":"SM_AmmoRifle","med":"SM_Medkit","heavy":"SM_AmmoHeavy"}[kind]))); return a
def gun(weapon,mesh,pos,yaw=0,rel=(0,0,0),rot=(0,90,0),tag="Gun"):
    a=pickup("gun",pos,0,yaw,weapon,mesh,[tag]); m=a.get_editor_property("mesh"); m.set_relative_rotation(RO(*rot),False,False); m.set_relative_location(V3(*rel),False,False); return a
def barrel(x,y,z=0): a=spawn(unreal.DecoyBarrel,(x,y,z),rn.uniform(0,360),name="FuelBarrel",folder="Barrels"); a.get_editor_property("mesh").set_static_mesh(E.load_asset(MESH+"/SM_BarrelRed")); return a
def fire(x,y,z=0,I=55,shadow=False):
    sm("SM_BarrelOpen",(x,y,z),rn.uniform(0,360)); a=spawn(unreal.DecoyFire,(x,y,z+66),rn.uniform(0,90),name="Fire",folder="Lamps"); l=a.get_editor_property("light"); l.set_editor_property("intensity",I); l.set_editor_property("cast_shadows",shadow); return a
def rain(areas):
    rb=spawn(unreal.DecoyRain,(0,0,0),name="Rain",folder="Game"); rb.set_editor_property("areas",[unreal.Box(min=V3(*a),max=V3(*c)) for a,c in areas])

