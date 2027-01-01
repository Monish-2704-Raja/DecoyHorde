# second update: rifle, ammunition, freight yard. All shapes are made here from code.
def stock(b,w,prof,n=14):
    for A,C in zip(prof,prof[1:]):
        for k in range(n):
            f=lambda s_,t:(s_[2]*math.cos(t),s_[0],s_[1]+s_[3]*math.sin(t)); a,c=2*math.pi*k/n,2*math.pi*(k+1)/n
            b.poly(w,[f(A,a),f(A,c),f(C,c),f(C,a)],uvs=[(A[0]/30,k/n),(A[0]/30,(k+1)/n),(C[0]/30,(k+1)/n),(C[0]/30,k/n)],nrms=[norm((math.cos(t),0,math.sin(t))) for t in (a,c,c,a)])
def rifle():
    """automatic rifle with a curved magazine, muzzle along +Y, hand grip at the origin"""
    b=B("SM_Rifle"); g="M_GunMetal"; w="M_GunWood"; k="M_Rubber"
    b.b2(g,(-1.55,-4,2.4),(1.55,21,6.6),b=.3); b.tube(g,[(0,-3.6,6.5),(0,20.5,6.5)],1.5,18)
    for i in range(6): b.tube(g,[(0,1+i*2.7,6.5),(0,1.7+i*2.7,6.5)],1.62,18)
    b.b2(k,(1.3,8,5.6),(1.56,15.5,7.3),b=0); b.b2("M_MetalIn",(1.32,8.4,5.8),(1.66,13.6,7.1),b=.08); b.tube("M_MetalIn",[(1.5,12.6,6.5),(4.1,12.9,6.7)],.42,10)
    b.b2(g,(1.5,1.5,3.4),(1.85,11.5,4.1),b=.1); b.b2(g,(1.5,.9,3.2),(2.0,2.3,4.4),b=.12)
    for y in (-2.5,4.5,18.5): b.tube(g,[(-1.68,y,3.6),(1.68,y,3.6)],.38,8)
    # rear sight
    b.b2(g,(-1.3,20.2,5.2),(1.3,26,8.5),b=.3); b.box(g,(0,22.6,9.0),(1.5,5.6,.35),b=.08,roll=7); b.b2(g,(-.8,19.9,9.0),(-.25,20.4,9.9),b=.05); b.b2(g,(.25,19.9,9.0),(.8,20.4,9.9),b=.05)
    # hand guards, gas tube, barrel
    b.tube(w,[(0,25.6,5.3),(0,26.2,5.3),(0,34,5.2),(0,42.6,5.1),(0,43.2,5.1)],2.25,18); b.tube(w,[(0,26,8.0),(0,26.4,8.0),(0,37.6,8.0),(0,38,8.0)],1.45,14)
    for s in (-1,1):
        for i in range(4): b.b2(k,(min(s*2.05,s*2.3),28.5+i*3.4,4.9),(max(s*2.05,s*2.3),30.5+i*3.4,5.7),b=0)
    b.b2(g,(-1.9,43,3.6),(1.9,44.2,8.9),b=.25); b.tube(g,[(0,38,8.0),(0,51.5,8.0)],.95,12); b.tube(g,[(0,20,5.9),(0,66,5.9)],.78,14)
    b.b2(g,(-.95,50,5.2),(.95,53.4,8.9),b=.25); b.b2(g,(-.8,60.5,5.0),(.8,62.8,8.0),b=.2); b.tube(g,[(0,61.6,8.0),(0,61.6,10.0)],.2,8)
    for s in (-1,1): b.box(g,(s*.75,61.6,9.3),(.28,1.1,2.4),b=.05,pitch=0)
    b.b2("M_SightDot",(-.1,61.35,9.7),(.1,61.4,10.0),b=0)
    b.tube(g,[(0,65.5,5.9),(0,71,5.9)],1.18,14); b.tube(k,[(0,70.9,5.9),(0,71.1,5.9)],.7,12)
    for i in range(3): b.b2(k,(-1.25,66.6+i*1.4,6.5),(1.25,67.2+i*1.4,7.3),b=0)
    b.tube(g,[(0,45,4.3),(0,65,4.5)],.3,8)
    # curved magazine with pressed ribs
    y,z,a=13.4,3.0,8.0
    for i in range(9):
        r=math.radians(a); L=2.35; c=(0,y+math.sin(r)*L/2,z-math.cos(r)*L/2); b.box(g,c,(2.15,6.4,L+.55),b=.22,roll=a,var=.03)
        for s in (-1,1): b.box(g,(s*1.08,c[1]-.9,c[2]),(.22,.8,L+.4),b=0,roll=a); b.box(g,(s*1.08,c[1]+1.1,c[2]),(.22,.8,L+.4),b=0,roll=a)
        y+=math.sin(r)*L; z-=math.cos(r)*L; a+=5.2
    b.box(g,(0,y,z),(2.5,6.9,.7),b=.15,roll=a)
    # trigger, guard, grip
    b.tube(g,[(0,8.8,2.4),(0,8.9,-.2),(0,8,-1.1),(0,3.4,-1.2),(0,2.2,-.3)],.36,8); b.tube(g,[(0,5.2,2.2),(0,4.5,.9),(0,4.9,-.3)],.33,8)
    for i in range(7): b.box(w,(0,.9-i*.62,1.3-i*1.5),(2.7-.05*i,4.1-.06*i,1.9),b=.5,roll=-22,var=.02)
    # stock
    b.b2(g,(-1.35,-6,3.0),(1.35,-3.6,6.4),b=.3); stock(b,w,[(-4.6,4.6,1.45,1.8),(-9,4.2,1.6,2.0),(-15,3.2,1.75,2.7),(-23,2.0,1.85,3.9),(-31,1.0,1.95,5.0)]); b.b2(k,(-2.0,-32,-4.3),(2.0,-30.6,6.2),b=.4)
    b.bake(False)
def ammo():
    b=B("SM_AmmoPistol"); b.b2("M_Card",(-11,-8,0),(11,8,9),b=.4); b.b2("M_MetalRed",(-11.1,-8.1,3),(11.1,8.1,6),b=0)
    for i in range(7):
        for j in range(4): b.lathe("M_Brass",(-8.4+i*2.8,-4.5+j*3,8),[(0,0),(1.05,0),(1.05,3.2),(.5,4.4),(0,4.6)],8)
    b.box("M_Card",(0,13,6),(22,11,.6),b=0,roll=-38); b.bake(False)
    b=B("SM_AmmoShells"); b.b2("M_Card",(-13,-9,0),(13,9,10),b=.4); b.b2("M_MetalGreen",(-13.1,-9.1,3),(13.1,9.1,7),b=0)
    for i in range(5):
        for j in range(3): b.lathe("M_Brass",(-9.6+i*4.8,-5+j*5,7),[(0,0),(2.1,0),(2.1,3.6)],10); b.lathe("M_ShellRed",(-9.6+i*4.8,-5+j*5,7),[(1.95,3.5),(1.95,8),(1.5,8.5),(0,8.3)],10)
    b.tube("M_ShellRed",[(17,-6,2),(22,-2,2)],2,10); b.tube("M_Brass",[(15.5,-7.2,2),(17,-6,2)],2.1,10); b.bake(False)
    b=B("SM_AmmoRifle"); b.b2("M_MetalGreen",(-15,-8,0),(15,8,18),b=.8); b.b2("M_MetalGreen",(-15.6,-8.6,16),(15.6,8.6,20),b=.8); b.tube("M_Metal",[(-7,0,20),(-7,0,24),(7,0,24),(7,0,20)],.7,6); b.b2("M_MetalYellow",(-8,-8.2,6),(8,-7.9,12),b=0); b.b2("M_Metal",(15,-3,8),(16.4,3,17),b=.3)
    for q in (0,1):
        y,z,a=-15-q*6,1.6+q*.4,0
        for i in range(7): r=math.radians(a); b.box("M_GunMetal",(-8+i*2.4,y+i*i*.14,z),(2.8,6.2,2.2),b=.2,yaw=a); a+=5
    b.bake(False)
    b=B("SM_Medkit"); b.b2("M_Plaster",(-16,-11,0),(16,11,13),b=1.4); b.b2("M_Metal",(-16.3,-11.3,6.2),(16.3,11.3,7),b=0); b.b2("M_MetalRed",(-2.4,-7.5,12.9),(2.4,7.5,13.3),b=0); b.b2("M_MetalRed",(-7.5,-2.4,12.9),(7.5,2.4,13.3),b=0)
    b.b2("M_MetalRed",(-2,-11.3,2.2),(2,-10.9,11),b=0); b.b2("M_MetalRed",(-4.4,-11.3,4.6),(4.4,-10.9,8.6),b=0); b.tube("M_Rubber",[(-5,-11,11),(-5,-14,12),(5,-14,12),(5,-11,11)],.7,6); b.bake(False)
def container(b,m,opened=False):
    X,Y,H=303,122,259; f=m
    for s in (-1,1):   # corrugated long sides, closed shells with an inside face
        n=38; pr=[]
        for i in range(n+1): x=-X+12+(2*X-24)*i/n; pr.append((x,0 if i%4 in(0,1) else 3.6))
        for (x0,d0),(x1,d1) in zip(pr,pr[1:]):
            y0,y1=s*(Y-d0),s*(Y-d1); nn=norm(((d1-d0)*1.0,s*(x1-x0),0)); b.poly(f,[(x0,y0,14),(x1,y1,14),(x1,y1,H-12),(x0,y0,H-12)],nrm=nn); b.poly(f,[(x0,y0-s*2,14),(x1,y1-s*2,14),(x1,y1-s*2,H-12),(x0,y0-s*2,H-12)],nrm=(-nn[0],-nn[1],0),col=.5)
        b.b2(f,(-X,min(s*Y,s*(Y-12)),0),(X,max(s*Y,s*(Y-12)),15),b=1); b.b2(f,(-X,min(s*Y,s*(Y-9)),H-13),(X,max(s*Y,s*(Y-9)),H),b=1)
    for x in (-1,1):
        for y in (-1,1): b.b2(f,(min(x*X,x*(X-14)),min(y*Y,y*(Y-12)),0),(max(x*X,x*(X-14)),max(y*Y,y*(Y-12)),H),b=1); b.b2("M_Metal",(min(x*(X+1),x*(X-17)),min(y*(Y+1),y*(Y-15)),-.5),(max(x*(X+1),x*(X-17)),max(y*(Y+1),y*(Y-15)),12),b=1); b.b2("M_Metal",(min(x*(X+1),x*(X-17)),min(y*(Y+1),y*(Y-15)),H-12),(max(x*(X+1),x*(X-17)),max(y*(Y+1),y*(Y-15)),H+.5),b=1)
        b.b2(f,(min(x*X,x*(X-10)),-Y+6,H-16),(max(x*X,x*(X-10)),Y-6,H-1),b=1)
    for i in range(20): x=-X+6+i*(2*X-12)/20; b.b2(f,(x,-Y+4,H-7),(x+(2*X-12)/20-5,Y-4,H-2.5),b=.8,var=.16)
    b.b2(f,(-X+4,-Y+4,H-9),(X-4,Y-4,H-6.5),b=0)
    b.b2("M_WoodDark",(-X+3,-Y+5,6),(X-3,Y-5,11),b=0)
    def doors(x,s,open_):
        for y in (-1,1):
            if open_: b.push((x,y*(Y-3),0),0); b.b2(f,(min(0,-s*112),min(y*5,y*10),14),(max(0,-s*112),max(y*5,y*10),H-14),b=1); [b.tube("M_Metal",[(-s*q,y*12,16),(-s*q,y*12,H-16)],1.8,6) for q in (35,80)]; b.pop()
            else:
                b.b2(f,(min(x,x-s*6),min(y*2,y*(Y-12)),14),(max(x,x-s*6),max(y*2,y*(Y-12)),H-14),b=1)
                for q in (28,82): b.tube("M_Metal",[(x+s*3,y*q,10),(x+s*3,y*q,H-10)],1.9,7); b.b2("M_Metal",(min(x+s*2,x+s*6),y*q-9,104),(max(x+s*2,x+s*6),y*q+9,109),b=.4)
    if opened: doors(X,1,True); doors(-X,-1,True)
    else:
        doors(X,1,False); n=16
        for i in range(n): y=-Y+13+i*(2*Y-26)/n; b.b2(f,(-X+(0 if i%2 else 3),y,13),(-X+6,y+(2*Y-26)/n,H-13),b=.6)
def yard():
    for n,m in (("Red","M_MetalRed"),("Blue","M_CarBlue"),("Green","M_MetalGreen"),("Rust","M_Rust")): b=B("SM_Container"+n); container(b,m); b.bake()
    b=B("SM_ContainerOpen"); container(b,"M_Rust",True); b.bake()
    b=B("SM_YardWall")   # 400 long, facing both ways
    b.b2("M_Concrete",(-196,-9,0),(196,9,292),b=2)
    for z in (70,150,230): b.b2("M_Concrete",(-190,-12,z),(190,12,z+10),b=2)
    b.b2("M_Concrete",(-204,-17,0),(-186,17,312),b=3); b.b2("M_Concrete",(186,-17,0),(204,17,312),b=3); b.b2("M_Trim",(-200,-15,290),(200,15,300),b=2)
    b.tube("M_Metal",[(-199+i*400/110,13*math.cos(i*.9),328+13*math.sin(i*.9)) for i in range(111)],.55,4,caps=False)
    for x in (-198,0,198): b.tube("M_Metal",[(x,0,300),(x,0,346)],1.5,6)
    b.bake()
    b=B("SM_YardGround")
    for i in range(33):
        for j in range(14):
            x,y=-500+i*200,-1400+j*200
            b.poly("M_Asphalt",[(x,y,0),(x+200,y,0),(x+200,y+200,0),(x,y+200,0)],nrm=(0,0,1),col=b.rnd.uniform(.85,1.1))
    for y in (-60,60): 
        for x in range(0,4800,300): b.poly("M_RoadPaint",[(x,y-5,.5),(x+170,y-5,.5),(x+170,y+5,.5),(x,y+5,.5)],nrm=(0,0,1))
    for y in (1080,1224): b.b2("M_Rust",(-280,y-4,-4),(4980,y+4,3),b=.6)
    for i in range(52): b.b2("M_WoodDark",(-270+i*101,1040,-9),(-246+i*101,1264,1),b=.6)
    for i in range(10): x=4560+i*36; b.poly("M_RoadPaint",[(x,-200,.6),(x+15,-200,.6),(x+15,200,.6),(x,200,.6)],nrm=(0,0,1))
    b.bake()
    b=B("SM_GateFrame")   # opening 420 wide and 320 high, across Y
    for s in (-1,1):
        b.b2("M_Concrete",(-34,min(s*212,s*262),0),(34,max(s*212,s*262),720),b=3); b.b2("M_Metal",(-16,min(s*206,s*214),0),(16,max(s*206,s*214),700),b=1)
        for z in range(0,300,50): b.box("M_MetalYellow",(-34.6,s*237,z+25),(1,50,20),b=0,roll=s*28)
        b.tube("M_Metal",[(-40,s*246,300),(-40,s*246,420)],3,8); b.lathe("M_Bulb",(-44,s*237,330),[(0,-8),(8,-6),(10,0),(6,8),(0,10)],10)
    b.b2("M_MetalIn",(-30,-214,322),(-22,214,720),b=1); b.b2("M_MetalIn",(22,-214,322),(30,214,720),b=1); b.b2("M_Metal",(-40,-262,706),(40,262,730),b=3); b.b2("M_Metal",(-38,-214,318),(-20,214,334),b=2); b.b2("M_Metal",(20,-214,318),(38,214,334),b=2)
    for i in range(14): y=-204+i*30; b.b2("M_MetalIn",(-32.5,y,336),(-30,y+14,704),b=.8)
    b.push((-44,0,0),90); signboard(b,-150,150,500,560,6,5,False); b.pop(); b.bake()
    b=B("SM_RollGate"); n=20
    for i in range(n): z=3+i*15.9; b.b2("M_MetalIn" if i%7 else "M_MetalYellow",(-4 if i%2 else -7,-209,z),(4 if i%2 else 7,209,z+15.4),b=1.6,var=.14)
    b.b2("M_Metal",(-9,-210,0),(9,210,9),b=2)
    b.bake()
    b=B("SM_Generator")
    for y in (-42,42): b.b2("M_Metal",(-125,y-7,0),(125,y+7,14),b=1.5)
    b.b2("M_MetalYellow",(-112,-50,14),(112,50,140),b=4); b.b2("M_Metal",(-116,-54,136),(116,54,146),b=3)
    for i in range(11): b.box("M_Rubber",(40,-51,42+i*8),(96,3,3),b=.6,roll=20); b.box("M_Rubber",(40,51,42+i*8),(96,3,3),b=.6,roll=-20)
    b.b2("M_Metal",(-96,-57,58),(-34,-49,126),b=1.5); b.b2("M_Rubber",(-90,-58.5,92),(-40,-56.5,120),b=.5); b.lathe("M_Bulb",(-82,-58,80),[(0,-3),(3,0),(0,3)],8); b.tube("M_MetalRed",[(-62,-57,76),(-62,-64,76)],6,14); b.tube("M_Metal",[(-44,-57,76),(-44,-62,70)],1.6,6)
    b.tube("M_Rust",[(70,0,146),(70,0,190)],6,12); b.tube("M_Rust",[(70,0,150),(70,0,168)],11,14); b.lathe("M_Metal",(-60,20,146),[(12,0),(12,5),(0,6)],12)
    b.tube("M_Rubber",[(-112,20,40),(-135,26,12),(-165,20,3),(-230,40,3)],3.4,8); pass
    b.tube("M_Metal",[(0,-52,146),(0,-60,158),(0,-75,160)],2,7); b.lathe("M_Bulb",(0,-75,160),[(7,0),(7,8),(4,13),(0,14)],12); b.bake()
    b=B("SM_Crate"); b.b2("M_Wood",(-52,-52,3),(52,52,103),b=1)
    for a in (-1,1):
        for c in (-1,1):
            b.b2("M_WoodDark",(a*50-5,c*50-5,0),(a*50+5,c*50+5,106),b=1); b.b2("M_WoodDark",(-50,a*52-3,c*46+53-6),(50,a*52+3,c*46+53+6),b=.8); b.b2("M_WoodDark",(a*52-3,-50,c*46+53-6),(a*52+3,50,c*46+53+6),b=.8)
        b.box("M_WoodDark",(0,a*53,53),(118,4,10),b=.6,pitch=40); b.box("M_WoodDark",(a*53,0,53),(4,118,10),b=.6,roll=40)
    b.bake()
    b=B("SM_LightMast"); b.lathe("M_Concrete",(0,0,0),[(34,0),(34,34),(26,42),(0,42)],10); b.tube("M_Metal",[(0,0,40),(0,0,640)],8,10); b.b2("M_Metal",(-70,-5,632),(70,5,644),b=1.5)
    for x in (-46,0,46): b.box("M_Metal",(x,8,652),(34,16,26),b=2,roll=-30); b.box("M_Bulb",(x,17,647),(28,1.5,20),b=0,roll=-30)
    for z in range(80,620,40): b.tube("M_Metal",[(-12,0,z),(12,0,z)],1.1,5)
    b.bake()
    b=B("SM_BarrelRed"); b.lathe("M_MetalRed",(0,0,0),[(0,0),(28,0),(29,2),(28.5,28),(30,30),(28.5,32),(28.5,58),(30,60),(28.5,62),(28.5,87),(29.5,89),(27,89),(27,86),(0,86)],20); b.lathe("M_MetalYellow",(0,0,38),[(28.9,0),(28.9,14)],20); b.lathe("M_Metal",(12,8,86),[(4,0),(4,2),(0,2.5)],8); b.bake()
    b=B("SM_BarrelOpen"); b.lathe("M_Rust",(0,0,0),[(0,0),(28,0),(29,2),(28.5,28),(30,30),(28.5,32),(28.5,58),(30,60),(28.5,62),(28.5,80),(29.5,82),(27,82),(26,79),(26,58)],20); b.lathe("M_Bag",(0,0,56),[(26.5,0),(12,5),(0,7)],14)
    for i in range(4): b.box("M_WoodDark",(6*math.cos(i*1.7),6*math.sin(i*1.7),68),(5,5,40),b=.5,roll=18*math.cos(i*2.2),pitch=20*math.sin(i*1.3))
    b.bake()
    b=B("SM_Shed")   # 900 x 620 roof on posts, origin in the middle of the floor
    for x in (-430,0,430):
        for y in (-290,290) if x else (-290,): b.b2("M_Metal",(x-9,y-9,0),(x+9,y+9,372 if y>0 else 330),b=1.5); b.b2("M_Concrete",(x-20,y-20,0),(x+20,y+20,24),b=2)
        b.box("M_Metal",(x,0,356),(12,612,16),b=1,roll=4)
    for i in range(46): x=-460+i*20; b.box("M_MetalIn" if (i*7)%11 else "M_Rust",(x+10,0,370+(2 if i%2 else 0)),(20.5,660,2.5),b=0,roll=4)
    b.b2("M_MetalIn",(-440,-300,20),(440,-294,330),b=1)
    for i in range(44): b.b2("M_MetalIn",(-438+i*20,-294,20),(-428+i*20,-291,328),b=.8)
    b.b2("M_Concrete",(-450,-310,-6),(450,310,2),b=.6); b.bake()
