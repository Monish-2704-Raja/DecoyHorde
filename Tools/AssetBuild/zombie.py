# Decoy: builds clothed zombies from the MetaHuman template body and face, fitted to the mannequin skeleton
import sys; sys.path.insert(0,"/private/tmp/claude-501/s/084649044005/scratchpad")
from kit import *
AU,BW,MQ,NA_=unreal.GeometryScript_AssetUtils,unreal.GeometryScript_BoneWeights,unreal.GeometryScript_MeshQueries,unreal.GeometryScript_NewAssetUtils
GM=unreal.GeometryScript_Materials
t0=time.time()
MANNY="/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple"
def load(path,lod):
    m=unreal.load_asset(path); dm=unreal.DynamicMesh(); L=unreal.GeometryScriptMeshReadLOD(); L.lod_index=lod; L.lod_type=unreal.GeometryScriptLODType.SOURCE_MODEL
    r=AU.copy_mesh_from_skeletal_mesh(m,dm,unreal.GeometryScriptCopyMeshFromAssetOptions(),L)
    if dm.get_triangle_count()==0: L.lod_type=unreal.GeometryScriptLODType.RENDER_DATA; r=AU.copy_mesh_from_skeletal_mesh(m,dm,unreal.GeometryScriptCopyMeshFromAssetOptions(),L)
    last=lambda r:[x for x in r if not isinstance(x,(unreal.DynamicMesh,bool,unreal.GeometryScriptOutcomePins))][0] if isinstance(r,tuple) else r
    bones=list(last(BW.get_all_bones_info(dm))); names=[str(b.name) for b in bones]
    J={str(b.name):(lambda t:(t.x,t.y,t.z))(b.world_transform.translation) for b in bones}; par=[b.parent_index for b in bones]
    P=[(v.x,v.y,v.z) for v in unreal.GeometryScript_List.convert_vector_list_to_array(last(MQ.get_all_vertex_positions(dm,False)))]
    T=[(t.x,t.y,t.z) for t in unreal.GeometryScript_List.convert_triangle_list_to_array(last(MQ.get_all_triangle_indices(dm,False)))]
    M=list(unreal.GeometryScript_List.convert_index_list_to_array(last(GM.get_all_triangle_material_i_ds(dm))))
    UVs=[]
    for i in range(len(T)):
        r=MQ.get_triangle_u_vs(dm,0,i) if hasattr(MQ,"get_triangle_u_vs") else MQ.get_mesh_triangle_u_vs(dm,0,i); q=[x for x in r if isinstance(x,V2)]; UVs.append([(a.x,a.y) for a in q])
    W=[]
    for v in range(len(P)):
        r=BW.get_vertex_bone_weights(dm,v); a=[x for x in r if not isinstance(x,(unreal.DynamicMesh,bool))][0]; W.append([(w.bone_index,w.weight) for w in a])
    slots=[str(x.material_slot_name) for x in m.materials]; p(path,lod,len(P),len(T),slots,time.time()-t0)
    return dict(P=P,T=T,M=M,UV=UVs,W=W,names=names,J=J,par=par,slots=slots)
LODF,LODB=1,1
body=load("/MetaHumanCharacter/Body/IdentityTemplate/SKM_Body",LODB); face=load("/MetaHumanCharacter/Face/SKM_Face",LODF)
mdm=unreal.DynamicMesh(); mm=unreal.load_asset(MANNY); AU.copy_mesh_from_skeletal_mesh(mm,mdm,unreal.GeometryScriptCopyMeshFromAssetOptions(),unreal.GeometryScriptMeshReadLOD())
mb=[x for x in BW.get_all_bones_info(mdm) if not isinstance(x,(unreal.DynamicMesh,bool))]; mb=list(mb[0]) if not isinstance(mb[0],unreal.GeometryScriptBoneInfo) else mb
MJ={str(b.name):(b.world_transform.translation.x,b.world_transform.translation.y,b.world_transform.translation.z) for b in mb}; MI={str(b.name):b.index for b in mb}
p("manny bones",len(MJ))
CH={}
for s in "lr":
    for a,b in (("clavicle","upperarm"),("upperarm","lowerarm"),("lowerarm","hand"),("hand","middle_01"),("thigh","calf"),("calf","foot"),("foot","ball")): CH[f"{a}_{s}"]=f"{b}_{s}"
    for f in ("index","middle","ring","pinky","thumb"): CH[f"{f}_01_{s}"]=f"{f}_02_{s}"; CH[f"{f}_02_{s}"]=f"{f}_03_{s}"
TORSO={"root":1.1,"pelvis":1.1,"spine_01":1.1,"spine_02":1.1,"spine_03":1.1,"spine_04":1.1,"spine_05":1.1,"neck_01":1.05,"neck_02":1.05,"head":1.05}
def rotalign(a,b):
    a,b=norm(a),norm(b); v=cross(a,b); c=a[0]*b[0]+a[1]*b[1]+a[2]*b[2]; k=1/(1+c)
    return ((v[0]*v[0]*k+c,v[0]*v[1]*k-v[2],v[0]*v[2]*k+v[1]),(v[1]*v[0]*k+v[2],v[1]*v[1]*k+c,v[1]*v[2]*k-v[0]),(v[2]*v[0]*k-v[1],v[2]*v[1]*k+v[0],v[2]*v[2]*k+c))
def fit(src,girth,headk):
    """moves every vertex from its own skeleton to the mannequin's and renames its weights"""
    J=src["J"]; n=src["names"]; par=src["par"]; X={}; mp=[]
    for i,b in enumerate(n):
        k=i
        while k>=0 and not (n[k] in MJ and n[k] in J): k=par[k]
        mp.append(n[k] if k>=0 else "pelvis")
    def xf(b):
        if b in X: return X[b]
        base=b
        if "twist" in b or b not in CH and b not in TORSO:
            for a in ("upperarm","lowerarm","thigh","calf"):
                if b.startswith(a): base=a+b[-2:]
        o,q=J[base],MJ[base]
        if base in TORSO:
            k=TORSO[base]*(headk if base in("head",) else 1 if base.startswith("neck") else girth); R=((k,0,0),(0,k,0),(0,0,TORSO[base] if base!="head" else k))
        else:
            c=CH.get(base)
            if c and c in J and c in MJ: d,e=sub(J[c],o),sub(MJ[c],q)
            else:
                pb=[x for x,y in CH.items() if y==base]; pb=pb[0] if pb and pb[0] in J else None
                d,e=(sub(o,J[pb]),sub(q,MJ[pb])) if pb else ((0,0,1),(0,0,1))
            ld,le=math.sqrt(sum(x*x for x in d)),math.sqrt(sum(x*x for x in e)); u=norm(d); A=rotalign(d,e); k=1.07*(girth if base.startswith(("upper","lowerarm","thigh","calf")) else 1); s=max(.9,min(1.35,le/ld))
            S=tuple(tuple((k if i==j else 0)+(s-k)*u[i]*u[j] for j in range(3)) for i in range(3)); R=tuple(tuple(sum(A[i][z]*S[z][j] for z in range(3)) for j in range(3)) for i in range(3))
        X[b]=(R,o,q); return X[b]
    P=[];W=[]
    for v,w in zip(src["P"],src["W"]):
        acc={}; 
        for i,a in w: acc[mp[i]]=acc.get(mp[i],0)+a
        tot=sum(acc.values()) or 1; r=[0,0,0]
        for b,a in acc.items():
            R,o,q=xf(b); z=add(ap(R,sub(v,o)),q); a/=tot
            for i in range(3): r[i]+=z[i]*a
        P.append(tuple(r)); W.append({b:a/tot for b,a in acc.items()})
    return P,W
def adj(n,T):
    A=[set() for _ in range(n)]
    for a,b,c in T: A[a].update((b,c)); A[b].update((a,c)); A[c].update((a,b))
    return A
def normals(P,T):
    N=[[0,0,0] for _ in P]
    for a,b,c in T:
        g=cross(sub(P[c],P[a]),sub(P[b],P[a]))
        for i in (a,b,c):
            for k in range(3): N[i][k]+=g[k]
    return [norm(x) for x in N]
def smooth(P,A,n,keep=()):
    for _ in range(n): P=[P[i] if not A[i] or i in keep else tuple((P[i][k]+sum(P[j][k] for j in A[i])/len(A[i]))*.5 for k in range(3)) for i in range(len(P))]
    return P
def vn(x,y,z,s):   # cheap smooth noise -1..1
    return (math.sin(x*1.7+s)*math.cos(y*2.1+s*1.3)+math.sin(y*1.3-z*1.9+s*2.1)*math.cos(z*2.3+x*.7)+math.sin((x+y+z)*.9+s*3))/2.2
ss=lambda a,b,x:(lambda t:t*t*(3-2*t))(max(0,min(1,(x-a)/(b-a))))
class Out:
    def __init__(s): s.m={}; s.order=[]
    def add(s,mat,P,N,T,UV,W,C):
        if mat not in s.m: s.m[mat]=dict(v=[],n=[],u=[],c=[],t=[],w=[],k={}); s.order.append(mat)
        o=s.m[mat]; o["k"]={}
        for t,uv in zip(T,UV):
            ids=[]
            for i,u in zip(t,uv):
                key=(i,round(u[0],5),round(u[1],5))
                if key not in o["k"]: o["k"][key]=len(o["v"]); o["v"].append(V3(*P[i])); o["n"].append(V3(*N[i])); o["u"].append(V2(*u)); c=C[i]; o["c"].append(LC(c[0],c[1],c[2],1)); o["w"].append(W[i])
                ids.append(o["k"][key])
            if len(set(ids))==3: o["t"].append(IV(*ids))
def build(idx,L):
    s=idx*3.7; rn=random.Random(idx); out=Out()
    # ---- head
    fk=face["J"]; P0=face["P"]; names=face["names"]; jaw=names.index("FACIAL_C_Jaw") if "FACIAL_C_Jaw" in names else -1
    isj=[False]*len(names)
    for i,n in enumerate(names):
        k=i
        while k>=0:
            if k==jaw: isj[i]=True; break
            k=face["par"][k]
    jo=fk.get("FACIAL_C_Jaw",(0,2,158)); sl=face["slots"]; ms=lambda key:[i for i,x in enumerate(sl) if key in x.lower()]
    cen=lambda key:(lambda q:tuple(sum(P0[i][k] for i in q)/len(q) for k in range(3)))({i for t,m in zip(face["T"],face["M"]) if m in ms(key) for i in t})
    eyeL,eyeR,teeth=cen("eyeleft"),cen("eyeright"),cen("teeth")
    if idx==1: p("jaw",jaw,jo,"eyes",eyeL,eyeR,"teeth",teeth)
    open_=math.radians(L["jaw"]); P=[];VC=[]; ey=(abs(eyeL[0])+abs(eyeR[0]))/2
    front=max(v[1] for v in P0)
    eyeset={i for t,m in zip(face["T"],face["M"]) if m in ms("eyeleft")+ms("eyeright") for i in t}; teethset={i for t,m in zip(face["T"],face["M"]) if m in ms("teeth") for i in t}
    for i,(v,w) in enumerate(zip(P0,face["W"])):
        x,y,z=v; ax=abs(x); jw=sum(a for b,a in w if isj[b])
        if open_ and jw>0:
            dy,dz=y-jo[1],z-jo[2]; a=-open_; r=(dy*math.cos(a)-dz*math.sin(a),dy*math.sin(a)+dz*math.cos(a)); x+=L["jawx"]*jw; y+=(r[0]-dy)*jw; z+=(r[1]-dz)*jw
        d=(0,0,0)
        if i not in eyeset and i not in teethset:
            # sunken cheeks, temples and sockets, heavier brow
            de=math.sqrt((ax-ey)**2+(z-eyeL[2])**2)
            sock=math.exp(-(de/2.3)**2)*ss(eyeL[1]-4,eyeL[1]+1,y); ch=math.exp(-((ax-4.6)**2+(z-(teeth[2]+1.6))**2)/5.5)*ss(2,6,y); tm=math.exp(-((ax-6.6)**2+(z-eyeL[2]-3)**2)/7)
            y-=sock*.55*L["gaunt"]; x-=math.copysign(1,x)*(ch*1.25+tm*.55)*L["gaunt"]; y-=ch*.9*L["gaunt"]
            k=vn(x*.5,y*.5,z*.5,s)*.10+vn(x*1.4,y*1.4,z*1.4,s+4)*.05; c=norm((x,y-1,z-(eyeL[2]))); x+=c[0]*k; y+=c[1]*k; z+=c[2]*k
        P.append((x,y,z))
        # masks: red = blood, green = dark decay, blue = pale to bruised
        lm=math.sqrt((ax/2.6)**2+((v[2]-teeth[2])/1.9)**2)+max(0,(teeth[1]-1-v[1]))*.35
        bl=ss(1.9,.9,lm+.9*vn(x*1.3,y,z*1.3,s+12))*.8*L["mouth"]+ss(.0,.55,vn(x*.35,y*.35,z*.35,s+9)-.35)*L["blood"]
        if v[2]<teeth[2] and ax<4.5 and v[1]>2: bl=max(bl,ss(-.2,.7,vn(x*1.1,0,z*.12,s+2)+.25)*L["mouth"]*.9)
        de=math.sqrt((ax-ey)**2+(v[2]-eyeL[2])**2); dk=math.exp(-(de/1.9)**2)*.85*(1 if v[1]>eyeL[1]-3.5 else 0)
        wx,wy,wz=L["wound"]; dw=math.sqrt((v[0]-wx)**2+(v[1]-wy)**2+(v[2]-(eyeL[2]+wz))**2); wd=ss(3.0,1.1,dw+vn(x,y,z,s)*.7)
        if wd>0 and i not in eyeset|teethset: c=norm((v[0],v[1],0)); q=P[-1]; P[-1]=(q[0]-c[0]*wd*.7,q[1]-c[1]*wd*.7,q[2])
        bl=max(bl,ss(4.6,1.5,dw)); dk=max(dk,wd*.5,.95*ss(-.5,1.5,z-(eyeL[2]+4.6-ss(4,-6,y-1)*8.5)) if L['hair']!='cap' else 0); VC.append((min(1,bl),min(1,dk+ss(.35,.9,vn(x*.25,y*.25,z*.25,s+5))*.35),.5+.5*vn(x*.2,y*.2,z*.2,s+7)))
    sv=dict(face); sv["P"]=P; FP,FW=fit(sv,1,L["headk"])
    nk0=lambda v:MJ["neck_01"][2]+L["collar"]-6*ss(-1,7,v[1]); N=normals(FP,face["T"]); FP=[add(v,mulS(n,-.5*ss(1,-1.5,v[2]-nk0(v)))) if v[2]<nk0(v)+1 else v for v,n in zip(FP,N)]
    MAPS=[("head","M_ZSkin"),("teeth","M_ZTeeth"),("eyeleft","M_ZEye"),("eyeright","M_ZEye"),("cartilage","M_ZTeeth")]
    for key,mat in MAPS:
        g=[(t,u) for t,u,m in zip(face["T"],face["UV"],face["M"]) if m in ms(key) and not (key=="head" and "lod" in sl[m].lower()) and not (key=="head" and max(FP[i][2]-nk0(FP[i]) for i in t)<-2.5)]
        if g: out.add(mat+(f"_{idx}" if mat=="M_ZSkin" else ""),FP,N,[a for a,_ in g],[b for _,b in g],FW,VC)
    zq=MJ["neck_01"][2]
    # ---- body and clothes
    BP,BWt=fit(body,L["girth"],1); nb=len(BP); BT=body["T"]; J=MJ; zc=J["neck_01"][2]
    def rimof(tr):
        e={}
        for t in tr:
            for a_,b_ in ((t[0],t[1]),(t[1],t[2]),(t[2],t[0])): k=(min(a_,b_),max(a_,b_)); e[k]=e.get(k,0)+1
        return {i for k,c in e.items() if c==1 for i in k}
    ht=[(t,u) for t,u,m in zip(face["T"],face["UV"],face["M"]) if m in ms("head")]
    bib=[(t,u) for t,u in ht if max(FP[i][2] for i in t)<zc+6]; br=[i for i in rimof(BT) if BP[i][2]>zc-45 and abs(BP[i][0])<32]
    hr=[i for i in rimof([t for t,_ in ht]) if FP[i][2]<zc-1]; remap={}; far=0
    for i in hr:
        j=min(br,key=lambda q:sum((BP[q][k]-FP[i][k])**2 for k in range(3))); d_=math.sqrt(sum((BP[j][k]-FP[i][k])**2 for k in range(3))); far=max(far,d_)
        if d_<5: remap[i]=j
    BP=list(BP); BWt=list(BWt)
    for i in sorted({i for t,_ in bib for i in t}):
        if i not in remap: remap[i]=len(BP); BP.append(FP[i]); BWt.append(FW[i])
    bt2=[(tuple(remap[i] for i in t),u) for t,u in bib]; bt2=[(t,u) for t,u in bt2 if len(set(t))==3]
    T=list(BT)+[t for t,_ in bt2]; BUV=list(body["UV"])+[u for _,u in bt2]; A=adj(len(BP),T); BN=normals(BP,T); p("bib",len(bt2),"rim",len(hr),len(br),"gap",round(far,2))
    grp=lambda w,*k:sum(a for b,a in w.items() if b.startswith(k))
    armx=[0]*len(BP)
    def along(v,a,b): d=sub(b,a); return sum((v[i]-a[i])*d[i] for i in range(3))/sum(x*x for x in d)
    reg=[]
    for v,w in zip(BP,BWt):
        sd="l" if v[0]>0 else "r"; leg=grp(w,"thigh","calf","foot","ball"); arm=grp(w,"upperarm","lowerarm","hand","index","middle","ring","pinky","thumb")
        ta=along(v,J["upperarm_"+sd],J["lowerarm_"+sd]) if arm>.05 else 0; tb=along(v,J["lowerarm_"+sd],J["hand_"+sd]) if arm>.05 else -1
        s_arm=0 if arm<=.05 else (max(0,min(1,ta)) if tb<0 else 1+tb)      # 0 shoulder, 1 elbow, 2 wrist
        reg.append((v[2],arm,s_arm,leg))
    neck=lambda v:zc+L["collar"]-6*ss(-1,7,v[1])+.5*vn(v[0]*.5,0,0,s)
    top=[a>.05 and sa<L["sleeve"]+.07*vn(v[0]*.3,v[1]*.3,v[2]*.3,s) or a<=.05 and z>J["pelvis"][2]-L["hem"]+3*vn(v[0]*.15,v[1]*.15,0,s+1) and z<neck(v) for (z,a,sa,l),v in zip(reg,BP)]
    bot=[a<.3 and z<J["pelvis"][2]+9 and z>L["cuff"]+2.2*vn(v[0]*.4,v[1]*.4,0,s+3) for (z,a,sa,l),v in zip(reg,BP)]
    shoe=[a<.3 and z<12.5 for (z,a,sa,l),v in zip(reg,BP)]
    def shell(mask,off,sm,wr,mat,tear,thick=True,pull=None):
        q=[(t,u) for t,u in zip(T,BUV) if mask[t[0]] and mask[t[1]] and mask[t[2]]]; use={i for t,_ in q for i in t}
        S_=smooth(BP,A,sm); N1=normals(S_,T); R=list(S_)
        for i in use:
            v=S_[i]; z,a,sa,l=reg[i]; o=off+wr*(.55*vn(v[0]*.16,v[1]*.16,v[2]*.34,s)+.3*vn(v[0]*.1+v[2]*.55,v[1]*.3,v[2]*.25,s+2))*(1+1.2*math.exp(-((sa-1)/.25)**2)*(a>.05)+1.1*math.exp(-((z-48)/9)**2)*(l>.5))
            if pull: o+=pull(z,a,sa,l)
            # never inside the skin
            d=sum((BP[i][k]-v[k])*N1[i][k] for k in range(3)); o=max(o,d+.55); R[i]=add(v,mulS(N1[i],o))
        edge={}
        for t,_ in q:
            for a_,b_ in ((t[0],t[1]),(t[1],t[2]),(t[2],t[0])): edge[(min(a_,b_),max(a_,b_))]=edge.get((min(a_,b_),max(a_,b_)),0)+1
        rim={i for e,c in edge.items() if c==1 for i in e}; near=set(rim)
        for _ in range(3): near|={j for i in near for j in A[i] if j in use}
        
        for i in rim: R[i]=add(R[i],mulS(N1[i],.35))
        N2=normals(R,[t for t,_ in q]); C=[(0,0,0)]*len(BP)
        for i in use:
            v=BP[i]; z=v[2]; bl=ss(.0,.6,vn(v[0]*.07,v[1]*.07,z*.055,s+6)-.28+L["blood"]*.22)*.9+(ss(zc-46,zc-4,z)*ss(13,4,abs(v[0]))*(v[1]>0)*ss(-.5,.6,vn(v[0]*.35,0,z*.05,s+1)+.3)*L["mouth"] if mat!="bot" else 0)
            dirt=.25+.75*ss(45,5,z)+.35*vn(v[0]*.09,v[1]*.09,z*.09,s+8); tr=max(0,ss(.30,.75,vn(v[0]*.11,v[1]*.11,z*.10,s+11))*tear)
            C[i]=(max(0,min(1,bl)),max(0,min(1,dirt)),min(1,tr+(.55 if i in rim else .22 if i in near else 0)*min(1,tear*1.6)))
        out.add(L[mat],R,N2,[t for t,_ in q],[u for _,u in q],BWt,C); return use
    # skin under the cloth is pulled in a little
    cov=[t_ or b_ or s_ for t_,b_,s_ in zip(top,bot,shoe)]
    SP=[add(v,mulS(n,-.45)) if c else v for v,n,c in zip(BP,BN,cov)]
    SC_=[]
    for (z,a,sa,l),v,w in zip(reg,BP,BWt):
        h=grp(w,"hand","index","middle","ring","pinky","thumb"); bl=ss(.05,.6,vn(v[0]*.2,v[1]*.2,z*.2,s+3)-.2+L["blood"]*.3)+h*ss(-.5,.5,vn(v[0]*.5,v[1]*.5,z*.5,s))*.8
        SC_.append((min(1,bl),min(1,.2+h*.45+ss(.2,.9,vn(v[0]*.1,v[1]*.1,z*.1,s+5))*.5),.5+.5*vn(v[0]*.08,v[1]*.08,z*.08,s+7)))
    sn=normals(SP,T); keep=[(t,u) for t,u in zip(BT,body["UV"]) if not all(cov[i] for i in t)]; out.add(f"M_ZSkin_{idx}",SP,sn,[t for t,_ in keep],[u for _,u in keep],BWt,SC_)
    leg=lambda z,a,sa,l:1.1*ss(70,18,z)+.5*ss(100,80,z)
    shell(bot,1.1,14,1.0,"bot",L["tear"],pull=leg)
    jk=lambda z,a,sa,l:(1.0 if a<=.05 else .5)*ss(zc+2,zc-40,z)*1.5*L["loose"]+.3
    shell(top,1.5,26,.9,"top",L["tear"],pull=jk)
    if L.get("open"):   # a jacket over the shirt, open at the front
        jm=[t_ and not (v[1]>3 and abs(v[0])<3.5+2.2*ss(zc,zc-50,v[2])+1.2*vn(0,0,v[2]*.2,s) and a<=.2) for t_,v,(z,a,sa,l) in zip(top,BP,reg)]; shell(jm,2.6,26,1.1,"jacket",L["tear"]*.8,pull=jk)
    shell(shoe,1.0,5,.1,"shoe",0)
    # ---- hair: wet strands hanging from the scalp, or a knitted cap
    hz=MJ["head"][2]; fit_eye=max(FP[i][2] for i in eyeset); scalp=[i for t,m in zip(face["T"],face["M"]) if m in ms("head") for i in t]; scalp=sorted(set(scalp)); cy=MJ["head"][1]+1
    hl=lambda v:fit_eye+5.2-ss(4,-6,v[1]-cy)*9.5-ss(3,7,abs(v[0]))*ss(6,0,v[1]-cy)*2
    if L["hair"]=="cap":
        mk=[v[2]>fit_eye+3.0-ss(5,-5,v[1]-cy)*4 for v in FP]; q=[(t,u) for t,u,m in zip(face["T"],face["UV"],face["M"]) if m in ms("head") and all(mk[i] for i in t)]
        AF=adj(len(FP),face["T"]); S_=smooth(FP,AF,10); N1=normals(S_,face["T"]); R=[add(v,mulS(n,max(.95,sum((FP[i][k]-v[k])*n[k] for k in range(3))+.6)+.13*math.sin(math.atan2(v[0],v[1]-cy)*60)+.55*ss(3.4,2.6,FP[i][2]-(fit_eye+3.0-ss(5,-5,FP[i][1]-cy)*4)))) for i,(v,n) in enumerate(zip(S_,N1))]
        out.add("M_ZCap",R,normals(R,[t for t,_ in q]),[t for t,_ in q],[u for _,u in q],FW,[(.1,.5,0)]*len(FP))
    else:
        # the skull as an ellipsoid; strands flow over it and then hang
        sc_=[FP[i] for i in scalp if FP[i][2]>fit_eye+3]; rx=max(abs(v[0]) for v in sc_); y0,y1=min(v[1] for v in sc_),max(v[1] for v in sc_); tz=max(v[2] for v in sc_); ez=fit_eye+1.5; ec=(0,(y0+y1)/2,ez); er=(rx,(y1-y0)/2,tz-ez)
        def onskull(q,h):
            e=tuple((q[k]-ec[k])/(er[k]+h) for k in range(3))
            if e[2]<-.15: l=math.hypot(e[0],e[1]); return (q if l>1 or l<.01 else (ec[0]+e[0]/l*(er[0]+h),ec[1]+e[1]/l*(er[1]+h),q[2])),norm((e[0]/er[0],e[1]/er[1],0))
            l=math.sqrt(sum(x*x for x in e)) or 1; return tuple(ec[k]+e[k]/l*(er[k]+h) for k in range(3)),norm(tuple(e[k]/er[k] for k in range(3)))
        cand=[i for i in scalp if FP[i][2]>hl(FP[i])]; rn.shuffle(cand); HP=[];HN=[];HT=[];HU=[];HW=[];HC=[]; crown=(0,ec[1]-3,tz); num=L["strands"]
        for c_ in range(num):
            v=FP[cand[c_%len(cand)]]; v=(v[0]+rn.uniform(-.4,.4),v[1]+rn.uniform(-.4,.4),v[2]); part=ss(-1,4,v[1]-ec[1])*(1 if L['hairlen']>12 else .35); part*=1 if c_%9 else .3; ln=L["hairlen"]*rn.uniform(.65,1.2); wd=rn.uniform(.5,1.15); h=rn.uniform(.1,.75); pos,nn=onskull(v,h); k0=len(HP); st=8; cl=rn.random(); bend=rn.uniform(-.35,.35)
            for j in range(st+1):
                w_=wd*(1-j/st*.55); g=(0,0,-1); flow=norm((pos[0]-crown[0]+.01,pos[1]-crown[1],0)); d=add(mulS(g,1.0),mulS(flow,max(0,nn[2])*1.4)); sx=1 if (v[0]+.8)>0 else -1; d=add(d,(sx*part*(2.6 if abs(pos[0])<5.6 else .2)*(1 if pos[1]>ec[1] else 0),-.5*part,0)); dn=sum(d[k]*nn[k] for k in range(3)); d=norm(sub(d,mulS(nn,dn))); side=norm(cross(d,nn)); d=norm(add(d,mulS(side,bend*math.sin(j*.9+cl*6))))
                for sg in (-1,1): HP.append(add(pos,mulS(side,sg*w_*.5))); HN.append(norm(add(nn,mulS(side,sg*.45)))); HW.append({"head":1.0} if pos[2]>hz-4 else {"head":.45,"neck_02":.3,"spine_05":.25}); HC.append((cl*.3,.5,0))
                q_=add(pos,mulS(d,ln/st)); pos,nn=onskull(q_,h+.25*j/st)
                if pos[2]<fit_eye-9: pos=(pos[0]*1.06,pos[1]+(pos[1]-ec[1])*.05,pos[2])
            for j in range(st):
                a=k0+j*2; HT+= [(a,a+1,a+3),(a,a+3,a+2)]; HU+=[[(0,j/st),(1,j/st),(1,(j+1)/st)],[(0,j/st),(1,(j+1)/st),(0,(j+1)/st)]]
        out.add("M_ZHair",HP,HN,HT,HU,HW,HC)
    # ---- write
    dm=unreal.DynamicMesh(); off=0; WW=[]; mats={}; tr=0
    for k,mat in enumerate(out.order):
        o=out.m[mat]; b=unreal.GeometryScriptSimpleMeshBuffers(); b.set_editor_property("vertices",o["v"]); b.set_editor_property("normals",o["n"]); b.set_editor_property("uv0",o["u"]); b.set_editor_property("vertex_colors",o["c"]); b.set_editor_property("triangles",o["t"])
        ME.append_buffers_to_mesh(dm,b,k); WW+=o["w"]; tr+=len(o["t"]); mats[mat]=E.load_asset(f"{R_}/Materials/{mat}")
        if not mats[mat]: p("no mat",mat)
    BW.copy_bones_from_mesh(mdm,dm); nv=dm.get_vertex_count() if hasattr(dm,"get_vertex_count") else MQ.get_vertex_count(dm); p("verts",nv,len(WW),"tris",tr)
    try: BW.mesh_create_bone_weights(dm)
    except Exception as x: p("create w",str(x)[:200])
    bad=0
    for i,w in enumerate(WW):
        a=[]
        for b,x in sorted(w.items(),key=lambda z:-z[1])[:8]:
            q=unreal.GeometryScriptBoneWeight(); q.bone_index=MI[b]; q.weight=x; a.append(q)
        r=BW.set_vertex_bone_weights(dm,i,a)
    path=f"{R_}/Zombies/SKM_Zombie_{idx}"
    if E.does_asset_exist(path): E.delete_asset(path)
    op=unreal.GeometryScriptCreateNewSkeletalMeshAssetOptions(); op.enable_recompute_normals=False; op.enable_recompute_tangents=True; op.use_mesh_bone_proportions=True; op.materials=mats
    r=NA_.create_new_skeletal_mesh_asset_from_mesh(dm,mm.skeleton,path,op); sk=r[0] if isinstance(r,tuple) else r
    if not sk: p("FAILED",r); return
    sk.set_editor_property("physics_asset",mm.get_editor_property("physics_asset")); p(path,[str(x.material_slot_name)+":"+(x.material_interface.get_name() if x.material_interface else "-") for x in sk.materials],sk.get_bounds().box_extent)
    E.save_loaded_asset(sk,False); p("look",idx,time.time()-t0)
R_=R
BASE=dict(jaw=10,jawx=0,gaunt=1,headk=1,girth=1,mouth=1,blood=.35,wound=(5.5,7,-1),sleeve=1.9,hem=9,collar=3.2,cuff=10,loose=1,tear=.6,hair="h",hairlen=7,strands=420,shoe="M_ZShoe")
LOOKS={1:dict(BASE,top="M_ZShirtGrey",jacket="M_ZJacketOlive",open=True,bot="M_ZJeans",hair="h",hairlen=7,strands=650,jaw=9,wound=(-4.6,8.5,-3.5)),
 2:dict(BASE,top="M_ZShirtWhite",bot="M_ZTrousers",hairlen=24,strands=1300,jaw=14,jawx=.5,blood=.7,wound=(4.2,8,4.5),sleeve=1.35,girth=.95,tear=.8),
 3:dict(BASE,top="M_ZShirtRed",bot="M_ZTrousers",hairlen=6,strands=1300,gaunt=.7,headk=1.03,girth=1.09,jaw=6,wound=(6,3,-2),sleeve=.75,blood=.45,hem=6),
 4:dict(BASE,top="M_ZShirtGrey",jacket="M_ZJacketOrange",open=True,bot="M_ZJeans",hair="cap",jaw=12,gaunt=1.2,wound=(-5.5,6,-2.5),blood=.5,girth=1.03)}
w=[int(x) for x in os.environ.get("LOOKS","1,2,3,4").split(",")]
for i in w: build(i,LOOKS[i])
p("done",time.time()-t0)
