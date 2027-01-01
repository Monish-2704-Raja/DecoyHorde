# places everything in L_Depot, the freight yard
exec(open(S+"/placelib.py").read()); open_level(R+"/Maps/L_Depot"); rn=random.Random(41)
sm("SM_YardGround",folder="Ground")
for n in ("N1","N2","N3","N4","N5"): sm("SM_Bld"+n,(0,1150,0),folder="Backdrop")
for n in ("S1","S2","Shop","S3","S4","S5"): sm("SM_Bld"+n,(0,-1150,0),folder="Backdrop")
k=5300/13/400
for i in range(13):
    x=-300+(i+.5)*5300/13
    for y in (-1300,1300): sm("SM_YardWall",(x,y,0),0,sc=(k,1,1),folder="Walls")
for X in (-300,5000):
    sm("SM_GateFrame",(X,0,0),0 if X>0 else 180,folder="Walls")
    for s in (-1,1):
        for i in range(3): sm("SM_YardWall",(X,s*(258+(i+.5)*1042/3),0),90,sc=(1042/3/400,1,1),folder="Walls")
sm("SM_RollGate",(-300,0,0),folder="Walls")
rg=spawn(unreal.DecoyRollGate,(5000,0,0),name="ExitGate",folder="Game"); rg.get_editor_property("mesh").set_static_mesh(E.load_asset(MESH+"/SM_RollGate"))
# the way out behind the gate
for i in range(2):
    for s in (-1,1): sm("SM_YardWall",(5230+i*400,s*420,0),0,folder="Walls")
for s in (-1,1): sm("SM_YardWall",(5840,s*210,0),90,sc=(1.08,1,1),folder="Walls")
C="SM_Container"
for c,x,y,z,w in (("Red",700,-470,0,0),("Blue",720,-735,0,0),("Green",690,-478,259.5,4),("Rust",900,430,0,90),("Blue",1230,930,0,0),("Green",1700,-180,0,90),("Red",1700,640,0,90),("Rust",1704,-170,259.5,87),("Blue",2450,-985,0,0),("Green",2420,300,0,20),("Red",2520,930,0,0),("Blue",2510,936,259.5,-5),("Red",3330,330,0,90),("Green",3700,930,0,90),("Blue",4180,-330,0,0),("Rust",4330,640,0,90),("Green",4334,630,259.5,93),("Red",4170,-338,259.5,-3)): sm(C+c,(x,y,z),w,folder="Containers")
sm(C+"Open",(2440,-690,0),0,folder="Containers")
# generator under its roof
sm("SM_Shed",(3600,-960,0),folder="Props"); ge=spawn(unreal.DecoyGenerator,(3600,-985,2),180,name="Generator",folder="Game"); ge.get_editor_property("mesh").set_static_mesh(E.load_asset(MESH+"/SM_Generator")); block((3600,-985,70),(108,46,66),0)
light(SP,(3600,-900,340),26,WARM,700,0,-90,True,74,1.4,name="ShedLamp"); sm("SM_Bulb",(3600,-900,346),folder="Lamps",collide=False)
# cover and clutter
for x,y,z,w in ((230,-330,0,8),(340,-345,0,-14),(1335,-515,106,20),(1330,-520,0,12),(2110,620,0,30),(3060,-640,0,5),(3050,-760,0,-8),(4020,60,0,16),(4750,820,0,0),(4740,930,0,10),(1180,60,0,40)): sm("SM_Crate",(x,y,z),w)
for x,y,w in ((4560,-330,84),(4590,330,97),(2960,-170,20),(1420,420,70)): sm("SM_Barrier",(x,y,0),w)
for x,y,w in ((3250,-380,40),(4500,40,0)): sm("SM_Sandbags",(x,y,0),w)
for x,y,w in ((420,820,0),(3070,700,90),(4560,-1100,0)): sm("SM_Pallet",(x,y,0),w)
for x,y,w in ((520,1010,0),(2050,-1120,10),(4780,-720,90)): sm("SM_Dumpster",(x,y,0),w)
for x,y,w in ((150,560,20),(1500,-1000,90),(2020,160,200),(3200,1000,140),(3920,-620,40)): sm("SM_TrashBags",(x,y,0),w)
for x,y,w in ((1060,-1120,0),(2900,1000,60),(4000,1160,20)): sm("SM_Tyres",(x,y,0),w)
for x,y,w in ((1330,-400,30),(2150,720,0),(3160,-700,80),(4700,-820,10)): sm("SM_Boxes",(x,y,0),w)
for x,y in ((80,-900),(110,-960),(3880,-1150),(4870,1180)): sm("SM_Barrel",(x,y,0),rn.uniform(0,360))
for x,y in ((1480,40),(1530,95),(2880,-420),(2930,-380),(3000,560),(4480,-640),(4530,-600),(2000,1000)): barrel(x,y)
offroad(1350,-760,112); sports(4690,560,-96); sports(480,380,24)
fire(150,230,0,55); fire(2080,-180,0,60,True); fire(3060,110,0,55); fire(4080,350,0,55); fire(4800,-330,0,60)
for i in range(24): sm("SM_Litter",(rn.uniform(-200,4900),rn.uniform(-1200,1000),.6),rn.uniform(0,360),shadow=False,collide=False)
for x,y in ((560,60),(2250,40),(3900,-80),(3060,-960)): sm("SM_Manhole",(x,y,.4),folder="Ground")
for i in range(34): decal("M_DecalGrime",(rn.uniform(-200,4900),rn.uniform(-1200,1200),4),rn.uniform(90,220),rn.uniform(0,360))
for i in range(10): decal("M_DecalLitter",(rn.uniform(-100,4800),rn.uniform(-1100,1000),4),rn.uniform(60,110),rn.uniform(0,360))
for x,y,s in ((420,-80,90),(1250,-250,120),(2150,350,100),(2440,-690,70),(3500,-640,130),(4300,20,120),(4850,-40,150),(4880,80,90)): decal("M_DecalBlood",(x,y,4),s,rn.uniform(0,360))
# light: masts in the corners, a flood behind the gate
def mast(x,y,yaw,I,col,shadow):
    sm("SM_LightMast",(x,y,0),yaw-90,folder="Lamps"); r=math.radians(yaw); light(SP,(x+34*math.cos(r),y+34*math.sin(r),640),I,col,2800,yaw,-38,shadow,46,1.2,16,name="Mast")
mast(330,1180,-52,900,(1,.72,.42),True); mast(2050,-1200,68,950,(1,.72,.42),True); mast(3040,1190,-70,800,(.72,.86,1),False); mast(4860,-1180,122,950,(.72,.86,1),True)
light(SP,(5780,0,420),1500,(.72,.86,1),2400,180,-16,True,40,1.6,20,name="ExitFlood"); light(PL,(4930,-237,335),7,(1,.1,.05),500,vol=2.4,name="GateRed"); light(PL,(4930,237,335),7,(1,.1,.05),500,vol=2.4,name="GateRed")
light(PL,(2440,-690,215),5,(1,.6,.3),420,vol=1,name="TunnelGlow"); light(PL,(-180,0,300),9,(1,.1,.05),600,vol=2,name="EntryRed")
sky(.36,.05)
spawn(unreal.PlayerStart,(-150,0,110),0,name="Start",folder="Game"); zone("Exit",(5560,0,150),(260,390,250)); mark("StageStreet",(520,0,100)); mark("RifleSpot",(240,-225,100)); mark("GenSpot",(3640,-810,100),-90); mark("GateHold",(3600,-560,100)); mark("TitleCameraSpot",(0,0,0))
mark("Z1",(1180,-230,105),180)
for x,y,w in ((2100,420,180),(2150,-420,150),(2760,120,180),(2900,-900,180)): mark("Z2",(x,y,105),w)
for x,y,w in ((4260,60,180),(4480,-820,170),(4620,180,180),(3900,480,200)): mark("Z3",(x,y,105),w)
for x,y in ((4850,-960),(4880,1080),(1980,1150),(2250,-1180),(3330,1180)): mark("Z4",(x,y,105),180)
c=spawn(unreal.CameraActor,(-120,-120,170),6,2,tags=["TitleCamera"],name="TitleCamera",folder="Game"); cc=c.get_component_by_class(unreal.CameraComponent); cc.set_field_of_view(62); cc.set_editor_property("constrain_aspect_ratio",False)
# things to find
gun("BP_DecoyRifle","SM_Rifle",(232,-332,112),0,(0,0,0),(20,0,90),"Rifle")
for k_,x,y,z,n,w in (("rifle",345,-345,108,30,10),("pistol",60,-820,2,12,40),("shells",1060,-600,2,6,0),("rifle",1040,900,2,30,20),("pistol",2110,620,108,12,10),("shells",2440,-700,13,8,80),("rifle",2660,-690,13,30,0),("pistol",3050,-760,108,12,30),("rifle",3380,-1160,4,30,70),("shells",3820,-1150,4,8,10),("rifle",4020,60,108,30,0),("shells",4740,930,108,6,0),("pistol",4560,-1100,18,12,0),("rifle",4430,1120,2,30,35)): pickup(k_,(x,y,z),n,w)
for x,y,z in ((1180,60,108),(3460,-1140,4),(3060,820,2)): pickup("med",(x,y,z),45,30)
rain([((-280,-1280,0),(3130,1280,900)),((3130,-620,0),(4980,1280,900)),((4070,-1280,0),(4980,-620,900)),((5020,-400,0),(5820,400,900))])
nv=spawn(unreal.NavMeshBoundsVolume,(2750,0,150),folder="Game"); nv.set_actor_scale3d(V3(32,14,3))
shot("0_entry",(-180,0,165),0,-2); shot("1_west",(420,40,165),-4,-2); shot("2_mid",(2000,20,165),0,-2); shot("3_tunnel",(2050,-690,165),0,-3); shot("4_gen",(3600,-480,165),-90,-4); shot("5_gate",(4150,120,165),-6,2); shot("6_back",(4750,0,175),180,-3); shot("7_high",(100,-1100,620),42,-20,85); shot("8_rifle",(250,-210,175),-97,-28,60); shot("9_gun",(3600,-760,165),-90,-12,70)
les.save_current_level(); p("saved depot",len(eas.get_all_level_actors()))
