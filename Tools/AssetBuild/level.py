import sys; sys.path.insert(0,"/private/tmp/claude-501/s/084649044005/scratchpad")
from kit import *
only=os.environ.get("ONLY","props,bld,level,bp"); t0=time.time()
SX0,SX1,DX0,DX1=1800,2600,330,470   # shop: world X range, local door
def frontS(b,x0): b.push((x0,-600,0),0)
def frontN(b,x1): b.push((x1,600,0),180)
def faceE(b,x,ymax): b.push((x,ymax,0),-90)
def faceW(b,x,ymin): b.push((x,ymin,0),90)
def buildings():
    G=lambda *a:list(a)
    b=B("SM_BldStart"); b.push((0,600,0),-90); H=startfront(b); roofstuff(b,1200,700,H,1); b.pop(); b.bake()
    b=B("SM_BldN1"); frontN(b,1150); H=facade(b,1150,3,"M_Brick",G(("win",1,{"k":"boards"}),("door",.9,{"lit":"warm"}),("shop",2.4,{"sign":1,"lit":"dark","mat":"M_MetalRed"}),("win",1)),"dwBdadsdWdbd",seed=1); roofstuff(b,1150,900,H,1); b.pop(); b.bake()
    b=B("SM_BldN2"); frontN(b,2100); H=facade(b,950,2,"M_PlasterGreen",G(("shutter",1.4,{"mat":"M_MetalGreen"}),("door",.9,{"lit":"dark"}),("win",1),("win",1)),"sdasdbdw",seed=2,trim="M_Concrete"); roofstuff(b,950,900,H,2); b.pop(); b.bake()
    b=B("SM_BldN3"); frontN(b,3000); H=facade(b,900,3,"M_BrickPale",G(("shop",2.2,{"sign":2,"lit":"cold","mat":"M_MetalGreen"}),("door",1,{"lit":"dark"})),"dcdbdBdadddc",seed=3); roofstuff(b,900,600,H,3); b.pop()
    faceE(b,3000,1800); facade(b,1200,3,"M_BrickDark",G(("wall",1),("win",1,{"k":"boards"}),("wall",1),("door",1,{"lit":"dark","mat":"M_MetalGreen"}),("wall",1)),"ddabdddsdad",seed=4,trim="M_Concrete"); b.pop(); b.bake()
    b=B("SM_BldN4"); frontN(b,4800); H=facade(b,1400,3,"M_Plaster",G(("win",1),("shutter",1.5,{}),("shop",2.2,{"sign":4,"lit":"dark"}),("door",1,{"lit":"dark"}),("win",1,{"k":"boards"})),"dsdWdbdBdadsdbdcd",seed=5); roofstuff(b,1400,1200,H,5); b.pop()
    faceW(b,3400,600); facade(b,1200,3,"M_BrickDark",G(("wall",1),("shutter",1.2,{}),("wall",1),("win",1)),"adbddsdda",seed=6,trim="M_Concrete"); b.pop()
    faceE(b,4800,1800); facade(b,1200,3,"M_BrickDark",G(("win",1),("wall",1),("door",1,{"lit":"warm","mat":"M_MetalRed"}),("wall",1)),"dabdwddab",seed=7,trim="M_Concrete"); b.pop()
    b.push((3400,1800,0),0); facade(b,1400,3,"M_BrickDark",G(("wall",1),("door",1,{"lit":"warm","mat":"M_MetalGreen"}),("wall",1),("shutter",1.3,{}),("win",1)),"adddbadrddab",seed=8,trim="M_Concrete"); b.pop(); b.bake()
    b=B("SM_BldN5"); frontN(b,6700); H=facade(b,1500,3,"M_Brick",G(("shutter",1.5,{}),("win",1),("door",1,{"lit":"dark"}),("shutter",1.5,{})),"dbddadsd",seed=9); roofstuff(b,1500,1000,H,9); b.pop()
    faceW(b,5200,600); facade(b,1700,3,"M_BrickDark",G(("wall",1),("win",1,{"k":"boards"}),("wall",1),("shutter",1.2,{"mat":"M_MetalGreen"}),("wall",1)),"ddabdddsdad",seed=10,trim="M_Concrete"); b.pop(); b.bake()
    b=B("SM_BldBack"); b.push((5200,2200,0),180); H=facade(b,2200,3,"M_BrickDark",G(("wall",1),("shutter",1.2,{}),("win",1),("door",1,{"lit":"dark"}),("wall",1),("win",1,{"k":"boards"}),("shutter",1.2,{"mat":"M_MetalGreen"}),("wall",1)),"dabddddsdadwdbd",seed=11,trim="M_Concrete"); roofstuff(b,2200,500,H,11); b.pop()
    faceE(b,3000,2200); facade(b,400,3,"M_BrickDark",G(("wall",1),("win",1)),"dbad",seed=12,trim="M_Concrete",extras=False); b.pop(); b.bake()
    b=B("SM_BldS1"); frontS(b,0); H=facade(b,850,3,"M_PlasterRed",G(("win",1),("door",1,{"lit":"warm"}),("shutter",1.5,{})),"dwdsBdadd",seed=13); roofstuff(b,850,900,H,13); b.pop(); b.bake()
    b=B("SM_BldS2"); frontS(b,850); H=facade(b,950,2,"M_BrickPale",G(("shop",2.4,{"sign":3,"lit":"cold","mat":"M_MetalIn"}),("door",1,{"lit":"dark"}),("win",.9)),"dabdsdcd",seed=14); roofstuff(b,950,900,H,14); b.pop(); b.bake()
    b=B("SM_BldShop"); frontS(b,SX0); H=shopbuilding(b); roofstuff(b,800,900,H,15); b.pop(); b.bake()
    b=B("SM_BldS3"); frontS(b,2600); H=facade(b,1150,3,"M_Brick",G(("win",1,{"k":"boards"}),("shutter",1.5,{"mat":"M_MetalGreen"}),("door",1,{"lit":"warm"}),("win",1),("win",1)),"dbWddadsddrd",seed=16); roofstuff(b,1150,900,H,16); b.pop(); b.bake()
    b=B("SM_BldS4"); frontS(b,3750); H=facade(b,1050,2,"M_Plaster",G(("shutter",1.5,{}),("win",1),("door",1,{"lit":"dark"}),("shutter",1.5,{"mat":"M_MetalGreen"})),"dsbdadwB",seed=17); roofstuff(b,1050,900,H,17); b.pop(); b.bake()
    b=B("SM_BldS5"); frontS(b,4800); H=facade(b,1900,3,"M_BrickDark",G(("win",1,{"k":"boards"}),("door",1,{"lit":"warm"}),("shutter",1.5,{}),("shutter",1.5,{}),("win",1),("win",1),("shutter",1.5,{})),"dbdaddsdBdbd",seed=18); roofstuff(b,1900,900,H,18); b.pop(); b.bake()
    b=B("SM_BldEnd"); b.push((6700,-600,0),90); H=facade(b,1200,4,"M_BrickDark",G(("win",1),("shutter",1.5,{}),("win",1)),"dddbdwd",seed=19); roofstuff(b,1200,500,H,19); b.pop(); b.bake()
def room(b,x0,x1,y0,y1,h,floor,wallm,holes=(),ceil="M_PlasterIn",skirt="M_WoodDark"):
    """inside faces of a room. holes are in the y1 (front) wall"""
    n=int((x1-x0)/160)+1; m=int((y1-y0)/160)+1
    b.poly(floor,[(x0,y0,0),(x1,y0,0),(x1,y1,0),(x0,y1,0)],nrm=(0,0,1)); b.poly(ceil,[(x0,y0,h),(x1,y0,h),(x1,y1,h),(x0,y1,h)],nrm=(0,0,-1))
    b.poly(wallm,[(x0,y0,0),(x0,y1,0),(x0,y1,h),(x0,y0,h)],nrm=(1,0,0)); b.poly(wallm,[(x1,y0,0),(x1,y1,0),(x1,y1,h),(x1,y0,h)],nrm=(-1,0,0)); b.poly(wallm,[(x0,y0,0),(x1,y0,0),(x1,y0,h),(x0,y0,h)],nrm=(0,1,0))
    xs=sorted({x0,x1,*[q for k in holes for q in k[:2]]}); zs=sorted({0,h,*[q for k in holes for q in k[2:4]]})
    for a,c in zip(xs,xs[1:]):
        for d,e in zip(zs,zs[1:]):
            if not any(k[0]<(a+c)/2<k[1] and k[2]<(d+e)/2<k[3] for k in holes): b.poly(wallm,[(a,y1,d),(c,y1,d),(c,y1,e),(a,y1,e)],nrm=(0,-1,0))
    for a in range(int((x1-x0)/90)): b.b2(ceil,(x0+a*90+40,y0,h-9),(x0+a*90+50,y1,h),b=1)
    b.b2(skirt,(x0,y0,0),(x1,y0+3,14),b=1); b.b2(skirt,(x0,y0,0),(x0+3,y1,14),b=1); b.b2(skirt,(x1-3,y0,0),(x1,y1,14),b=1)
    b.b2(skirt,(x0,y0,100),(x1,y0+3,106),b=1); b.b2(skirt,(x0,y0,100),(x0+3,y1,106),b=1); b.b2(skirt,(x1-3,y0,100),(x1,y1,106),b=1)
def startfront(b):
    H=facade(b,1200,3,"M_Brick",[("win",250),("win",250,{"k":"boards"}),("open",200,{"a":35,"c":165,"h":262}),("win",250),("win",250,{"k":"boards"})],"dbdadwdsdB",seed=20,gmat="M_Trim",bays=5)
    for x in (520,665): b.b2("M_Trim",(x,-20,0),(x+15,14,285),b=2)
    b.b2("M_Trim",(505,-20,262),(695,26,290),b=3); b.b2("M_Trim",(490,-20,290),(710,70,300),b=2); poster(b,455,165,0); poster(b,760,160,2,tilt=2); poster(b,812,172,1,tilt=-3)
    b.box("M_WoodDark",(540,64,131),(5,118,258),b=1.5,yaw=-10)  # open door leaf
    # hall behind the door
    b.push((0,-20,0)); room(b,380,820,-680,0,300,"M_Tile","M_PlasterIn",[(535,665,0,262)]); b.pop()
    for i in range(7): b.b2("M_WoodIn",(390,-690+i*0,0+i*18),(480,-470-i*30,18+i*18),b=1) if i<0 else None
    for r in range(3):
        for c in range(6): b.b2("M_MetalIn",(384,-420+c*30,120+r*28),(402,-392+c*30,146+r*28),b=1); b.b2("M_Brass",(402,-408+c*30,130+r*28),(403,-403+c*30,136+r*28),b=0)
    for i in range(10): b.tube("M_MetalIn",[(806,-400+i*11,14),(806,-400+i*11,84)],4.5,8)
    b.b2("M_MetalIn",(800,-405,20),(812,-296,26),b=1); b.b2("M_MetalIn",(800,-405,72),(812,-296,78),b=1)
    poster(b,620,175,0,y=-699.0); poster(b,560,170,1,y=-699,tilt=4)
    b.box("M_WoodIn",(470,-610,46),(110,46,5),b=1); 
    for x in (422,518): 
        for y in (-628,-592): b.box("M_WoodIn",(x,y,22),(5,5,44),b=.6)
    for x,y,a in ((740,-610,20),(700,-560,100)): b.box("M_WoodIn",(x,y,45),(42,42,4),b=1,yaw=a); b.push((x,y,0),a); b.b2("M_WoodIn",(-21,17,45),(21,21,95),b=1); [b.b2("M_WoodIn",(p_-2,q_-2,0),(p_+2,q_+2,44),b=.5) for p_ in(-18,18) for q_ in (-18,18)]; b.pop()
    return H
def shopbuilding(b):
    wins=[(40,300),(500,760)]; holes=[(DX0,DX1,0,250)]+[(a,c,52,272) for a,c in wins]
    H=facade(b,800,2,"M_BrickDark",[("open",1,{"a":0,"c":800,"h":330})],"dwsdbd",seed=15,gh=380)  # upper part; its ground wall is cut by the real front below
    return H
def shopground(b):
    wins=[(40,300),(500,760)]; holes=[(DX0,DX1,0,250)]+[(a,c,52,272) for a,c in wins]; w="M_WoodDark"
    wall(b,w,0,800,0,330,holes,depth=14)
    for a,c in wins:
        b.quad("M_ShopGlass",[(a,-8,272),(c,-8,272),(c,-8,52),(a,-8,52)],GUV,nrm=(0,1,0))
        for i in range(3): x=a+(c-a)*i/2; b.b2(w,(x-4,-12,52),(x+4,2,272),b=1)
        b.b2(w,(a,-12,236),(c,1,241),b=1); b.b2(w,(a-8,-6,42),(c+8,10,52),b=2)
        for i in range(2): x=a+(c-a)*i/2; b.b2(w,(x+12,0,10),(x+(c-a)/2-12,4,38),b=2)
    for x in (4,312,478,770): b.b2(w,(x,-4,0),(x+18,9,300),b=2)
    b.b2(w,(0,-4,284),(800,16,330),b=2); b.b2(w,(-4,-4,330),(804,26,338),b=2); signboard(b,90,710,289,327,18,0)
    b.box("M_WoodDark",(DX0+4,-66,123),(5,118,246),b=1.5,yaw=8); b.b2("M_Concrete",(DX0-6,-6,0),(DX1+6,26,15),b=2)
    poster(b,272,200,2,y=-6,w=34); poster(b,520,90,3,y=-6,w=30)
    b.push((0,-14,14)); room(b,10,790,-640,0,316,"M_WoodIn","M_PlasterIn",[(DX0,DX1,0,236)]+[(a,c,38,258) for a,c in wins]); 
    # counter with glass front
    b.b2("M_WoodDark",(250,-430,0),(640,-370,88),b=2); b.b2("M_WoodIn",(244,-438,88),(646,-362,95),b=2)
    for i in range(4): b.b2("M_WoodDark",(262+i*94,-370,12),(344+i*94,-366,78),b=2)
    b.b2("M_MetalIn",(560,-425,95),(610,-385,118),b=3); b.box("M_MetalIn",(585,-400,126),(44,20,12),b=2,roll=-28); b.b2("M_Rubber",(566,-384,97),(604,-380,112),b=.5)
    # gun wall: pegboard, racks and empty pegs
    b.b2("M_WoodDark",(200,-637,112),(700,-632,262),b=1.5)
    for i in range(4):
        z=132+i*32; b.b2("M_WoodIn",(220,-632,z-9),(680,-626,z-5),b=.6)
        for k in range(2):
            if (i,k) in ((0,1),(2,0)): continue
            x=330+k*230; b.tube("M_GunMetal",[(x-10,-627,z),(x+82,-627,z+1)],1.3,8); b.b2("M_GunMetal",(x-34,-629,z-3),(x-6,-625,z+3),b=.5); b.box("M_GunWood",(x-62,-627,z-4),(54,3.5,8),b=1,pitch=6); b.tube("M_GunWood",[(x+6,-627,z-2.5),(x+36,-627,z-2)],2.3,8)
    def shelf(x0,x1,y0,y1,n,seed):
        rn=random.Random(seed)
        for x in (x0,x1-4): b.b2("M_WoodDark",(x,y0,0),(x+4,y1,190),b=1)
        for i in range(n):
            z=8+i*178/n; b.b2("M_WoodIn",(x0,y0,z),(x1,y1,z+3),b=.6); L=y0+5
            while L<y1-26 if y1-y0>x1-x0 else False:
                s_=rn.uniform(10,24); hh=rn.uniform(10,26)
                if rn.random()<.72: b.box(rn.choice(("M_Card","M_MetalGreen","M_ShellRed","M_MetalIn","M_Plastic")),((x0+x1)/2+rn.uniform(-4,4),L+s_/2,z+3+hh/2),(min(24,x1-x0-8),s_,hh),b=.8,yaw=rn.uniform(-9,9),var=.3)
                L+=s_+rn.uniform(1,8)
    shelf(14,48,-620,-330,5,1); shelf(14,48,-310,-60,5,2); shelf(752,786,-600,-330,5,3); shelf(752,786,-310,-60,5,4)
    b.push((0,0,0)); b.b2("M_WoodDark",(120,-260,0),(230,-160,74),b=2); 
    for i in range(7): b.box("M_ShellRed" if i%2 else "M_Card",(138+i*13,-210+(i%3)*14,80),(11,16,11),b=.8,yaw=i*9)
    b.pop(); b.box("M_WoodDark",(620,-170,22),(190,36,5),b=1,yaw=24,pitch=9); b.box("M_WoodDark",(600,-205,12),(160,34,5),b=1,yaw=-10)
    rn=random.Random(9)
    for i in range(22): b.box(rn.choice(("M_Card","M_ShellRed","M_MetalIn")),(rn.uniform(90,720),rn.uniform(-340,-40),4),(rn.uniform(6,18),rn.uniform(5,12),rn.uniform(3,9)),b=.6,yaw=rn.uniform(0,180),var=.3)
    # a mounted boat oar and a fish crate, for a tackle shop
    b.tube("M_WoodIn",[(12,-500,232),(12,-200,240)],3,8); b.b2("M_WoodIn",(10,-200,228),(14,-130,252),b=1.5); poster(b,150,170,2,y=-638); poster(b,90,165,1,y=-638,tilt=-3)
    b.pop()
def gate():
    b=B("SM_Gate"); X=0
    def pier(y): b.b2("M_BrickDark",(-42,y-42,0),(42,y+42,420),b=3); b.b2("M_Trim",(-50,y-50,0),(50,y+50,36),b=4); b.b2("M_Trim",(-52,y-52,420),(52,y+52,442),b=4); b.b2("M_Trim",(-40,y-40,442),(40,y+40,462),b=4); b.lathe("M_Trim",(0,y,462),[(16,0),(12,8),(26,22),(30,40),(22,58),(0,66)],16)
    pier(-232); pier(232)
    def leaf(hinge,yaw,w,sg):
        b.push((0,hinge,0),yaw)
        for z in (16,130,292): b.b2("M_Metal",(-3,min(0,sg*w),z),(3,max(0,sg*w),z+8),b=1)
        for y in (0,sg*w): b.b2("M_Metal",(-4,y-4,6),(4,y+4,310),b=1)
        n=int(w/14)
        for i in range(1,n): y=sg*w*i/n; z=322+26*math.sin(math.pi*.5*i/n); b.tube("M_Metal",[(0,y,16),(0,y,z)],1.7,7,caps=False); b.lathe("M_Rust",(0,y,z),[(1.7,0),(4,5),(0,18)],6)
        b.box("M_Metal",(0,sg*w/2,75),(5,math.hypot(w,108),7),b=1,roll=sg*math.degrees(math.atan2(108,w))); b.b2("M_MetalYellow",(4,sg*w/2-46,170),(7,sg*w/2+46,232),b=1)
        b.pop()
    leaf(-190,0,175,1); leaf(190,62 ,175,-1)   # one leaf shut, one pushed half open
    b.push((-4.6,0,0)); b.pop()
    for s in (-1,1):   # sheet wall from pier to facade
        for i in range(21):
            y=s*(280+i*16); b.b2("M_Rust" if (i*7+s)%5<2 else "M_MetalIn",(-4 if i%2 else -8,y-8,0),(0 if i%2 else -4,y+8,318+((i*37)%5)*3),b=.8,var=.2)
        for z in (60,190,300): b.b2("M_Metal",(0,s*440-165,z),(7,s*440+165,z+9),b=1)
        for y in (330,520): b.box("M_Metal",(52,s*y,120),(8,8,270),b=1,pitch=-24)
    b.tube("M_Metal",[(0,-232,505),(0,-120,566),(0,0,586),(0,120,566),(0,232,505)],4,8); b.tube("M_Metal",[(0,-232,470),(0,232,470)],4,8)
    for i in range(1,12): y=-232+i*38.6; b.tube("M_Metal",[(0,y,470),(0,y,505+81*math.cos(y/232*1.5))],1.4,6,caps=False)
    b.push((-6,0,0),90); signboard(b,-200,200,474,512,6,5,False); b.pop()
    b.bake()
def ground():
    b=B("SM_Road"); xs=list(range(-100,6900,100)); ys=[-350,-330,-250,-120,0,120,250,330,350]; h=lambda x,y:-3-6*(abs(y)/350)**3+1.5*math.sin(x*.004+y*.01)*math.cos(y*.006)
    for x in xs:
        for y,y2 in zip(ys,ys[1:]): q=[(x,y),(x+100,y),(x+100,y2),(x,y2)]; b.poly("M_Asphalt",[(a,c,h(a,c)) for a,c in q],nrms=[norm((-.0,.00015*c*abs(c)/90,1)) for a,c in q],col=1.0)
    for i in range(0,33): x=i*200; b.poly("M_RoadPaint",[(x,-7,h(x,-7)+.5),(x+110,-7,h(x+110,-7)+.5),(x+110,7,h(x+110,7)+.5),(x,7,h(x,7)+.5)],nrm=(0,0,1)) if i%2==0 else None
    for i in range(9): y=-300+i*72; b.poly("M_RoadPaint",[(3040,y,h(3040,y)+.6),(3300,y,h(3300,y)+.6),(3300,y+38,h(3300,y+38)+.6),(3040,y+38,h(3040,y+38)+.6)],nrm=(0,0,1))
    b.bake()
    b=B("SM_KerbRamp")
    for s,rs in ((-1,[(-100,6800)]),(1,[(-100,3000),(3400,4800),(5200,6800)])):
        for a,c in rs: b.poly("M_Concrete",[(a,s*318,-2),(c,s*318,-2),(c,s*376,15),(a,s*376,15)],nrm=(0,-s*.28,.96))
    b.bake()
    b=B("SM_Sidewalk")
    def slab(mat,x0,x1,y0,y1,z):
        nx,ny=max(1,int((x1-x0)/200)),max(1,int((y1-y0)/200))
        for i in range(nx):
            for j in range(ny): a,c=x0+(x1-x0)*i/nx,x0+(x1-x0)*(i+1)/nx; d,e=y0+(y1-y0)*j/ny,y0+(y1-y0)*(j+1)/ny; b.poly(mat,[(a,d,z),(c,d,z),(c,e,z),(a,e,z)],nrm=(0,0,1),col=b.rnd.uniform(.85,1.1))
    def kerb(x0,x1,s):
        x=x0
        while x<x1-5: l=min(98,x1-x); b.b2("M_Concrete",(x+.6,min(s*350,s*372),-14),(x+l-.6,max(s*350,s*372),13.5+b.rnd.uniform(-.5,.5)),b=2.2,var=.2); x+=98
    for s,rs in ((-1,[(-100,6800)]),(1,[(-100,3000),(3400,4800),(5200,6800)])):
        for a,c in rs: slab("M_Paving",a,c,min(s*372,s*640),max(s*372,s*640),13); kerb(a,c,s)
    for a,c in ((3000,3400),(4800,5200)): slab("M_Cobble",a,c,350,1800,0)
    slab("M_Cobble",3000,5200,1800,2230,0)
    for a in (3000,3400,4800,5200):
        for s in (1,): b.b2("M_Concrete",(a-10 if a in(3000,4800) else a-10,372,-10),(a+10,640,13.5),b=2)
    b.bake()
if "props" in only: props(); pistol(); p("props",time.time()-t0)
if "bld" in only:
    buildings(); b=B("SM_ShopRoom"); b.push((SX0,-600,0)); shopground(b); b.pop(); b.bake(); gate(); ground(); p("bld",time.time()-t0)

# ---------- shotgun blueprint
if "bp" in only:
    BP=R+"/Blueprints/BP_DecoyShotgun"
    if not E.does_asset_exist(BP): E.duplicate_asset(R+"/Blueprints/BP_DecoyPistol",BP)
    d=unreal.get_default_object(E.load_asset(BP).generated_class()); pd=unreal.get_default_object(E.load_asset(R+"/Blueprints/BP_DecoyPistol").generated_class())
    for k in ("magazine_size","spare_rounds","refire_rate","firing_recoil","damage","spread_half_angle","pellets_per_shot","full_auto","shot_noise_range","first_person_anim_instance_class","firing_montage","reload_time"):
        try: p("pistol",k,pd.get_editor_property(k))
        except Exception as x: p(k,str(x)[:120])
    def st(k,v):
        try: d.set_editor_property(k,v)
        except Exception as x: p("SET",k,str(x)[:200])
    for k,v in dict(magazine_size=6,spare_rounds=0,refire_rate=.95,firing_recoil=-1.2,damage=17.0,pellets_per_shot=8,spread_half_angle=3.4,full_auto=False,range=3500.0,display_name="Shotgun",mesh_name="SM_Shotgun",muzzle_offset_local=V3(0,77,7.2),eject_offset_local=V3(2.2,9,7),heavy=True,fire_sound="S_ShotgunShot",reload_sound="S_ShotgunReload").items(): st(k,v)
    a=unreal.load_class(None,"/Game/Variant_Shooter/Anims/ABP_FP_Weapon.ABP_FP_Weapon_C"); p("abp",a)
    if a: st("first_person_anim_instance_class",a)
    st("mesh_offset",unreal.Transform(location=V3(0,0,0),rotation=unreal.Rotator(0,0,0),scale=V3(.92,.92,.92)))
    pd.set_editor_property("mesh_name","SM_Pistol"); pd.set_editor_property("mesh_offset",unreal.Transform(location=V3(0,2,5.2),rotation=unreal.Rotator(0,0,0),scale=V3(1,1,1))); pd.set_editor_property("muzzle_offset_local",V3(0,14.2,3.8)); pd.set_editor_property("eject_offset_local",V3(1.4,4.4,5))
    for q in (BP,R+"/Blueprints/BP_DecoyPistol"): unreal.BlueprintEditorLibrary.compile_blueprint(E.load_asset(q)); E.save_asset(q,False)

# ---------- level
if "level" in only: exec(open(S+"/place.py").read()); p("level",time.time()-t0)
p("done",time.time()-t0)
