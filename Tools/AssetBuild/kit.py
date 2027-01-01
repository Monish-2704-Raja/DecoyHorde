# Decoy: street geometry kit. All meshes are generated here from code.
import math, random
from dh import *
E=unreal.EditorAssetLibrary
NA=unreal.GeometryScript_NewAssetUtils; ME=unreal.GeometryScript_MeshEdits
R="/Game/Decoy"; MESH=R+"/Meshes"
V3=unreal.Vector; V2=unreal.Vector2D; LC=unreal.LinearColor; IV=unreal.IntVector
def rotm(yaw=0,pitch=0,roll=0):
    cy,sy=math.cos(math.radians(yaw)),math.sin(math.radians(yaw)); cp,sp=math.cos(math.radians(pitch)),math.sin(math.radians(pitch)); cr,sr=math.cos(math.radians(roll)),math.sin(math.radians(roll))
    # roll about X, then pitch about Y, then yaw about Z (right-handed maths on UE axes)
    A=((1,0,0),(0,cr,-sr),(0,sr,cr)); B=((cp,0,sp),(0,1,0),(-sp,0,cp)); C=((cy,-sy,0),(sy,cy,0),(0,0,1))
    mul=lambda P,Q:tuple(tuple(sum(P[i][k]*Q[k][j] for k in range(3)) for j in range(3)) for i in range(3))
    return mul(C,mul(B,A))
def ap(m,v): return tuple(m[i][0]*v[0]+m[i][1]*v[1]+m[i][2]*v[2] for i in range(3))
add=lambda a,b:(a[0]+b[0],a[1]+b[1],a[2]+b[2]); sub=lambda a,b:(a[0]-b[0],a[1]-b[1],a[2]-b[2]); mulS=lambda a,s:(a[0]*s,a[1]*s,a[2]*s)
cross=lambda a,b:(a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0])
def norm(a): l=math.sqrt(a[0]**2+a[1]**2+a[2]**2) or 1; return (a[0]/l,a[1]/l,a[2]/l)
class B:
    def __init__(s,name): s.name=name; s.m={}; s.st=[(rotm(),(0,0,0))]; s.rnd=random.Random(name); s.tint=1.0
    def push(s,pos=(0,0,0),yaw=0,pitch=0,roll=0):
        M,T=s.st[-1]; N=rotm(yaw,pitch,roll)
        s.st.append((tuple(tuple(sum(M[i][k]*N[k][j] for k in range(3)) for j in range(3)) for i in range(3)),add(ap(M,pos),T)))
    def pop(s): s.st.pop()
    def buf(s,mat): return s.m.setdefault(mat,([],[],[],[],[]))
    def poly(s,mat,pts,uvs=None,nrm=None,col=None,nrms=None):
        """flat polygon; the normal decides which side is seen"""
        M,T=s.st[-1]; v,n,u,c,t=s.buf(mat)
        if nrm is None and nrms is None: nrm=norm(cross(sub(pts[1],pts[0]),sub(pts[2],pts[0])))
        k=len(v); q=s.tint if col is None else col; q=q if isinstance(q,tuple) else (q,q,q)
        face=nrm or nrms[0]; a=(abs(face[0]),abs(face[1]),abs(face[2])); ax=a.index(max(a))
        for i,pt in enumerate(pts):
            w=add(ap(M,pt),T); v.append(V3(*w)); nn=nrms[i] if nrms else nrm; n.append(V3(*ap(M,nn)))
            if uvs: u.append(V2(*uvs[i]))
            else: u.append(V2(*((pt[1]/200,-pt[2]/200) if ax==0 else (pt[0]/200,-pt[2]/200) if ax==1 else (pt[0]/200,pt[1]/200))))
            c.append(LC(q[0],q[1],q[2],1))
        g=cross(sub(pts[1],pts[0]),sub(pts[2],pts[0])); flip=(g[0]*face[0]+g[1]*face[1]+g[2]*face[2])>0
        for i in range(1,len(pts)-1): t.append(IV(k,k+i+1,k+i) if flip else IV(k,k+i,k+i+1))
    def box(s,mat,c,size,b=1.0,yaw=0,pitch=0,roll=0,col=None,var=.12):
        """box by centre and size, with chamfered edges"""
        if col is None: q=s.tint*s.rnd.uniform(1-var,1+var*.5); col=q
        h=(size[0]/2,size[1]/2,size[2]/2)
        if min(h)<b*2.2: b=0
        s.push(c,yaw,pitch,roll)
        for ax in range(3):
            i,j=(ax+1)%3,(ax+2)%3
            for sg in (1,-1):
                pts=[]
                for (p,q_) in ((-1,-1),(1,-1),(1,1),(-1,1)):
                    v=[0,0,0]; v[ax]=sg*h[ax]; v[i]=p*(h[i]-b); v[j]=q_*(h[j]-b); pts.append(tuple(v))
                n=[0,0,0]; n[ax]=sg; s.poly(mat,pts,nrm=tuple(n),col=col)
            if b:
                for p in (1,-1):
                    for q_ in (1,-1):
                        x=lambda e,i_,j_:tuple({ax:e*(h[ax]-b),i:p*i_,j:q_*j_}[k] for k in range(3))
                        n=[0,0,0]; n[i]=p*.7071; n[j]=q_*.7071
                        s.poly(mat,[x(-1,h[i],h[j]-b),x(1,h[i],h[j]-b),x(1,h[i]-b,h[j]),x(-1,h[i]-b,h[j])],nrm=tuple(n),col=col)
        s.pop()
    def b2(s,mat,lo,hi,**k): s.box(mat,tuple((lo[i]+hi[i])/2 for i in range(3)),tuple(hi[i]-lo[i] for i in range(3)),**k)
    def tube(s,mat,pts,r,seg=8,caps=True,col=None,r2=None):
        """smooth tube through points"""
        col=s.tint if col is None else col; rings=[]; L=0
        for i,pt in enumerate(pts):
            d=norm(sub(pts[min(i+1,len(pts)-1)],pts[max(i-1,0)])); up=(0,0,1) if abs(d[2])<.9 else (1,0,0); x=norm(cross(up,d)); y=cross(d,x)
            if i: l=sub(pts[i],pts[i-1]); L+=math.sqrt(sum(q*q for q in l))
            rr=r if r2 is None else r+(r2-r)*i/(len(pts)-1)
            rings.append([(add(pt,add(mulS(x,rr*math.cos(a)),mulS(y,rr*math.sin(a)))),add(mulS(x,math.cos(a)),mulS(y,math.sin(a))),(2*k/seg*max(1,round(rr*3.14/100)),L/200)) for k,a in ((k,2*math.pi*k/seg) for k in range(seg+1))])
        for A,C in zip(rings,rings[1:]):
            for k in range(seg):
                q=(A[k],A[k+1],C[k+1],C[k]); s.poly(mat,[z[0] for z in q],uvs=[z[2] for z in q],nrms=[z[1] for z in q],col=col)
        if caps:
            for rg,sg in ((rings[0],-1),(rings[-1],1)):
                i=0 if sg<0 else len(pts)-1; d=norm(sub(pts[min(i+1,len(pts)-1)],pts[max(i-1,0)])); s.poly(mat,[z[0] for z in rg[:-1]],nrm=mulS(d,sg),col=col)
    def lathe(s,mat,c,prof,seg=12,col=None):
        """profile of (radius, z) turned around Z"""
        col=s.tint if col is None else col
        for (r0,z0),(r1,z1) in zip(prof,prof[1:]):
            dr,dz=r1-r0,z1-z0; l=math.hypot(dr,dz) or 1; nr,nz=dz/l,-dr/l
            for k in range(seg):
                a,b=2*math.pi*k/seg,2*math.pi*(k+1)/seg; P=lambda r,z,t:(c[0]+r*math.cos(t),c[1]+r*math.sin(t),c[2]+z); N=lambda t:(nr*math.cos(t),nr*math.sin(t),nz)
                pts=[P(r0,z0,a),P(r0,z0,b),P(r1,z1,b),P(r1,z1,a)]; ns=[N(a),N(b),N(b),N(a)]; us=[(k/seg*max(r0,r1)/32,-z0/200),((k+1)/seg*max(r0,r1)/32,-z0/200),((k+1)/seg*max(r0,r1)/32,-z1/200),(k/seg*max(r0,r1)/32,-z1/200)]
                if r0<.01: pts,ns,us=pts[1:],ns[1:],us[1:]
                elif r1<.01: pts,ns,us=pts[:3],ns[:3],us[:3]
                s.poly(mat,pts,uvs=us,nrms=ns,col=col)
    def blob(s,mat,c,r,seed=0,rough=.18,seg=22,col=None):
        """a lumpy, creased ball that sags on the ground, for bags and rubble"""
        rn=random.Random(seed); ph=[(rn.uniform(0,6.3),rn.randint(2,5),rn.randint(1,4)) for _ in range(4)]; cr=[(rn.uniform(0,6.3),rn.randint(6,11),rn.uniform(-3,3)) for _ in range(3)]; col=s.tint if col is None else col; h=seg//2+1
        def P(i,j):
            j%=seg; t,f=math.pi*i/h,2*math.pi*j/seg; k=1+rough*(sum(math.sin(a+f*m)*math.sin(t*n_) for a,m,n_ in ph)/1.6+math.sin(t)*sum(-abs(math.sin(a+f*m*.5+t*q)) for a,m,q in cr)*.28)
            z=r[2]*k*math.cos(t); z=z if z>-r[2]*.62 else -r[2]*.62
            return (c[0]+r[0]*k*math.sin(t)*math.cos(f),c[1]+r[1]*k*math.sin(t)*math.sin(f),c[2]+z)
        def NN(i,j):
            if i in (0,h): return (0,0,1 if i==0 else -1)
            a_,b_=sub(P(i+1,j),P(i-1,j)),sub(P(i,j+1),P(i,j-1)); n=norm(cross(a_,b_)); q=sub(P(i,j),c); return n if sum(x*y for x,y in zip(n,q))>0 else mulS(n,-1)
        for i in range(h):
            for j in range(seg):
                ix=[(i,j),(i+1,j),(i+1,j+1),(i,j+1)]
                if i==0: ix=ix[:3]
                elif i==h-1: ix=[ix[0],ix[1],ix[3]]
                s.poly(mat,[P(*q) for q in ix],uvs=[(q[1]/seg*2.5,q[0]/h*1.2) for q in ix],nrms=[NN(*q) for q in ix],col=col)
    def quad(s,mat,pts,uvs,col=1.0,nrm=None): s.poly(mat,pts,uvs=uvs,col=col,nrm=nrm)
    def bake(s,collide=True,nanite=False):
        dm=unreal.DynamicMesh(); mats=[]; tris=0
        for i,(mat,(v,n,u,c,t)) in enumerate(s.m.items()):
            b=unreal.GeometryScriptSimpleMeshBuffers(); b.set_editor_property("vertices",v); b.set_editor_property("normals",n); b.set_editor_property("uv0",u); b.set_editor_property("vertex_colors",c); b.set_editor_property("triangles",t)
            ME.append_buffers_to_mesh(dm,b,i); mats.append(mat); tris+=len(t)
        path=f"{MESH}/{s.name}"
        if E.does_asset_exist(path): E.delete_asset(path)
        o=unreal.GeometryScriptCreateNewStaticMeshAssetOptions(); o.enable_recompute_normals=False; o.enable_recompute_tangents=True; o.enable_collision=collide; o.collision_mode=unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE; o.enable_nanite=nanite
        r=NA.create_new_static_mesh_asset_from_mesh(dm,path,o); sm=r[0] if isinstance(r,tuple) else r
        if not sm: p("BAKE FAIL",s.name); return None
        sl=[]
        for mat in mats:
            a=E.load_asset(f"{R}/Materials/{mat}"); 
            if not a: p("no material",mat)
            x=unreal.StaticMaterial(); x.set_editor_property("material_interface",a); x.set_editor_property("material_slot_name",mat); sl.append(x)
        sm.set_editor_property("static_materials",sl); E.save_loaded_asset(sm,False); p(s.name,tris); return sm

# ---------- facade parts. Local space: x along the wall, +y out of the wall, z up
SIGN=lambda i:((0,i*192/2048),(1,(i+1)*192/2048))
def signboard(b,x0,x1,z0,z1,y,i,glow=True,backmat="M_Metal"):
    b.b2(backmat,(x0-4,y-9,z0-4),(x1+4,y,z1+4),b=1.5)
    (u0,v0),(u1,v1)=SIGN(i); b.quad("M_SignGlow" if glow else "M_Sign",[(x0,y+.4,z1),(x1,y+.4,z1),(x1,y+.4,z0),(x0,y+.4,z0)],[(u0,v0),(u1,v0),(u1,v1),(u0,v1)],nrm=(0,1,0))
def poster(b,x,z,i,y=.6,w=45,tilt=0):
    u0=i*.25; h=w*1.75; b.push((x,y,z),0,tilt); b.quad("M_Sign",[(-w/2,0,h/2),(w/2,0,h/2),(w/2,0,-h/2),(-w/2,0,-h/2)],[(u0,.5625),(u0+.25,.5625),(u0+.25,1),(u0,1)],nrm=(0,1,0)); b.pop()
def wall(b,mat,x0,x1,z0,z1,holes,y=0,depth=20,reveal=None):
    xs=sorted({x0,x1,*[q for h in holes for q in h[:2]]}); zs=sorted({z0,z1,*[q for h in holes for q in h[2:4]]})
    for a,c in zip(xs,xs[1:]):
        for d,e in zip(zs,zs[1:]):
            m=((a+c)/2,(d+e)/2)
            if any(h[0]<m[0]<h[1] and h[2]<m[1]<h[3] for h in holes): continue
            b.poly(mat,[(a,y,d),(c,y,d),(c,y,e),(a,y,e)],nrm=(0,1,0))
    rv=reveal or mat
    for h in holes:
        a,c,d,e=h[:4]; k=y-depth
        b.poly(rv,[(a,y,d),(a,k,d),(a,k,e),(a,y,e)],nrm=(1,0,0)); b.poly(rv,[(c,y,d),(c,k,d),(c,k,e),(c,y,e)],nrm=(-1,0,0))
        b.poly(rv,[(a,y,e),(c,y,e),(c,k,e),(a,k,e)],nrm=(0,0,-1)); b.poly(rv,[(a,y,d),(c,y,d),(c,k,d),(a,k,d)],nrm=(0,0,1))
GUV=[(0,0),(1,0),(1,1),(0,1)]
def window(b,x0,x1,z0,z1,kind,trim="M_Trim",frame="M_WoodDark",y=0,sill=True):
    k=y-16; w,h=x1-x0,z1-z0; cx=(x0+x1)/2
    if kind!="open": b.quad({"warm":"M_WindowWarm","cold":"M_WindowCold","red":"M_WindowRed"}.get(kind,"M_Window"),[(x0,k,z1),(x1,k,z1),(x1,k,z0),(x0,k,z0)],GUV,nrm=(0,1,0))
    f=5
    for a,c in ((x0,x0+f),(x1-f,x1),(cx-2.5,cx+2.5)): b.b2(frame,(a,k-1,z0),(c,k+5,z1),b=.8)
    for a,c in ((z0,z0+f+2),(z1-f,z1),(z0+h*.56,z0+h*.56+4)): b.b2(frame,(x0+f,k-1,a),(x1-f,k+6,c),b=.8)
    if sill:
        b.b2(trim,(x0-10,y-12,z0-9),(x1+10,y+13,z0),b=2); b.b2(trim,(x0-12,y-2,z1),(x1+12,y+6,z1+17),b=2); b.b2(trim,(cx-9,y-2,z1-2),(cx+9,y+10,z1+22),b=2)
        for a in (x0-11,x1): b.b2(trim,(a,y-2,z0),(a+11,y+4,z1),b=1.5)
    if kind=="boards":
        for i in range(b.rnd.randint(3,5)):
            z=z0+h*(.14+.2*i)+b.rnd.uniform(-5,5)
            if z<z1-8: b.box("M_Wood",(cx,y+5+i%2*2.5,z),(w+26,2.6,b.rnd.uniform(14,20)),b=.6,pitch=b.rnd.uniform(-9,9),var=.35)
    if kind=="shutters":
        for sgn,a in ((-1,x0-12),(1,x1+12)):
            X=a+sgn*(w*.25); b.box("M_MetalGreen",(X,y+6,(z0+z1)/2),(w*.5,4,h),b=1)
            for i in range(int(h/9)): b.box("M_MetalGreen",(X,y+8.5,z0+6+i*9),(w*.42,3,6),b=0,roll=28)
def balcony(b,cx,z,w,trim="M_Trim"):
    b.b2(trim,(cx-w/2,0,z-14),(cx+w/2,95,z),b=2.5)
    for s in (-1,1): b.b2(trim,(cx+s*w*.36-7,0,z-46),(cx+s*w*.36+7,55,z-14),b=3); 
    rail=[(cx-w/2+4,2),(cx-w/2+4,90),(cx+w/2-4,90),(cx+w/2-4,2)]
    for (x0,y0),(x1,y1) in zip(rail,rail[1:]):
        b.tube("M_Rust",[(x0,y0,z+98),(x1,y1,z+98)],2.6,6); b.tube("M_Rust",[(x0,y0,z+10),(x1,y1,z+10)],1.6,5)
        n=int(math.hypot(x1-x0,y1-y0)/13)
        for i in range(n+1):
            t=i/n; b.tube("M_Metal",[(x0+(x1-x0)*t,y0+(y1-y0)*t,z),(x0+(x1-x0)*t,y0+(y1-y0)*t,z+97)],.9,4,caps=False)
def pipe(b,x,z0,z1,r=6,mat="M_Rust",y=10):
    b.tube(mat,[(x,y+14,z0+4),(x,y+2,z0+18),(x,y,z0+34),(x,y,z1)],r,8)
    z=z0+60
    while z<z1: b.lathe(mat,(x,y,z),[(r,0),(r+2,1),(r+2,7),(r,8)],8); b.b2("M_Metal",(x-3,0,z+1),(x+3,y,z+6),b=0); z+=150
def aircon(b,x,z):
    b.b2("M_Plastic",(x-42,14,z),(x+42,52,z+58),b=2); 
    for r in (21,15,9): b.push((x-12,52.6,z+29),0,0,-90); b.lathe("M_Metal",(0,0,0),[(r,0),(r,1.2),(r-1.6,1.2),(r-1.6,0)],16); b.pop()
    b.quad("M_Rubber",[(x-36,52.3,z+54),(x+12,52.3,z+54),(x+12,52.3,z+5),(x-36,52.3,z+5)],GUV,nrm=(0,1,0))
    for s in (-32,32): b.b2("M_Rust",(x+s-2,0,z-4),(x+s+2,50,z),b=0); 
    b.tube("M_Rubber",[(x+38,40,z+10),(x+46,22,z-20),(x+46,3,z-60),(x+46,3,z-190)],1.8,5)
def cornice(b,x0,x1,z,mat="M_Trim",big=1.0):
    for d,h0,h1 in ((10,0,10),(18,10,20),(28,20,34)): b.b2(mat,(x0,-4,z+h0*big),(x1,d*big,z+h1*big),b=2,var=.05)
    n=int((x1-x0)/42)
    for i in range(n): x=x0+(i+.5)*(x1-x0)/n; b.b2(mat,(x-7,0,z-12),(x+7,20*big,z+10*big),b=2)
def shutter(b,x0,x1,z0,z1,y=-12,mat="M_MetalRed"):
    z=z0
    while z<z1-9: b.b2(mat,(x0,y-3,z),(x1,y+b.rnd.uniform(1.8,2.6),z+8.4),b=1.6,var=.08); z+=9
    b.b2("M_Metal",(x0-4,y-6,z1-32),(x1+4,8,z1),b=2); b.b2("M_Metal",(x0,y-2,z0),(x1,y+5,z0+9),b=1.5)
    for x in (x0,x1-8): b.b2("M_Metal",(x,y-4,z0),(x+8,y+7,z1-30),b=1)
def door(b,x0,x1,z0,z1,y=-14,mat="M_WoodDark",lit="warm"):
    zt=z1-46; b.b2(mat,(x0+6,y-5,z0),(x1-6,y,zt-6),b=1)
    w=(x1-x0-12)/2
    for i in (0,1):
        for a,c in ((.06,.34),(.4,.68),(.74,.95)):
            X=x0+6+i*w; H=zt-6-z0; b.b2(mat,(X+9,y-1,z0+H*a),(X+w-9,y+2.5,z0+H*c),b=2)
    for a in (x0,x1-6): b.b2("M_Trim",(a,y-5,z0),(a+6,y+8,z1),b=1)
    b.b2("M_Trim",(x0+6,y-5,zt-6),(x1-6,y+8,zt),b=1)
    b.quad({"warm":"M_WindowWarm","dark":"M_Window"}[lit],[(x0+6,y,z1),(x1-6,y,z1),(x1-6,y,zt),(x0+6,y,zt)],GUV,nrm=(0,1,0))
    b.tube("M_Brass",[(x1-24,y+3,z0+105),(x1-24,y+8,z0+105),(x1-36,y+8,z0+105)],1.5,6)
    b.b2("M_Concrete",(x0-10,-4,z0-20),(x1+10,38,z0),b=2)
def shopfront(b,x0,x1,z0,z1,sign=None,glow=True,mat="M_WoodDark",lit="dark",awn=None):
    """window bay with stall riser, fascia and optional awning"""
    zf=z1-52; b.b2(mat,(x0,-14,z0),(x1,4,z0+48),b=1.5)
    n=max(1,int((x1-x0)/115)); w=(x1-x0)/n
    for i in range(n): b.b2(mat,(x0+i*w+12,3,z0+9),(x0+(i+1)*w-12,6.5,z0+40),b=2)
    for i in range(n): b.quad({"dark":"M_Window","warm":"M_WindowWarm","cold":"M_WindowCold"}[lit],[(x0+i*w,-10,zf),(x0+(i+1)*w,-10,zf),(x0+(i+1)*w,-10,z0+48),(x0+i*w,-10,z0+48)],GUV,nrm=(0,1,0))
    for i in range(n+1): x=x0+i*w; b.b2(mat,(x-4,-13,z0+48),(x+4,2,zf),b=1)
    b.b2(mat,(x0,-13,zf-34),(x1,0,zf-29),b=1); b.b2(mat,(x0-6,-14,zf),(x1+6,12,z1),b=2); b.b2(mat,(x0-10,-6,z1),(x1+10,20,z1+7),b=2)
    if sign is not None: signboard(b,x0+14,x1-14,zf+6,z1-6,14,sign,glow)
    if awn:
        k=12; 
        for i in range(k):
            a,c=x0+(x1-x0)*i/k,x0+(x1-x0)*(i+1)/k; q=(1,1,1) if i%2 else (.22,.2,.19)
            b.poly(awn,[(a,10,zf+2),(c,10,zf+2),(c,105,zf-48),(a,105,zf-48)],nrm=norm((0,.47,.88)),col=q); b.poly(awn,[(a,10,zf+1),(c,10,zf+1),(c,105,zf-49),(a,105,zf-49)],nrm=norm((0,-.47,-.88)),col=mulS(q,.6))
            b.poly(awn,[(a,105,zf-48),(c,105,zf-48),(c,106,zf-64-4*(i%2)),(a,106,zf-64-4*(i%2))],nrm=(0,1,0),col=q)
        for x in (x0+4,x1-4): b.tube("M_Metal",[(x,8,zf-70),(x,103,zf-50)],1.5,5)
def facade(b,w,floors,wallm,ground,upper="",trim="M_Trim",gh=380,fh=320,bays=None,seed=0,extras=True,gmat=None,holes0=()):
    """ground: list of (kind, width share, options)"""
    rn=random.Random(seed); H=gh+fh*floors; bays=bays or max(2,int(w/260)); bw=w/bays
    # ground floor
    tot=sum(g[1] for g in ground); x=0; gholes=[]; parts=[]
    for kind,share,*opt in ground:
        W=w*share/tot; a,c=x+22,x+W-22; o=opt[0] if opt else {}
        if kind=="door": m=(a+c)/2; a,c=m-62,m+62; z=(18,300)
        elif kind=="shop": z=(8,330)
        elif kind=="shutter": z=(6,300)
        elif kind=="win": m=(a+c)/2; hw=min(62,(c-a)/2); a,c=m-hw,m+hw; z=(110,290)
        elif kind=="open": a,c=x+o.get("a",22),x+o.get("c",W-22); z=(0,o.get("h",250))
        else: z=None
        if z: gholes.append((a,c,z[0],z[1])); parts.append((kind,a,c,z[0],z[1],o))
        x+=W
    wall(b,gmat or wallm,0,w,0,gh,gholes)
    for kind,a,c,z0,z1,o in parts:
        if kind=="door": door(b,a,c,z0,z1,lit=o.get("lit","warm"),mat=o.get("mat","M_WoodDark"))
        elif kind=="shop": shopfront(b,a,c,z0,z1,o.get("sign"),o.get("glow",True),o.get("mat","M_WoodDark"),o.get("lit","dark"),o.get("awn"))
        elif kind=="shutter": shutter(b,a,c,z0,z1,mat=o.get("mat","M_MetalRed"))
        elif kind=="win":
            window(b,a,c,z0,z1,o.get("k","dark"),trim)
            for i in range(int((c-a)/16)): b.tube("M_Rust",[(a+8+i*16,3,z0-4),(a+8+i*16,3,z1+4)],1.2,5,caps=False)
            for zz in (z0+20,z1-20): b.b2("M_Rust",(a-4,1,zz),(c+4,5,zz+4),b=0)
    b.b2("M_Concrete",(0,-3,0),(w,5,34),b=2) if not any(g[0]=="open" for g in ground) else None
    cornice(b,0,w,gh-6,trim,.75)
    # upper floors
    i=0
    for f in range(floors):
        z=gh+f*fh; hs=[]
        for k in range(bays): cx=(k+.5)*bw; hs.append((cx-54,cx+54,z+92,z+262))
        wall(b,wallm,0,w,z,z+fh,hs)
        for k,h in enumerate(hs):
            ch=upper[i%len(upper)] if upper else "d"; i+=1
            kind={"d":"dark","w":"warm","c":"cold","b":"boards","s":"shutters","r":"red","B":"dark","W":"warm","a":"dark"}[ch]
            window(b,*h,kind,trim)
            if ch in "BW": balcony(b,(h[0]+h[1])/2,z+84,190,trim)
            if ch=="a": aircon(b,(h[0]+h[1])/2,z+22)
        if f: b.b2(trim,(0,-2,z-5),(w,7,z+8),b=2,var=.05)
    for x in (0,w-38):
        z=gh+30
        while z<H-10: b.b2(trim,(x,-2,z),(x+38,7 if int(z/40)%2 else 5,z+37),b=2.5,var=.12); z+=40
    cornice(b,0,w,H-20,trim,1.25); b.b2(trim,(0,-20,H+22),(w,-2,H+70),b=2)
    if extras:
        pipe(b,w-52,6,H-20); 
        if rn.random()<.7: pipe(b,52,200,H-20,4,"M_Metal")
        # cables along the wall
        for c in range(3):
            z=gh+40+c*7; pts=[(w*t/10,9+c,z-(8+c*3)*math.sin(math.pi*((t%5)/5))) for t in range(11)]; b.tube("M_Rubber",pts,1.1,4,caps=False)
        b.b2("M_Metal",(w*.5-20,0,gh+20),(w*.5+16,16,gh+70),b=1.5)
        for k in range(rn.randint(1,3)): poster(b,rn.uniform(70,w-70),rn.uniform(150,180),rn.choice((0,1,2,2)),tilt=rn.uniform(-3,3)) if any(g[0] in("wall","win") for g in ground) else None
    return H
def roofstuff(b,w,d,H,seed=0):
    rn=random.Random(seed); b.poly("M_Roof",[(0,0,H+20),(w,0,H+20),(w,-d,H+20),(0,-d,H+20)],nrm=(0,0,1))
    for i in range(3):
        x,y=rn.uniform(80,w-80),-rn.uniform(80,d*.6); k=rn.choice("cva"); 
        if k=="c":
            b.b2("M_BrickDark",(x-45,y-30,H),(x+45,y+30,H+170),b=3); b.b2("M_Trim",(x-52,y-37,H+170),(x+52,y+37,H+184),b=3)
            for q in (-22,22): b.lathe("M_Rust",(x+q,y,H+184),[(13,0),(11,45),(14,47),(14,54)],10)
        elif k=="v": b.b2("M_MetalIn",(x-50,y-40,H+20),(x+50,y+40,H+110),b=3); b.lathe("M_Metal",(x,y,H+110),[(20,0),(20,30),(30,34),(30,44),(0,50)],12)
        else:
            b.tube("M_Metal",[(x,y,H),(x,y,H+330)],2.5,6)
            for q in range(5): b.tube("M_Metal",[(x-60+q*6,y,H+200+q*28),(x+60-q*6,y,H+200+q*28)],1.1,4)
# ---------- props
def props():
    b=B("SM_LampPost"); b.lathe("M_Metal",(0,0,0),[(22,0),(22,8),(17,14),(15,60),(18,64),(18,70),(9,82),(7,300),(9,304),(9,312),(6,318),(5,560)],12)
    b.tube("M_Metal",[(0,0,555),(0,12,600),(0,50,636),(0,110,648),(0,165,642)],4.5,8); b.tube("M_Metal",[(0,3,520),(0,40,560),(0,70,636)],1.8,6)
    b.lathe("M_Metal",(0,182,616),[(30,0),(28,8),(17,22),(8,32),(0,35)],14); b.b2("M_MetalGreen",(-9,-21,90),(9,-12,140),b=1); b.bake()
    b=B("SM_Bulb"); b.lathe("M_Bulb",(0,0,0),[(0,-9),(9,-7),(14,0),(9,6),(0,6)],12); b.bake(False)
    b=B("SM_LightCone"); n=28
    for r0,r1,z1 in ((16,210,-610),):
        for k in range(n):
            a,c=2*math.pi*k/n,2*math.pi*(k+1)/n; N=lambda t:(math.cos(t),math.sin(t),.3)
            for j in range(6):
                t0,t1=j/6,(j+1)/6; P=lambda t,u:((r0+(r1-r0)*u)*math.cos(t),(r0+(r1-r0)*u)*math.sin(t),z1*u)
                b.poly("M_LightCone",[P(a,t0),P(c,t0),P(c,t1),P(a,t1)],uvs=[(k/n,t0),((k+1)/n,t0),((k+1)/n,t1),(k/n,t1)],nrms=[norm(N(a)),norm(N(c)),norm(N(c)),norm(N(a))])
    b.bake(False)
    b=B("SM_WallLamp"); b.b2("M_Metal",(-9,0,-14),(9,5,14),b=1.5); b.tube("M_Metal",[(0,4,6),(0,22,18),(0,40,12)],2.2,7); b.lathe("M_MetalGreen",(0,40,-2),[(24,-4),(20,4),(8,12),(0,15)],14); b.bake(False)
    b=B("SM_MuzzleFlash"); q=13; U0=[(0,0),(1,0),(1,1),(0,1)]
    b.quad("M_MuzzleFlash",[(-q,1,q),(q,1,q),(q,1,-q),(-q,1,-q)],U0,nrm=(0,1,0))
    for A in ((0,0,1),(1,0,0)): b.quad("M_MuzzleFlash",[(-A[0]*q*.7,-4,-A[2]*q*.7),(-A[0]*q*.7,34,-A[2]*q*.7),(A[0]*q*.7,34,A[2]*q*.7),(A[0]*q*.7,-4,A[2]*q*.7)],U0)
    b.bake(False)
    # pump shotgun, muzzle along +Y, hand grip at the origin
    b=B("SM_Shotgun"); g="M_GunMetal"; w="M_GunWood"
    b.tube(g,[(0,20,7.2),(0,74,7.2)],1.35,16); b.tube(g,[(0,74,7.2),(0,76,7.2)],1.62,16); b.tube("M_Rubber",[(0,75.9,7.2),(0,76.15,7.2)],1.05,12)
    b.tube(g,[(0,20,4.0),(0,66,4.0)],1.3,14); b.tube(g,[(0,66,4.0),(0,68.5,4.0)],1.5,14); b.b2(g,(-.55,63.5,2.6),(.55,65,8.8),b=.15)
    b.b2(g,(-1.75,-2,2.4),(1.75,21.5,8.9),b=.5); b.b2(g,(-1.5,-3.2,3.2),(1.5,-1.5,8.2),b=.4)
    b.b2("M_Rubber",(1.72,5,5.6),(1.82,13.5,8.0),b=0); b.b2("M_MetalIn",(1.74,6,5.9),(1.95,12.6,7.7),b=.1)
    for y in (0,8.5,17): b.tube(g,[(-1.9,y,4.2),(1.9,y,4.2)],.4,8)
    for i in range(9): b.b2(g,(-.5,1+i*2.1,8.8),(.5,2.2+i*2.1,9.5),b=.1)
    b.tube(w,[(0,33,4.0),(0,34,4.0),(0,53,4.0),(0,54,4.0)],2.5,14)
    for i in range(11): b.tube(w,[(0,34.5+i*1.7,4.0),(0,35.5+i*1.7,4.0)],2.75,14,caps=True,col=.7)
    b.tube(g,[(0,-1,2.0),(0,.6,-.6),(0,4.5,-1.1),(0,7.6,-.4),(0,8.4,2.2)],.38,6); b.tube(g,[(0,4,2.4),(0,3.4,1),(0,4,0)],.35,6)
    prof=[(-2,5.6,1.55,2.2),(-7,3.6,1.75,2.0),(-12,1.8,1.7,2.2),(-17,1.6,1.75,3.0),(-26,1.3,1.9,4.3),(-38,.9,2.0,5.4)]
    for A,C in zip(prof,prof[1:]):
        n=14
        for k in range(n):
            f=lambda s_,t:(s_[2]*math.cos(t),s_[0],s_[1]+s_[3]*math.sin(t)); a,c=2*math.pi*k/n,2*math.pi*(k+1)/n
            b.poly(w,[f(A,a),f(A,c),f(C,c),f(C,a)],uvs=[(A[0]/30,k/n),(A[0]/30,(k+1)/n),(C[0]/30,(k+1)/n),(C[0]/30,k/n)],nrms=[norm((math.cos(t),0,math.sin(t))) for t in (a,c,c,a)])
    b.b2("M_Rubber",(-2.05,-40,-4.6),(2.05,-37.8,6.4),b=.5); b.lathe("M_Brass",(0,74.5,8.6),[(.35,0),(.35,.5),(0,.7)],8); b.bake(False)
    # street furniture
    b=B("SM_Dumpster"); b.b2("M_MetalGreen",(-95,-55,16),(95,55,118),b=3)
    for x in range(-80,81,32): b.b2("M_MetalGreen",(x-4,-60,20),(x+4,60,112),b=1.5)
    b.b2("M_MetalGreen",(-99,-59,108),(99,59,118),b=2); b.box("M_Rubber",(-48,0,124),(92,116,5),b=1.5,roll=3); b.box("M_Rubber",(48,-38,158),(92,112,5),b=1.5,roll=52)
    for x in (-78,78):
        for y in (-40,40): b.tube("M_Rubber",[(x-4,y,9),(x+4,y,9)],9,10)
    b.bake()
    b=B("SM_TrashBags")
    for i,(x,y,z,r) in enumerate(((0,0,24,34),(48,14,20,30),(22,42,18,28),(-36,26,17,26),(16,16,52,28))): b.blob("M_Bag",(x,y,z),(r,r*.9,r*.78),i,.2); b.tube("M_Bag",[(x,y,z+r*.7),(x+3,y+2,z+r*.95)],3,6,r2=6)
    b.bake()
    b=B("SM_Boxes")
    for (x,y,z,sx,sy,sz,yw) in ((0,0,20,60,44,40,8),(52,18,16,44,38,32,-22),(4,2,56,46,36,30,24),(-46,30,11,52,40,22,40)):
        b.box("M_Card",(x,y,z),(sx,sy,sz),b=.8,yaw=yw); b.push((x,y,z+sz/2),yw); b.box("M_Card",(0,-sy/2-7,2),(sx,16,.8),b=0,roll=30); b.box("M_Sand",(0,0,.3),(sx,5,.4),b=0); b.pop()
    b.bake()
    b=B("SM_Barrier"); H=[(30,0),(30,10),(13,32),(8,84)]   # concrete road barrier
    for s in (-1,1):
        for (d0,z0),(d1,z1) in zip(H,H[1:]): n=norm((0,s*(z1-z0),(d0-d1))); b.poly("M_Concrete",[(-100,s*d0,z0),(100,s*d0,z0),(100,s*d1,z1),(-100,s*d1,z1)],nrm=n)
        b.poly("M_Concrete",[(s*100,-30,0),(s*100,30,0),(s*100,30,10),(s*100,13,32),(s*100,8,84),(s*100,-8,84),(s*100,-13,32),(s*100,-30,10)],nrm=(s,0,0))
    b.poly("M_Concrete",[(-100,-8,84),(100,-8,84),(100,8,84),(-100,8,84)],nrm=(0,0,1))
    for i in range(5): b.poly("M_MetalYellow" if i%2 else "M_Rubber",[(-90+i*36,11.6,56),(-54+i*36,11.6,56),(-54+i*36,9.6,76),(-90+i*36,9.6,76)],nrm=norm((0,1,.1)))
    b.bake()
    b=B("SM_Barricade")   # planks, a door and a desk nailed together
    for i,(x,z,l,pt,yw) in enumerate(((0,40,230,4,0),(10,82,250,-6,3),(-8,120,220,8,-2),(0,64,240,-2,2),(5,150,190,3,0))): b.box("M_Wood",(x,8+i%2*5,z),(l,4,19),b=.8,pitch=pt,yaw=yw,var=.3)
    for x in (-88,84): b.box("M_WoodDark",(x,0,85),(10,10,180),b=1,roll=6); b.box("M_WoodDark",(x,-42,55),(9,9,140),b=1,roll=-38)
    b.box("M_MetalIn",(40,-18,60),(96,5,120),b=1.5,roll=12,yaw=8); b.box("M_WoodDark",(-52,-22,38),(86,40,76),b=1.5,yaw=-8)
    for i in range(3): b.box("M_WoodDark",(-52,-43,16+i*23),(76,3,19),b=1,yaw=-8)
    b.bake()
    b=B("SM_Sandbags"); rn=random.Random(3)
    for r in range(4):
        for i in range(6-r): b.blob("M_Sand",((i-(6-r)/2+.5)*46,rn.uniform(-3,3),9+r*15),(27,16,9.5),r*9+i,.08,12)
    b.bake()
    b=B("SM_Barrel")
    b.lathe("M_Rust",(0,0,0),[(0,0),(28,0),(29,2),(28.5,28),(30,30),(28.5,32),(28.5,58),(30,60),(28.5,62),(28.5,87),(29.5,89),(27,89),(27,86),(0,86)],20); b.bake()
    b=B("SM_Tyres")
    for i,(x,y) in enumerate(((0,0),(4,-3),(-2,3),(66,20))): z=0 if i==3 else i*19; b.lathe("M_Rubber",(x,y,z),[(17,2),(20,0),(30,1),(33,5),(33,15),(30,19),(20,20),(17,18),(15,10),(17,2)],20)
    b.bake()
    b=B("SM_Pallet")
    for z in (0,18,36):
        for i in range(7): b.box("M_Wood",(0,-48+i*16,z+15),(120,11,2.4),b=.4,var=.3)
        for x in (-54,0,54): b.box("M_Wood",(x,0,z+7),(10,106,11),b=.6,var=.3)
    b.bake()
    b=B("SM_Cone"); b.b2("M_MetalRed",(-19,-19,0),(19,19,4),b=1); b.lathe("M_MetalRed",(0,0,4),[(14,0),(9.5,24)],14); b.lathe("M_Plastic",(0,0,4),[(9.5,24),(7,38)],14,col=2.0); b.lathe("M_MetalRed",(0,0,4),[(7,38),(3,62),(0,62)],14); b.bake()
    b=B("SM_Bin"); b.lathe("M_MetalGreen",(0,0,0),[(0,2),(24,2),(28,84),(30,86),(30,92)],18); b.lathe("M_Metal",(0,0,92),[(31,0),(28,14),(14,22),(0,24)],18)
    for i in range(12): a=i*math.pi/6; b.box("M_Metal",(28*math.cos(a),28*math.sin(a),44),(3,5,72),b=.5,yaw=math.degrees(a))
    b.bake()
    b=B("SM_Hydrant"); b.lathe("M_MetalRed",(0,0,0),[(17,0),(17,5),(11,7),(11,48),(14,50),(14,55),(11,62),(4,68),(4,74),(0,74)],14)
    for s in (-1,1): b.tube("M_MetalRed",[(0,s*8,38),(0,s*19,38)],5.5,10); b.tube("M_Rust",[(0,s*19,38),(0,s*21,38)],3,6)
    b.bake()
    b=B("SM_Bollard"); b.lathe("M_Metal",(0,0,0),[(11,0),(11,8),(8,12),(7,78),(10,82),(10,88),(4,96),(0,97)],14); b.bake()
    b=B("SM_Grate"); b.b2("M_Metal",(-32,-22,-3),(32,-18,1),b=.6); b.b2("M_Metal",(-32,18,-3),(32,22,1),b=.6)
    for i in range(9): b.b2("M_Metal",(-32+i*7.6,-18,-3),(-28.4+i*7.6,18,.8),b=.5)
    b.poly("M_Rubber",[(-32,-22,-1),(32,-22,-1),(32,22,-1),(-32,22,-1)],nrm=(0,0,1)); b.bake(False)
    b=B("SM_Manhole"); b.lathe("M_Metal",(0,0,0),[(38,-2),(38,.8),(33,.8),(33,.3),(0,.3)],28)
    for i in range(7):
        for j in range(7):
            x,y=-24+i*8,-24+j*8
            if x*x+y*y<820: b.box("M_Metal",(x,y,.5),(5,5,.9),b=.4,yaw=45)
    b.bake(False)
    b=B("SM_Rubble"); rn=random.Random(5)
    for i in range(34): r=rn.uniform(3,15); a=rn.uniform(0,6.28); d=rn.uniform(0,75); b.box("M_BrickDark" if i%3 else "M_Concrete",(d*math.cos(a),d*math.sin(a),r*.3+max(0,18-d*.3)),(r*1.7,r,r*.8),b=.8,yaw=rn.uniform(0,180),pitch=rn.uniform(-30,30),var=.3)
    b.bake(False)
    b=B("SM_Litter"); rn=random.Random(8)
    for i in range(26):
        x,y=rn.uniform(-130,130),rn.uniform(-90,90); k=rn.random()
        if k<.5: b.box("M_Card",(x,y,.8),(rn.uniform(12,28),rn.uniform(9,20),.3),b=0,yaw=rn.uniform(0,180),pitch=rn.uniform(-4,4),col=rn.uniform(.6,1.5))
        elif k<.75: a=rn.uniform(0,6.28); b.tube("M_ShellRed" if k<.6 else "M_MetalIn",[(x,y,3.3),(x+11*math.cos(a),y+11*math.sin(a),3.3)],3.3,9)
        else: a=rn.uniform(0,6.28); b.tube("M_MetalGreen",[(x,y,3.6),(x+15*math.cos(a),y+15*math.sin(a),3.6),(x+18*math.cos(a),y+18*math.sin(a),3.6),(x+24*math.cos(a),y+24*math.sin(a),3.6)],3.6,8,r2=1.3)
    b.bake(False)
    b=B("SM_Wire")  # razor wire coil, 200 long
    pts=[(-100+i*200/150,22*math.cos(i*.42),22*math.sin(i*.42)+22) for i in range(151)]; b.tube("M_MetalIn",pts,.45,4,caps=False)
    for i in range(0,150,3): x,y,z=pts[i]; b.box("M_MetalIn",(x,y,z),(3.4,.2,1),b=0,yaw=i*40,pitch=i*25)
    b.bake(False)
    b=B("SM_Cable")  # slack overhead cables, 1200 along Y
    for k in range(3): b.tube("M_Rubber",[(k*9,-600+i*100,-(60+k*22)*math.sin(math.pi*i/12)) for i in range(13)],1.3-.2*k,5,caps=False)
    b.bake(False)
    b=B("SM_Mattress"); b.box("M_Sand",(0,0,62),(96,20,126),b=7,roll=14); b.bake()

def pistol():
    """compact 9 mm pistol, muzzle along +Y, origin at the top of the grip"""
    b=B("SM_Pistol"); g="M_GunMetal"; k="M_GunGrip"; f="M_GunFrame"
    def prism(mat,outline,x,bev=.25):   # outline in (y,z), convex, counted around
        n=len(outline); cy=sum(a for a,_ in outline)/n; cz=sum(a for _,a in outline)/n
        ins=[(cy+(a-cy)*(1-bev/max(.8,math.hypot(a-cy,c-cz))),cz+(c-cz)*(1-bev/max(.8,math.hypot(a-cy,c-cz)))) for a,c in outline]
        for s_ in (-1,1):
            b.poly(mat,[(s_*x,a,c) for a,c in ins],nrm=(s_,0,0))
            for i in range(n):
                p0,p1=outline[i],outline[(i+1)%n]; q0,q1=ins[i],ins[(i+1)%n]; e=norm((0,(p0[0]+p1[0])/2-cy,(p0[1]+p1[1])/2-cz)); b.poly(mat,[(s_*(x-bev),*p0),(s_*(x-bev),*p1),(s_*x,*q1),(s_*x,*q0)],nrm=norm((s_*.7,e[1]*.7,e[2]*.7)))
        for i in range(n):
            p0,p1=outline[i],outline[(i+1)%n]; d=(p1[0]-p0[0],p1[1]-p0[1]); m=((p0[0]+p1[0])/2-cy,(p0[1]+p1[1])/2-cz); nn=(d[1],-d[0]); nn=nn if nn[0]*m[0]+nn[1]*m[1]>0 else (-nn[0],-nn[1]); b.poly(mat,[(-x+bev,*p0),(x-bev,*p0),(x-bev,*p1),(-x+bev,*p1)],nrm=norm((0,*nn)))
    # slide with a faceted top, serrations at both ends, ejection port and barrel
    prism(g,[(-4.6,2.3),(13.2,2.3),(13.6,3.0),(13.6,4.6),(13.1,5.2),(-4.2,5.2),(-4.9,4.5)],1.28,.32)
    for i in range(7): b.b2("M_Rubber",(-1.31,-4.0+i*.62,2.7),(1.31,-3.72+i*.62,4.75),b=0)
    for i in range(5): b.b2("M_Rubber",(-1.31,10.1+i*.62,2.7),(1.31,10.38+i*.62,4.75),b=0)
    b.b2("M_MetalIn",(.35,2.6,3.7),(1.34,6.2,5.24),b=.08); b.b2("M_Rubber",(.3,2.45,3.6),(1.315,6.35,5.225),b=0)
    b.tube(g,[(0,13.2,3.8),(0,14.1,3.8)],.72,16); b.tube("M_Rubber",[(0,14.0,3.8),(0,14.13,3.8)],.46,14); b.tube(g,[(0,13.2,2.65),(0,13.75,2.65)],.38,10)
    b.b2(g,(-.18,12.2,5.15),(.18,13.0,5.85),b=.05); b.b2("M_SightDot",(-.1,12.17,5.55),(.1,12.2,5.78),b=0)
    for x in (-.62,.62): b.b2(g,(x-.38,-4.1,5.15),(x+.38,-3.3,5.9),b=.06); b.b2("M_SightDot",(x-.1,-4.13,5.5),(x+.1,-4.1,5.72),b=0)
    b.tube(g,[(0,-4.6,3.3),(0,-5.5,3.9)],.4,8)
    # frame, rail, trigger guard, controls
    prism(f,[(-4.9,1.2),(-4.2,2.35),(12.6,2.35),(12.6,1.1),(6.5,.9),(3.4,.2),(-3.9,.2)],1.18,.25)
    for i in range(3): b.b2("M_Rubber",(-1.22,8.0+i*1.4,1.15),(1.22,8.45+i*1.4,1.6),b=0)
    b.tube(f,[(0,7.0,1.2),(0,7.5,-1.1),(0,6.8,-2.3),(0,4.6,-2.6),(0,2.6,-2.2),(0,2.2,-1.0)],.42,8); b.tube(g,[(0,4.6,.8),(0,4.0,-.5),(0,4.35,-1.6)],.34,8)
    b.b2(g,(-1.42,-1.6,1.35),(-1.15,2.2,1.85),b=.1); b.b2(g,(-1.42,-3.6,1.5),(-1.15,-2.5,2.0),b=.1); b.tube(g,[(-1.4,1.0,-.6),(-1.1,1.0,-.6)],.42,10)
    # raked grip with panels and magazine floor
    prism(k,[(-4.3,.9),(1.9,.9),(1.6,-1.6),(-.1,-8.2),(-5.2,-8.6),(-5.3,-5.6),(-4.0,-1.9)],1.5,.5)
    for r in range(9):
        for c in range(5): y=-3.3+c*.95-r*.20; z=-1.4-r*.72; b.box(k,(1.5,y,z),(.16,.55,.42),b=.05,roll=45); b.box(k,(-1.5,y,z),(.16,.55,.42),b=.05,roll=45)
    for i in range(6): b.b2(k,(-1.05,1.45-.24*i-.3,-1.6-i*1.02),(1.05,1.72-.24*i-.2,-1.1-i*1.02),b=.12)
    b.b2(f,(-1.45,-5.6,-9.4),(1.45,.3,-8.5),b=.25); b.bake(False)
