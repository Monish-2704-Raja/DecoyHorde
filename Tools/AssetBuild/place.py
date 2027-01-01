# places everything in L_Street
LEVEL=R+"/Maps/L_Street"
exec(open(S+"/placelib.py").read()); open_level(LEVEL)
for n in ("Start","N1","N2","N3","N4","N5","Back","S1","S2","Shop","S3","S4","S5","End"): sm("SM_Bld"+n,folder="Buildings")
for n in ("SM_Road","SM_Sidewalk","SM_ShopRoom"): sm(n,folder="Ground")
# an unseen slope over the kerbs, so that nobody trips on them
for n in ("SM_KerbRamp",): a=sm(n,folder="Ground",shadow=False); a.static_mesh_component.set_visibility(False)
sm("SM_Gate",(5550,0,-4),0,folder="Ground")
Z=13
# street lamps: (x, side, fault, shadows, buzz)
lamp(520,392,180,.0,True); lamp(1420,-392,0,.35,False,buzz=True); lamp(2750,392,180,0,True); lamp(3560,-392,0,.55,False,buzz=True); lamp(4560,392,180,.12,True); 
lamp(5900,-392,0,0,False,I=260)
W_=dict(I=95,radius=1100)
lamp(3012,1150,-90,.3,False,wall=300,buzz=True,**W_); lamp(4100,1812,0,.08,True,wall=310,col=(.75,.95,.8),**W_); lamp(4788,1300,90,.2,False,wall=300,**W_); lamp(5050,2188,180,0,False,wall=310,**W_)
# lights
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
sky()
# ---------- zones and markers
spawn(unreal.PlayerStart,(-560,0,110),0,name="Start",folder="Game")
zone("DecoyZone",(4000,2000,150),(900,230,200)); zone("Exit",(6000,0,150),(330,600,250)); mark("GateHold",(5330,40,100)); mark("TitleCameraSpot",(0,0,0))
mark("StageStreet",(900,0,100)); mark("StageGate",(3350,0,100)); mark("ShopGun",(2230,-920,110)); mark("AlleyIn",(3200,760,100)); mark("DecoySpot",(3900,2000,100))
mark("Z1",(640,60,100),0)
for x,y,w in ((1700,160,160),(2180,-430,100),(2950,180,200)): mark("Z2",(x,y,105),w)
for x,y,w in ((5250,-130,180),(5330,80,175),(5180,210,190),(5430,-30,180),(5400,180,185),(5120,10,170)): mark("Z3",(x,y,105),w)
for x,y in ((6350,-200),(6400,150)): mark("Z4",(x,y,105),180)
c=spawn(unreal.CameraActor,(1030,-190,150),8,3,tags=["TitleCamera"],name="TitleCamera",folder="Game"); cc=c.get_component_by_class(unreal.CameraComponent); cc.set_field_of_view(62); cc.set_editor_property("constrain_aspect_ratio",False)
gun("BP_DecoyShotgun","SM_Shotgun",(2230,-1000,125),0,(-10,-4,-14),(70,90,0),"Shotgun"); mark("RifleSpot",(4560,2010,100))
gun("BP_DecoyRifle","SM_Rifle",(4640,2085,24),0,(0,0,0),(20,0,90),"Rifle")
for k,x,y,z,n,w in (("pistol",620,-440,Z,12,20),("pistol",1560,430,Z,12,70),("shells",2420,-800,2,6,10),("shells",3090,1420,2,6,40),("pistol",3350,1950,2,12,0),("rifle",4560,2130,2,30,15),("shells",4900,1500,2,6,70),("pistol",4080,-440,Z,12,110),("rifle",5160,930,2,30,50)): pickup(k,(x,y,z+2),n,w)
for x,y,z in ((1980,-820,2),(3120,1950,2)): pickup("med",(x,y,z+2),45,30)
for x,y in ((1690,-215),(3380,-250),(3430,-215),(5010,230)): barrel(x,y,-4)
fire(4980,1120,0,45); fire(2960,470,Z,50); fire(5330,300,-4,60)
rb=spawn(unreal.DecoyRain,(0,0,0),name="Rain",folder="Game"); bx=lambda a,c:unreal.Box(min=V3(*a),max=V3(*c))
try: rb.set_editor_property("areas",[bx((60,-580,0),(6600,580,900)),bx((3010,600,0),(3390,2180,900)),bx((4810,600,0),(5190,2180,900)),bx((3390,1810,0),(4810,2190,900))])
except Exception as x: p("rain",x)
nv=spawn(unreal.NavMeshBoundsVolume,(3000,450,150),folder="Game"); nv.set_actor_scale3d(V3(40,20,3)); p("nav bounds",nv.get_actor_bounds(False))
# ---------- props
for n in (SC+"SM_SportsCar",SC+"SM_SportsCar_Wheel",OF+"SM_Offroad_Body",OF+"SM_Offroad_Tire"): bb=E.load_asset(n).get_bounds(); p(n,bb.origin,bb.box_extent)
sports(1120,262,4); offroad(2120,250,176); sports(2560,-120,-52); sports(3800,-268,181); offroad(4330,150,64)
# overturned barricade line before the gate, open in the middle and at the alley mouth
sm("SM_Barrier",(4640,-250,-6),84); sm("SM_Barrier",(4660,-40,-6),97); sm("SM_Wire",(4640,-250,76),84); sm("SM_Sandbags",(4560,-130,-4),92); sm("SM_Barrier",(5010,-300,-6),12)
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
for i in range(22): x=rn.uniform(100,5400); y=rn.uniform(-560,560); decal("M_DecalGrime",(x,y,5),rn.uniform(80,190),rn.uniform(0,360))
for i in range(16): x=rn.uniform(200,5300); y=rn.choice((rn.uniform(-560,-390),rn.uniform(390,560))); decal("M_DecalLitter",(x,y,Z),rn.uniform(60,110),rn.uniform(0,360))
for x,y,s in ((900,-120,90),(1260,40,60),(2240,-500,80),(2600,40,110),(4480,-190,120),(5200,60,150),(5380,-120,110),(5480,40,90),(3250,1100,70),(-120,20,60),(4050,2040,90)): decal("M_DecalBlood",(x,y,4),s,rn.uniform(0,360))
decal("M_DecalBlood",(430,598,150),60,wallyaw=90); decal("M_DecalBlood",(2990,980,140),75,wallyaw=180); decal("M_DecalBlood",(5060,-598,150),70,wallyaw=-90)
# ---------- tour cameras
shot("0_z1",(830,60,150),180,0,50); shot("0_z2",(1540,160,145),0,-3,50); shot("0_z3",(4900,40,145),0,-2,55); shot("0_z4",(2230,-540,150),88,0,50); shot("0_z5",(2770,180,150),0,0,50); shot("1_hall",(-600,-60,165),4,-3); shot("1_door",(-60,0,165),2); shot("2_street",(420,-60,165),4); shot("2_mid",(1500,120,165),-18); shot("2_shop",(2230,-250,165),-95); shot("2_inside",(2230,-700,165),-98,-6); shot("2_back",(2900,-100,165),172); shot("3_block",(3500,60,165),0); shot("3_gate",(4880,30,165),2,2,70)
shot("4_alleyA",(3200,520,165),92); shot("4_lane",(3450,2030,165),-4); shot("4_alleyB",(5000,1750,165),-90); shot("4_exit",(5350,40,165),0)
les.save_current_level() ; p("saved",len(eas.get_all_level_actors()))
