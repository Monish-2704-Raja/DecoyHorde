# places everything in L_Camp, the quarantine camp
exec(open(S+"/placelib.py").read()); open_level(R+"/Maps/L_Camp"); rn=random.Random(77)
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
# rows of blast walls with two gaps each: no straight way through
def tw(x,y0,y1):
    n=max(1,round((y1-y0)/200)); w=(y1-y0)/n
    for i in range(n): sm("SM_TWall",(x,y0+(i+.5)*w,0),90,sc=(w/200,1,1),folder="Walls")
for x,rs in ((1000,((-1288,-520),(-120,740),(1120,1288))),(2200,((-1288,-1180),(-780,90),(470,1288))),(3500,((-1288,-370),(20,780),(1170,1288)))):
    for r_ in rs: tw(x,*r_)
C="SM_Container"
for c,x,y,z,w in (("Green",1500,-330,0,90),("Rust",1560,-1000,0,0),("Blue",1500,-322,259.5,86),("Red",2760,-180,0,24),("Green",4060,330,0,90),("Blue",4130,850,0,0),("Rust",4150,838,259.5,5)): sm(C+c,(x,y,z),w,folder="Containers")
TENTS=((390,830),(2840,830),(2840,-830))
for x,y in TENTS:
    sm("SM_Tent",(x,y,0),folder="Camp")
    for dx in (-230,0,230): sm("SM_Cot",(x+dx,y+168,0),rn.uniform(-3,3),folder="Camp")
    sm("SM_Cot",(x-120,y-168,0),0,folder="Camp"); sm("SM_Boxes",(x+150,y-165,0),0)
    light(PL,(x+180,y,270),15,(.75,.9,1),620,vol=.8,name="TentLight"); light(PL,(x-180,y,270),9,(.75,.9,1),560,vol=.8,name="TentLight")
sm("SM_Tower",(640,-900,0),90,folder="Camp"); sm("SM_Tower",(4720,930,0),180,folder="Camp")
def gen(x,y,north,tag):
    s=-1 if north else 1; sm("SM_Shed",(x,y+25*s,0),180 if north else 0,folder="Props")
    g=spawn(unreal.DecoyGenerator,(x,y,2),0 if north else 180,name="Generator"+tag,folder="Game"); g.get_editor_property("mesh").set_static_mesh(E.load_asset(MESH+"/SM_Generator")); block((x,y,70),(108,46,66),0)
    light(SP,(x,y+85*s,340),30,WARM,750,0,-90,True,74,1.4,name="ShedLamp"); sm("SM_Bulb",(x,y+85*s,346),folder="Lamps",collide=False); mark(tag,(x+40,y+175*s,100),90 if north else -90)
gen(1600,985,True,"GenSpot"); gen(4200,-985,False,"GenSpot2"); mark("GateHold",(4200,-560,100))
for x,y,z,w in ((230,-330,0,8),(345,-350,0,-14),(1420,300,0,20),(2420,-520,0,12),(3260,330,0,30),(3700,-700,0,5),(4640,-980,0,-8),(4560,330,0,16),(2060,-300,0,0)): sm("SM_Crate",(x,y,z),w)
for x,y,w in ((720,120,80),(1900,360,75),(2460,180,15),(3820,60,84),(4560,-300,84),(4590,330,97)): sm("SM_Barrier",(x,y,0),w)
for x,y,w in ((640,-250,80),(1800,-560,15),(3250,-260,70),(4440,60,90)): sm("SM_Sandbags",(x,y,0),w)
for x,y,w in ((1900,-1120,0),(3650,1150,90),(4860,-1060,0)): sm("SM_Pallet",(x,y,0),w)
for x,y,w in ((60,-1060,0),(3370,-1030,90),(4620,640,0)): sm("SM_Dumpster",(x,y,0),w)
for x,y,w in ((130,480,20),(2060,620,90),(2600,330,200),(3660,560,140),(4800,420,40)): sm("SM_TrashBags",(x,y,0),w)
for x,y,w in ((860,1180,0),(2330,-1150,60),(3640,-1160,20)): sm("SM_Tyres",(x,y,0),w)
for x,y,w in ((880,-420,30),(2060,-640,0),(3360,700,80),(4700,-420,10)): sm("SM_Boxes",(x,y,0),w)
for x,y in ((120,-720),(160,-770),(2040,1180),(3380,-560),(4860,640)): sm("SM_Barrel",(x,y,0),rn.uniform(0,360))
for x,y in ((1240,120),(1290,170),(1760,-620),(2400,620),(2450,670),(3160,120),(3200,170),(3760,-340),(4460,-560),(4510,-610),(4700,160),(860,360)): barrel(x,y)
offroad(1880,-820,64); offroad(4480,1170,4); sports(330,110,-22)
fire(120,250,0,55); fire(1240,-420,0,60,True); fire(1960,40,0,55); fire(2420,-320,0,55); fire(3340,-120,0,60,True); fire(3700,300,0,55); fire(4640,-120,0,60); fire(4850,-260,0,50)
for i in range(26): sm("SM_Litter",(rn.uniform(-200,4900),rn.uniform(-1200,1200),.6),rn.uniform(0,360),shadow=False,collide=False)
for x,y in ((560,60),(1750,140),(3000,120),(3900,-200)): sm("SM_Manhole",(x,y,.4),folder="Ground")
for i in range(36): decal("M_DecalGrime",(rn.uniform(-200,4900),rn.uniform(-1200,1200),4),rn.uniform(90,220),rn.uniform(0,360))
for i in range(12): decal("M_DecalLitter",(rn.uniform(-100,4800),rn.uniform(-1100,1100),4),rn.uniform(60,110),rn.uniform(0,360))
for x,y,s in ((420,-60,100),(390,830,120),(1010,-330,140),(1700,200,110),(2200,260,150),(2840,830,130),(2840,-830,150),(3500,-180,140),(4200,-620,130),(4750,0,150)): decal("M_DecalBlood",(x,y,4),s,rn.uniform(0,360))
def mast(x,y,yaw,I,col,shadow):
    sm("SM_LightMast",(x,y,0),yaw-90,folder="Lamps"); r=math.radians(yaw); light(SP,(x+34*math.cos(r),y+34*math.sin(r),640),I,col,2800,yaw,-38,shadow,46,1.2,16,name="Mast")
CO=(.66,.84,1); mast(880,-1180,112,850,CO,True); mast(1120,1180,-58,800,CO,False); mast(3390,1180,-118,900,CO,True); mast(3620,-540,42,850,CO,True); mast(4880,-1190,135,750,(1,.45,.25),False)
light(SP,(5780,0,420),1500,CO,2400,180,-16,True,40,1.6,20,name="ExitFlood"); light(PL,(4930,-237,335),7,(1,.1,.05),500,vol=2.4,name="GateRed"); light(PL,(4930,237,335),7,(1,.1,.05),500,vol=2.4,name="GateRed")
for x,y in ((1000,-320),(1000,930),(2200,-980),(2200,280),(3500,-175),(3500,975)): light(PL,(x,y,330),6,(1,.12,.06),520,vol=2.2,name="GapRed")
light(PL,(-180,0,300),9,(1,.1,.05),600,vol=2,name="EntryRed")
sky(.27,.072)
spawn(unreal.PlayerStart,(-150,0,110),0,name="Start",folder="Game"); zone("Exit",(5560,0,150),(260,390,250)); mark("StageStreet",(520,0,100)); mark("RifleSpot",(240,-225,100))
mark("Z1",(880,-320,105),180); mark("Z1",(840,930,105),180)
for x,y,w in ((1420,120,180),(1850,120,180),(2000,-980,180),(1300,680,200)): mark("Z2",(x,y,105),w)
for x,y,w in ((2640,330,180),(3100,-500,170),(3780,-60,180),(4300,100,200),(4660,-780,160)): mark("Z3",(x,y,105),w)
for x,y in ((4880,-900),(4880,1100),(3300,1160),(2400,-1160),(1200,-1160)): mark("Z4",(x,y,105),180)
gun("BP_DecoyStorm","SM_Storm",(232,-332,116),0,(0,0,0),(20,0,90),"Storm")
for k_,x,y,z,n,w in (("heavy",345,-350,108,75,10),("shells",390,690,2,8,20),("rifle",2060,-300,108,30,0),("heavy",1560,780,3,75,30),("rifle",1420,300,108,30,10),("heavy",2840,700,2,75,80),("pistol",2420,-520,108,12,0),("shells",3260,330,108,8,0),("heavy",3700,-700,108,75,30),("rifle",4640,-980,108,30,20),("heavy",4560,330,108,75,0),("pistol",4060,620,2,12,0)): pickup(k_,(x,y,z),n,w)
for x,y,z in ((560,830,2),(2700,-830,2),(3000,830,2),(4420,-820,4)): pickup("med",(x,y,z),45,30)
rain([((-280,-1280,0),(30,1280,900)),((30,-1280,0),(750,604,900)),((30,1056,0),(750,1280,900)),((750,-1280,0),(1140,1280,900)),((1140,-1280,0),(2060,630,900)),((2060,-1280,0),(2480,1280,900)),((2480,-1280,0),(3200,-1056,900)),((2480,-604,0),(3200,604,900)),((2480,1056,0),(3200,1280,900)),((3200,-1280,0),(3740,1280,900)),((3740,-650,0),(4660,1280,900)),((4660,-1280,0),(4980,1280,900)),((5020,-400,0),(5820,400,900))])
c=spawn(unreal.CameraActor,(-120,-120,170),6,2,tags=["TitleCamera"],name="TitleCamera",folder="Game"); cc=c.get_component_by_class(unreal.CameraComponent); cc.set_field_of_view(62); cc.set_editor_property("constrain_aspect_ratio",False)
nv=spawn(unreal.NavMeshBoundsVolume,(2750,0,150),folder="Game"); nv.set_actor_scale3d(V3(32,14,3))
shot("0_entry",(-180,0,165),0,-2); shot("1_gun",(140,-120,165),-60,-10); shot("2_tent",(60,830,165),0,-2); shot("3_mid",(1100,-320,165),30,-2); shot("4_gen",(1600,560,165),90,-4); shot("5_row",(2300,280,165),0,-2); shot("6_gen2",(4200,-460,165),-90,-4); shot("7_gate",(4000,-60,165),0,2); shot("8_tower",(4300,0,165),60,8)
les.save_current_level(); p("saved camp",len(eas.get_all_level_actors()))
