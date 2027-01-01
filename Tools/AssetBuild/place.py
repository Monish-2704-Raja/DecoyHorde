# places everything in L_Street
LEVEL=R+"/Maps/L_Street"
les=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem); eas=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
if E.does_asset_exist(LEVEL): les.load_level(LEVEL); [eas.destroy_actor(a) for a in eas.get_all_level_actors() if not isinstance(a,(unreal.WorldSettings,unreal.Brush)) or isinstance(a,unreal.Volume)]
else: p("new",les.new_level(LEVEL))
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
for n in ("Start","N1","N2","N3","N4","N5","Back","S1","S2","Shop","S3","S4","S5","End"): sm("SM_Bld"+n,folder="Buildings")
for n in ("SM_Road","SM_Sidewalk","SM_ShopRoom"): sm(n,folder="Ground")
# an unseen slope over the kerbs, so that nobody trips on them
for n in ("SM_KerbRamp",): a=sm(n,folder="Ground",shadow=False); a.static_mesh_component.set_visibility(False)
sm("SM_Gate",(5550,0,-4),0,folder="Ground")
Z=13
# street lamps: (x, side, fault, shadows, buzz)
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
lamp(520,392,180,.0,True); lamp(1420,-392,0,.35,False,buzz=True); lamp(2750,392,180,0,True); lamp(3560,-392,0,.55,False,buzz=True); lamp(4560,392,180,.12,True); 
lamp(5900,-392,0,0,False,I=260)
W_=dict(I=95,radius=1100)
lamp(3012,1150,-90,.3,False,wall=300,buzz=True,**W_); lamp(4100,1812,0,.08,True,wall=310,col=(.75,.95,.8),**W_); lamp(4788,1300,90,.2,False,wall=300,**W_); lamp(5050,2188,180,0,False,wall=310,**W_)
# lights
def light(cls,pos,I,col,radius,yaw=0,pitch=0,shadow=False,cone=None,vol=1.0,src=10,unit="CANDELAS",name=None):
    a=spawn(cls,pos,yaw,pitch,folder="Lights",name=name); L=a.get_component_by_class(unreal.LocalLightComponent); L.set_editor_property("mobility",unreal.ComponentMobility.MOVABLE); L.set_editor_property("intensity_units",getattr(unreal.LightUnits,unit)); L.set_editor_property("intensity",I)
    L.set_editor_property("light_color",unreal.Color(r=int(255*col[0]**.4545),g=int(255*col[1]**.4545),b=int(255*col[2]**.4545),a=255)); L.set_editor_property("attenuation_radius",radius); L.set_editor_property("cast_shadows",shadow); L.set_editor_property("volumetric_scattering_intensity",vol); L.set_editor_property("source_radius",src)
    if cone: L.set_editor_property("outer_cone_angle",cone); L.set_editor_property("inner_cone_angle",cone*.4)
    return a
PL,SP=unreal.PointLight,unreal.SpotLight
WARM=(1,.56,.24); COLD=(.45,.75,1); 
light(SP,(SX0+440,-900,290),34,WARM,900,0,-90,True,80,1.5,name="ShopLamp"); light(SP,(SX0+400,-760,300),230,WARM,1500,90,-38,True,48,3.0,name="ShopSpill"); light(SP,(SX0+430,-1060,300),120,(1,.8,.55),500,0,-90,False,40,1,name="CounterLight")
sm("SM_Bulb",(SX0+440,-900,296),folder="Lamps",collide=False); sm("SM_Bulb",(SX0+430,-1060,310),folder="Lamps",collide=False)
# faint moonlit fill so that the alleys read
for q in ((3200,900,420),(3200,1500,420),(3900,2000,440),(4700,2000,440),(5000,1500,420),(5000,900,420)): light(PL,q,12,(.42,.58,1),1100,vol=1.2,name="AlleyFill")
light(PL,(-340,0,225),2.2,(1,.7,.4),330,vol=.5,name="HallGlow"); light(SP,(-340,0,262),26,(1,.7,.4),800,0,-90,True,80,1.2,name="HallLamp"); light(SP,(-180,0,255),70,(1,.68,.38),1400,0,-22,True,40,3.0,name="DoorSpill"); sm("SM_Bulb",(-340,0,284),folder="Lamps",collide=False)
# red hotel, green pharmacy, blue laundry signs
light(PL,(760,520,300),10,(1,.08,.05),700,vol=2.5,name="HotelGlow"); light(PL,(2480,520,300),9,(.15,1,.5),700,vol=2.2,name="PharmacyGlow"); light(PL,(1250,-520,290),9,(.3,.6,1),700,vol=2,name="LaundryGlow")
# floodlights behind the gate make silhouettes of the horde
light(SP,(6260,-250,520),2600,(.72,.86,1),3600,172,-13,True,30,.7,20,name="Flood1"); light(SP,(6260,300,520),1100,(.72,.86,1),3200,188,-12,False,26,.45,20,name="Flood2")
for y in (-250,300):
    sm("SM_Barrel",(6300,y,0)); 
    a=sm("SM_Bulb",(6250,y,522),sc=(1.4,2.6,2.0),collide=False); 
# sky
m=spawn(unreal.DirectionalLight,(0,0,2500),-128,-38,name="Moon",folder="Lights"); L=m.get_component_by_class(unreal.DirectionalLightComponent); L.set_editor_property("mobility",unreal.ComponentMobility.MOVABLE); L.set_editor_property("intensity",.32); L.set_editor_property("light_color",unreal.Color(r=150,g=186,b=255,a=255)); L.set_editor_property("volumetric_scattering_intensity",.6); L.set_editor_property("atmosphere_sun_light",False); L.set_editor_property("dynamic_shadow_distance_movable_light",5000)
s=spawn(unreal.SkyLight,(0,0,2600),name="Sky",folder="Lights"); L=s.get_component_by_class(unreal.SkyLightComponent); L.set_editor_property("mobility",unreal.ComponentMobility.MOVABLE); L.set_editor_property("source_type",unreal.SkyLightSourceType.SLS_SPECIFIED_CUBEMAP)
cub=unreal.load_object(None,"/Engine/EngineResources/GrayLightTextureCube.GrayLightTextureCube"); p("cube",cub); L.set_editor_property("cubemap",cub); L.set_editor_property("intensity",.045); L.set_editor_property("light_color",unreal.Color(r=130,g=165,b=230,a=255)); L.set_editor_property("lower_hemisphere_is_black",False)
f=spawn(unreal.ExponentialHeightFog,(0,0,-40),name="Fog",folder="Lights"); F=f.get_component_by_class(unreal.ExponentialHeightFogComponent)
for k,v in dict(fog_density=.055,fog_height_falloff=.09,fog_max_opacity=.97,start_distance=0.0,enable_volumetric_fog=True,volumetric_fog_scattering_distribution=.45,volumetric_fog_extinction_scale=1.1,volumetric_fog_distance=5200.0).items():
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
# ---------- zones and markers
def zone(tag,pos,ext): a=spawn(unreal.TriggerBox,pos,tags=[tag],name=tag,folder="Game"); a.get_component_by_class(unreal.BoxComponent).set_box_extent(V3(*ext)); return a
def mark(tag,pos,yaw=0,name=None): return spawn(unreal.TargetPoint,pos,yaw,tags=[tag],name=name or tag,folder="Game")
spawn(unreal.PlayerStart,(-560,0,110),0,name="Start",folder="Game")
zone("DecoyZone",(4000,2000,150),(900,230,200)); zone("Exit",(6000,0,150),(330,600,250)); mark("GateHold",(5330,40,100)); mark("TitleCameraSpot",(0,0,0))
mark("StageStreet",(900,0,100)); mark("StageGate",(3350,0,100)); mark("ShopGun",(2230,-920,110)); mark("AlleyIn",(3200,760,100)); mark("DecoySpot",(3900,2000,100))
mark("Z1",(640,60,100),0)
for x,y,w in ((1700,160,160),(2180,-430,100),(2950,180,200)): mark("Z2",(x,y,105),w)
for x,y,w in ((5250,-130,180),(5330,80,175),(5180,210,190),(5430,-30,180),(5400,180,185),(5120,10,170)): mark("Z3",(x,y,105),w)
for x,y in ((6350,-200),(6400,150)): mark("Z4",(x,y,105),180)
c=spawn(unreal.CameraActor,(1030,-190,150),8,3,tags=["TitleCamera"],name="TitleCamera",folder="Game"); cc=c.get_component_by_class(unreal.CameraComponent); cc.set_field_of_view(62); cc.set_editor_property("constrain_aspect_ratio",False)
pk=spawn(unreal.DecoyPickup,(2230,-1000,125),0,name="ShotgunPickup",folder="Game"); pk.set_editor_property("weapon_class",E.load_asset(R+"/Blueprints/BP_DecoyShotgun").generated_class()); pm=pk.get_editor_property("mesh"); pm.set_static_mesh(E.load_asset(MESH+"/SM_Shotgun")); pm.set_relative_rotation(RO(70,90,0),False,False); pm.set_relative_location(V3(-10,-4,-14),False,False)
rb=spawn(unreal.DecoyRain,(0,0,0),name="Rain",folder="Game"); bx=lambda a,c:unreal.Box(min=V3(*a),max=V3(*c))
try: rb.set_editor_property("areas",[bx((60,-580,0),(6600,580,900)),bx((3010,600,0),(3390,2180,900)),bx((4810,600,0),(5190,2180,900)),bx((3390,1810,0),(4810,2190,900))])
except Exception as x: p("rain",x)
nv=spawn(unreal.NavMeshBoundsVolume,(3000,450,150),folder="Game"); nv.set_actor_scale3d(V3(40,20,3)); p("nav bounds",nv.get_actor_bounds(False))
# ---------- props
SC="/Game/Decoy/Vehicles/SportsCar/"; OF="/Game/Decoy/Vehicles/OffroadCar/"
def paint(mesh,key,mat): return {i:mat for i,x in enumerate(E.load_asset(mesh).get_editor_property("static_materials")) if x.material_interface and key in x.material_interface.get_name()}
PAINT=["M_CarGrey","M_CarBlue","M_CarRust"]
def sports(x,y,yaw,z=0,roll=0,pitch=0,wheels=(1,1,1,1)):
    sm(SC+"SM_SportsCar",(x,y,z),yaw,pitch,roll,folder="Cars",mats=paint(SC+"SM_SportsCar","Body",PAINT[int(x)%3])); sm(SC+"SM_SportsCar_Glass",(x,y,z),yaw,pitch,roll,folder="Cars")
    b0=E.load_asset(SC+"SM_SportsCar").get_bounds(); r=math.radians(yaw)
    for (wx,wy),on in zip(((136,80),(136,-80),(-128,80),(-128,-80)),wheels):
        if on: sm(SC+"SM_SportsCar_Wheel",(x+wx*math.cos(r)-wy*math.sin(r),y+wx*math.sin(r)+wy*math.cos(r),z+34),yaw+(0 if wy>0 else 180),folder="Cars")
def offroad(x,y,yaw,z=0,roll=0,pitch=0):
    sm(OF+"SM_Offroad_Body",(x,y,z-6),yaw,pitch,roll,folder="Cars",mats={0:"M_CarOlive",2:"M_CarOlive",3:"M_Metal"}); r=math.radians(yaw)
    for wx,wy in ((148,82),(148,-82),(-134,82),(-134,-82)): sm(OF+"SM_Offroad_Tire",(x+wx*math.cos(r)-wy*math.sin(r),y+wx*math.sin(r)+wy*math.cos(r),z+44),yaw+(0 if wy>0 else 180),folder="Cars")
for n in (SC+"SM_SportsCar",SC+"SM_SportsCar_Wheel",OF+"SM_Offroad_Body",OF+"SM_Offroad_Tire"): bb=E.load_asset(n).get_bounds(); p(n,bb.origin,bb.box_extent)
sports(1120,262,4); offroad(2120,250,176); sports(2560,-120,-52); sports(3800,-268,181); offroad(4330,150,64)
# overturned barricade line before the gate, open in the middle and at the alley mouth
sm("SM_Barrier",(4640,-250,-6),84); sm("SM_Barrier",(4660,-40,-6),97); sm("SM_Wire",(4640,-250,76),84,collide=False); sm("SM_Sandbags",(4560,-130,-4),92); sm("SM_Barrier",(5010,-300,-6),12)
sm("SM_Barricade",(470,-470,Z),8); sm("SM_Barricade",(3200,-470,Z),-4); sm("SM_Barricade",(3900,520,Z),184)
for x,y,w in ((300,505,0),(1560,-500,0),(2760,500,180),(4950,-515,20)): sm("SM_Dumpster",(x,y,Z),w)
for x,y,z,w in ((160,480,Z,0),(420,-395,Z,40),(1010,490,Z,90),(1690,-470,Z,10),(2700,-480,Z,70),(2050,505,Z,200),(3470,500,Z,140),(4150,-500,Z,33),(4500,480,Z,0),(3340,900,0,0),(3060,1500,0,80),(4740,1000,0,170),(3600,2150,0,20),(4400,1850,0,90),(5110,1600,0,60),(5150,-480,Z,10)): sm("SM_TrashBags",(x,y,z),w,sc=rn.uniform(.85,1.15))
for x,y,z,w in ((240,420,Z,20),(1740,-430,Z,100),(2330,470,Z,10),(3360,760,0,200),(4200,2150,0,60),(4760,1560,0,10),(3700,-510,Z,45),(-150,-170,0,30)): sm("SM_Boxes",(x,y,z),w)
for x,y,z,w in ((3330,1250,0,90),(3050,1900,0,0),(4480,2120,0,5)): sm("SM_Pallet",(x,y,z),w)
for x,y,z in ((3040,830,0),(3080,870,0),(4860,1750,0),(4700,2130,0),(5330,-430,Z),(5290,-480,Z)): sm("SM_Barrel",(x,y,z),rn.uniform(0,360))
for x,y,z in ((1900,-395,Z),(3130,1700,0),(4250,-470,Z)): sm("SM_Tyres",(x,y,z),rn.uniform(0,360))
for x,y in ((890,-300),(980,-180),(2900,-60),(4500,-320),(4420,-20),(4580,60),(4700,250)): sm("SM_Cone",(x,y,-3),rn.uniform(0,360),roll=90 if rn.random()<.4 else 0) if True else 0
for x,y in ((700,-395),(1330,410),(3680,-400),(2480,400)): sm("SM_Bin",(x,y,Z))
for x,y in ((1230,-400),(2880,400),(4650,-400)): sm("SM_Hydrant",(x,y,Z),rn.uniform(0,90))
for i in range(5): sm("SM_Bollard",(2990-0*i,378+i*0,Z)) if i==0 else sm("SM_Bollard",(3000+i*80,352,0)) if i in(1,4) else None
for x in range(250,6600,620):
    for s in (-1,1): sm("SM_Grate",(x,s*322,-7),0,folder="Ground")
for x,y in ((760,60),(1980,-90),(3200,200),(4300,-60),(5300,40),(3200,1300),(4100,2000)): sm("SM_Manhole",(x,y,-2.2 if y<400 else .4),folder="Ground")
for i in range(26): x=rn.uniform(150,5400); y=rn.choice((rn.uniform(-540,-380),rn.uniform(380,540),rn.uniform(-330,330))); sm("SM_Litter",(x,y,Z+.4 if abs(y)>372 else -4),rn.uniform(0,360),shadow=False,collide=False)
for x,y in ((3200,1000),(3150,1650),(3700,2050),(4300,1950),(5000,1200),(5020,1900)): sm("SM_Litter",(x,y,.6),rn.uniform(0,360),shadow=False,collide=False)
for x,y,z in ((560,420,Z),(3420,1760,0),(2640,-420,Z),(4780,-330,0),(5470,-380,Z),(4900,760,0)): sm("SM_Rubble",(x,y,z),rn.uniform(0,360))
sm("SM_Mattress",(3385,1420,0),90); sm("SM_Sandbags",(5420,-330,Z),80); sm("SM_Sandbags",(5430,400,Z),97)
for x,z in ((950,640),(1900,560),(2700,690),(3650,600),(4450,660),(5350,700)): sm("SM_Cable",(x,0,z),rn.uniform(-12,12),folder="Props",shadow=False,collide=False)
for x in (3200,5000): sm("SM_Cable",(x,1300,520),90,sc=(1,.34,1),shadow=False,collide=False)
for y in (-470,470): sm("SM_Wire",(5552,y,322),90,sc=(1.6,1,1),collide=False)
def decal(mat,pos,size,yaw=0,wallyaw=None):
    a=spawn(unreal.DecalActor,pos,yaw,-90 if wallyaw is None else 0,folder="Decals") if wallyaw is None else spawn(unreal.DecalActor,pos,wallyaw,0,rn.uniform(-10,10),folder="Decals")
    a.decal.set_decal_material(E.load_asset(f"{R}/Materials/{mat}")); a.decal.set_editor_property("decal_size",V3(40,size,size)); a.decal.set_editor_property("fade_screen_size",.004)
for i in range(22): x=rn.uniform(100,5400); y=rn.uniform(-560,560); decal("M_DecalGrime",(x,y,5),rn.uniform(80,190),rn.uniform(0,360))
for i in range(16): x=rn.uniform(200,5300); y=rn.choice((rn.uniform(-560,-390),rn.uniform(390,560))); decal("M_DecalLitter",(x,y,Z),rn.uniform(60,110),rn.uniform(0,360))
for x,y,s in ((900,-120,90),(1260,40,60),(2240,-500,80),(2600,40,110),(4480,-190,120),(5200,60,150),(5380,-120,110),(5480,40,90),(3250,1100,70),(-120,20,60),(4050,2040,90)): decal("M_DecalBlood",(x,y,4),s,rn.uniform(0,360))
decal("M_DecalBlood",(430,598,150),60,wallyaw=90); decal("M_DecalBlood",(2990,980,140),75,wallyaw=180); decal("M_DecalBlood",(5060,-598,150),70,wallyaw=-90)
# ---------- tour cameras
def shot(n,pos,yaw,pitch=0,fov=80): a=spawn(unreal.CameraActor,pos,yaw,pitch,tags=["Shot","Shot_"+n],name="Shot_"+n,folder="Shots"); k=a.get_component_by_class(unreal.CameraComponent); k.set_field_of_view(fov); k.set_editor_property("constrain_aspect_ratio",False)
shot("0_z1",(830,60,150),180,0,50); shot("0_z2",(1540,160,145),0,-3,50); shot("0_z3",(4900,40,145),0,-2,55); shot("0_z4",(2230,-540,150),88,0,50); shot("0_z5",(2770,180,150),0,0,50); shot("1_hall",(-600,-60,165),4,-3); shot("1_door",(-60,0,165),2); shot("2_street",(420,-60,165),4); shot("2_mid",(1500,120,165),-18); shot("2_shop",(2230,-250,165),-95); shot("2_inside",(2230,-700,165),-98,-6); shot("2_back",(2900,-100,165),172); shot("3_block",(3500,60,165),0); shot("3_gate",(4880,30,165),2,2,70)
shot("4_alleyA",(3200,520,165),92); shot("4_lane",(3450,2030,165),-4); shot("4_alleyB",(5000,1750,165),-90); shot("4_exit",(5350,40,165),0)
les.save_current_level() ; p("saved",len(eas.get_all_level_actors()))
