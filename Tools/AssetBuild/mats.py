import sys; sys.path.insert(0,"/private/tmp/claude-501/s/084649044005/scratchpad")
from dh import *
import glob
E=unreal.EditorAssetLibrary; ML=unreal.MaterialEditingLibrary; AT=unreal.AssetToolsHelpers.get_asset_tools()
R="/Game/Decoy"; only=os.environ.get("ONLY","")
# ---------- cars into our folder
if E.does_directory_exist("/Game/Vehicles"):
    p("cars",E.rename_directory("/Game/Vehicles",R+"/Vehicles"))
# ---------- import
def imp(files,dest):
    ts=[]
    for f in files:
        t=unreal.AssetImportTask(); t.filename=f; t.destination_path=dest; t.automated=True; t.replace_existing=True; t.save=False; ts.append(t)
    AT.import_asset_tasks(ts)
if not only or "import" in only:
    imp(glob.glob(S+"/gen/tga/*.tga"),R+"/Textures"); imp(glob.glob(S+"/gen/wav/*.wav"),R+"/Sounds")
    for f in glob.glob(S+"/gen/tga/*.tga"):
        n=os.path.basename(f)[:-4]; t=E.load_asset(f"{R}/Textures/{n}")
        if not t: p("no tex",n); continue
        if n.endswith("_N"): t.set_editor_property("compression_settings",unreal.TextureCompressionSettings.TC_NORMALMAP); t.set_editor_property("srgb",False); t.set_editor_property("lod_group",unreal.TextureGroup.TEXTUREGROUP_WORLD_NORMAL_MAP)
        elif n.endswith("_C") or n=="T_Signs": t.set_editor_property("srgb",True)
        else: t.set_editor_property("compression_settings",unreal.TextureCompressionSettings.TC_MASKS); t.set_editor_property("srgb",False)
        t.set_editor_property("virtual_texture_streaming",False)
        E.save_loaded_asset(t,False)
    for f in glob.glob(S+"/gen/wav/*.wav"):
        n=os.path.basename(f)[:-4]; a=E.load_asset(f"{R}/Sounds/{n}")
        if not a: p("no snd",n); continue
        if "Loop" in n: a.set_editor_property("looping",True)
        E.save_loaded_asset(a,False)
    p("imported")
T=lambda n:E.load_asset(f"{R}/Textures/{n}")
MP=unreal.MaterialProperty
def mat(name,**k):
    path=f"{R}/Materials/{name}"
    m=E.load_asset(path) if E.does_asset_exist(path) else AT.create_asset(name,R+"/Materials",unreal.Material,unreal.MaterialFactoryNew())
    ML.delete_all_material_expressions(m)
    for a,b in k.items(): m.set_editor_property(a,b)
    return m
class G:
    def __init__(s,m): s.m=m; s.y=0
    def n(s,cls,**k):
        e=ML.create_material_expression(s.m,cls,-900,s.y); s.y+=140
        for a,b in k.items(): e.set_editor_property(a,b)
        return e
    def scalar(s,name,v): return s.n(unreal.MaterialExpressionScalarParameter,parameter_name=name,default_value=v)
    def vec(s,name,v): return s.n(unreal.MaterialExpressionVectorParameter,parameter_name=name,default_value=unreal.LinearColor(*v))
    def tex(s,name,t,kind=None):
        k=dict(parameter_name=name,texture=t)
        if kind: k["sampler_type"]=kind
        return s.n(unreal.MaterialExpressionTextureObjectParameter,**k)
    def hlsl(s,code,inputs,out=3,extra=()):
        TY={1:unreal.CustomMaterialOutputType.CMOT_FLOAT1,2:unreal.CustomMaterialOutputType.CMOT_FLOAT2,3:unreal.CustomMaterialOutputType.CMOT_FLOAT3,4:unreal.CustomMaterialOutputType.CMOT_FLOAT4}
        ins=[]
        for n,_ in inputs: i=unreal.CustomInput(); i.set_editor_property("input_name",n); ins.append(i)
        ex=[]
        for n,t in extra: o=unreal.CustomOutput(); o.set_editor_property("output_name",n); o.set_editor_property("output_type",TY[t]); ex.append(o)
        e=s.n(unreal.MaterialExpressionCustom,code=code,output_type=TY[out],inputs=ins,additional_outputs=ex,description="Decoy")
        for n,src in inputs:
            a,o=src if isinstance(src,tuple) else (src,"")
            if not ML.connect_material_expressions(a,o,e,n): p("CONNECT FAIL",s.m.get_name(),n)
        return e
    def out(s,e,o,prop):
        if not ML.connect_material_property(e,o,prop): p("OUT FAIL",s.m.get_name(),o,prop)
def done(m):
    ML.recompile_material(m); E.save_loaded_asset(m,False)
def inst(name,parent,**k):
    path=f"{R}/Materials/{name}"
    if E.does_asset_exist(path):
        i=E.load_asset(path)
    else: i=AT.create_asset(name,R+"/Materials",unreal.MaterialInstanceConstant,unreal.MaterialInstanceConstantFactoryNew())
    ML.set_material_instance_parent(i,parent)
    for a,b in k.items():
        if isinstance(b,(int,float)): ML.set_material_instance_scalar_parameter_value(i,a,b)
        elif isinstance(b,tuple): ML.set_material_instance_vector_parameter_value(i,a,unreal.LinearColor(*b))
        else: ML.set_material_instance_texture_parameter_value(i,a,b)
    ML.update_material_instance(i); E.save_loaded_asset(i,False); return i
ST=unreal.MaterialSamplerType; BM=unreal.BlendMode; SM=unreal.MaterialShadingModel
LIN=ST.SAMPLERTYPE_MASKS
# ---------- master surface
def surface():
    m=mat("M_Master",used_with_skeletal_mesh=True,used_with_instanced_static_meshes=True); g=G(m)
    I=[("UV",g.n(unreal.MaterialExpressionTextureCoordinate)),("VC",g.n(unreal.MaterialExpressionVertexColor)),
     ("TC",g.tex("Color",T("T_Plaster_C"),ST.SAMPLERTYPE_COLOR)),("TN",g.tex("Normal",T("T_Plaster_N"),ST.SAMPLERTYPE_NORMAL)),("TM",g.tex("Mask",T("T_Plaster_M"),LIN)),("TX",g.tex("Noise",T("T_Noise"),LIN)),
     ("Time",g.n(unreal.MaterialExpressionTime)),("Tint",(g.vec("Tint",(1,1,1,1)),"")),("Grime",g.scalar("Grime",.6)),("Wet",g.scalar("Wet",.8)),("Puddle",g.scalar("Puddle",0)),("Tile",g.scalar("Tile",1)),
     ("Bump",g.scalar("Bump",1)),("Rough",g.scalar("RoughScale",1)),("MetalSet",g.scalar("MetalSet",-1)),("Flat",g.scalar("Flat",0)),("Drip",g.scalar("Drip",1)),("Level",g.scalar("GrimeTop",60))]
    code=r'''
float3 WP=LWCHackToFloat(GetWorldPosition(Parameters));
float2 uv=UV*Tile;
float4 C=Texture2DSample(TC,TCSampler,uv);
float2 nr=(Texture2DSample(TN,TNSampler,uv).rg*2-1)*Bump;
float4 M=Texture2DSample(TM,TMSampler,uv);
float3 N0=Parameters.TangentToWorld[2];
float up=saturate(N0.z*1.4-.3);
float2 side=float2(WP.x+WP.y,WP.z);
float2 q=lerp(side,WP.xy,step(.6,abs(N0.z)));
float4 big=Texture2DSample(TX,TXSampler,q*.00061);
float4 mid=Texture2DSample(TX,TXSampler,q*.0023+.37);
float4 run=Texture2DSample(TX,TXSampler,float2(side.x*.0051,side.y*.00045));
float3 col=lerp(C.rgb,dot(C.rgb,float3(.3,.6,.1)).xxx,Flat)*Tint.rgb*VC.rgb;
float macro=big.r*.6+mid.r*.4;
col*=lerp(.62,1.3,macro);
float vert=1-abs(N0.z);
float dirt=saturate(smoothstep(.42,.75,run.g*.6+macro*.55)*vert*.9+exp(-max(WP.z,0)/Level)*vert*.75*(.5+mid.g)+smoothstep(.5,.8,macro)*.35)*Grime;
col=lerp(col,col*float3(.17,.15,.12)+float3(.004,.0035,.0025),dirt*.85);
float metal=MetalSet<0?M.b:MetalSet;
float rough=saturate(M.g*Rough+dirt*.15);
rough=lerp(rough,max(rough,.75),dirt*.5);
metal*=1-dirt*.6;
// rain film
float film=Wet*saturate(.35+up*.75+vert*smoothstep(.35,.7,run.b+mid.r*.3)*.6*Drip);
col*=lerp(1,.5,film*(1-metal)*.9);
rough=lerp(rough,lerp(.34,.16,up),film*.8);
// standing water
float h=C.a;
float low=smoothstep(.47,.62,big.r*.62+mid.r*.38+(.5-h)*.10)*up;
float pud=saturate(Puddle*low);
col*=lerp(1,.38,pud);
rough=lerp(rough,.035,pud);
metal*=1-pud;
nr*=1-pud*.96;
nr*=1-film*up*.25;
if(Puddle>0||Wet>.5)
{
  float2 acc=0;
  for(int k=0;k<3;k++)
  {
    float2 pp=WP.xy*(.028+.011*k)+k*17.3;
    float2 cell=floor(pp);float2 f=frac(pp)-.5;
    float2 rnd=frac(sin(float2(dot(cell,float2(127.1,311.7)),dot(cell,float2(269.5,183.3))))*43758.5453);
    float t=frac(Time*(.9+rnd.x*.5)+rnd.y);
    float2 d=f-(rnd-.5)*.4;float l=length(d)+1e-4;
    float w=(l-t*.42)*55;
    acc+=d/l*cos(w)*exp(-w*w*.035)*(1-t)*(1-t)*smoothstep(.5,.35,l);
  }
  nr+=acc*up*(pud*.5+Wet*.10)*saturate(1-length(WP-LWCHackToFloat(ResolvedView.WorldCameraOrigin))/2600);
}
Nrm=normalize(float3(nr,sqrt(saturate(1-dot(nr,nr)))+.02));
RMA=float3(rough,metal,M.r);
return col;'''
    c=g.hlsl(code,I,3,(("Nrm",3),("RMA",3)))
    g.out(c,"return",MP.MP_BASE_COLOR) if False else None
    if not ML.connect_material_property(c,"",MP.MP_BASE_COLOR): p("bc fail")
    g.out(c,"Nrm",MP.MP_NORMAL)
    for ch,prop in (("r",MP.MP_ROUGHNESS),("g",MP.MP_METALLIC),("b",MP.MP_AMBIENT_OCCLUSION)):
        k=g.n(unreal.MaterialExpressionComponentMask,r=ch=="r",g=ch=="g",b=ch=="b",a=False); ML.connect_material_expressions(c,"RMA",k,""); g.out(k,"",prop)
    done(m); return m
def simple(name,code,inputs,blend,props,shading=SM.MSM_UNLIT,extra=(),**k):
    """props: list of (output name,'rgb'/'a'..., MP) from a float4 custom"""
    m=mat(name,blend_mode=blend,shading_model=shading,**k); g=G(m)
    c=g.hlsl(code,inputs(g),4,extra)
    for o,mask,prop in props:
        if mask: 
            q=g.n(unreal.MaterialExpressionComponentMask,r="r" in mask,g="g" in mask,b="b" in mask,a="a" in mask); ML.connect_material_expressions(c,o,q,""); g.out(q,"",prop)
        else: g.out(c,o,prop)
    done(m); return m
UV=lambda g:("UV",g.n(unreal.MaterialExpressionTextureCoordinate))
TM=lambda g:("Time",g.n(unreal.MaterialExpressionTime))
CD=lambda g,i=0:("CD",g.n(unreal.MaterialExpressionPerInstanceCustomData,data_index=i,const_default_value=1.0))
TX=lambda g,n="T_Noise":("TX",g.tex("Tex",T(n),LIN))
EM,OP=MP.MP_EMISSIVE_COLOR,MP.MP_OPACITY
if not only or "mat" in only:
    M=surface()
    def s(name,t,**k): return inst(name,M,Color=T(f"T_{t}_C"),Normal=T(f"T_{t}_N"),Mask=T(f"T_{t}_M"),**k)
    s("M_Brick","Brick",Tint=(.62,.52,.48,1)); s("M_BrickDark","Brick",Tint=(.3,.27,.27,1),Flat=.5); s("M_BrickPale","Brick",Tint=(.95,.9,.8,1),Flat=.55)
    s("M_Plaster","Plaster",Tint=(.62,.57,.48,1),Grime=.85); s("M_PlasterGreen","Plaster",Tint=(.3,.4,.34,1),Grime=.85); s("M_PlasterRed","Plaster",Tint=(.42,.22,.18,1),Grime=.85); s("M_PlasterIn","Plaster",Tint=(.5,.5,.4,1),Wet=0,Grime=.7)
    s("M_Concrete","Concrete",Tint=(.6,.6,.58,1)); s("M_Trim","Concrete",Tint=(.78,.74,.66,1),Grime=.75); s("M_ConcreteIn","Concrete",Tint=(.45,.43,.4,1),Wet=0)
    s("M_Asphalt","Asphalt",Tint=(.62,.64,.7,1),Wet=1,Puddle=1,Grime=.2); s("M_Paving","Paving",Tint=(.62,.6,.58,1),Wet=1,Puddle=.85,Grime=.35)
    s("M_Cobble","Paving",Tint=(.4,.4,.42,1),Wet=1,Puddle=1,Grime=.5,Tile=2)
    s("M_Metal","Metal",Tint=(.18,.19,.2,1),Flat=.6); s("M_MetalGreen","Metal",Tint=(.1,.17,.14,1),Flat=.8); s("M_MetalRed","Metal",Tint=(.3,.05,.035,1),Flat=.9); s("M_MetalIn","Metal",Tint=(.4,.4,.38,1),Flat=.6,Wet=0)
    s("M_MetalYellow","Metal",Tint=(.62,.4,.04,1),Flat=.9)
    s("M_Rust","Rust",Wet=.6); s("M_Wood","Wood",Tint=(.6,.5,.42,1)); s("M_WoodDark","Wood",Tint=(.24,.17,.13,1)); s("M_WoodIn","Wood",Tint=(.55,.4,.3,1),Wet=0,Grime=.4); s("M_Roof","Roof",Tint=(.45,.45,.5,1))
    s("M_Cloth","Cloth",Tint=(.3,.3,.3,1)); s("M_Bag","Cloth",Tint=(.016,.016,.019,1),Flat=1,RoughScale=.75,Wet=.55,Tile=.7); s("M_Card","Wood",Tint=(.75,.6,.42,1),Flat=.3,Bump=.3)
    s("M_Sand","Cloth",Tint=(.55,.47,.34,1),Grime=.7)
    s("M_Brass","Metal",Tint=(1.3,.85,.35,1),Flat=.9,MetalSet=1,Wet=0,Grime=0,RoughScale=.7); s("M_ShellRed","Metal",Tint=(.22,.03,.022,1),Flat=.9,MetalSet=0,Wet=0,Grime=0)
    s("M_GunMetal","Metal",Tint=(.13,.135,.15,1),Flat=.9,MetalSet=1,Wet=.25,Grime=.25,RoughScale=.85,Tile=5,Bump=.35); s("M_GunWood","Wood",Tint=(.10,.055,.033,1),Wet=.25,Grime=.35,RoughScale=.8,Tile=2)
    s("M_GunFrame","Metal",Tint=(.05,.052,.055,1),Flat=1,MetalSet=.1,Wet=.2,Grime=.2,RoughScale=.9,Tile=8,Bump=.4); s("M_SightDot","Plaster",Tint=(1.6,1.5,1.2,1),Flat=1,Wet=0,Grime=0,Bump=0)
    s("M_GunGrip","Cloth",Tint=(.05,.05,.052,1),Flat=1,MetalSet=0,Wet=.1,Grime=.2,Tile=3)
    s("M_PlayerArms","Cloth",Tint=(.011,.012,.014,1),Flat=.6,MetalSet=0,Wet=.1,Grime=.2,Tile=5)
    s("M_Rubber","Cloth",Tint=(.04,.04,.04,1),Flat=1,Tile=.4); s("M_Plastic","Plaster",Tint=(.35,.34,.3,1),Bump=.2,RoughScale=.6)
    s("M_Tile","Paving",Tint=(.5,.5,.46,1),Wet=.25,Grime=.5,Tile=1.5)
    p("surfaces")
if not only or "fx" in only or "mat" in only:
    # lamp cone: soft edges by fresnel, fades downwards
    simple("M_LightCone",r'''
float3 N=normalize(Parameters.TangentToWorld[2]);float3 V=normalize(Parameters.CameraVector);
float f=pow(saturate(abs(dot(N.xy/max(length(N.xy),.001),V.xy/max(length(V.xy),.001)))),2.2);
float d=pow(saturate(1-UV.y),1.7);
float n=Texture2DSample(TX,TXSampler,UV*float2(1,.4)+Time*float2(.01,.02)).r;
float a=f*d*(.5+n)*Level*Power;
return float4(Col.rgb*a,a);''',lambda g:[UV(g),TM(g),TX(g),("Level",g.scalar("Level",1)),("Power",g.scalar("Power",.05)),("Col",g.vec("Col",(1,.72,.4,1)))],BM.BLEND_ADDITIVE,[("","rgb",EM),("","a",OP)],two_sided=True)
    simple("M_Bulb","return float4(Col.rgb*Level*Power,1);",lambda g:[("Level",g.scalar("Level",1)),("Power",g.scalar("Power",30)),("Col",g.vec("Col",(1,.7,.38,1)))],BM.BLEND_OPAQUE,[("","rgb",EM)])
    simple("M_Rain",r'''
float2 uv=float2(UV.x*.62+CD*7.3,UV.y*.9+CD*3.1-Time*(1.5+CD*.4));
float4 a=Texture2DSample(TX,TXSampler,uv);
float4 b=Texture2DSample(TX,TXSampler,float2(UV.x*.8+CD*2.7,UV.y*1.3-Time*2.1+CD));
float s=a.r*.75+b.g*.45;
float3 W=LWCHackToFloat(GetWorldPosition(Parameters));float dist=length(W-LWCHackToFloat(ResolvedView.WorldCameraOrigin));
float e=smoothstep(0,.15,UV.x)*smoothstep(1,.85,UV.x)*smoothstep(0,.05,UV.y)*smoothstep(1,.9,UV.y);
float k=s*e*smoothstep(40,200,dist)*lerp(1,.45,smoothstep(600,2500,dist))*Power;
return float4(float3(.55,.66,.82)*k,k);''',lambda g:[UV(g),TM(g),CD(g),TX(g,"T_RainStreaks"),("Power",g.scalar("Power",.55))],BM.BLEND_ADDITIVE,[("","rgb",EM),("","a",OP)],two_sided=True,used_with_instanced_static_meshes=True)
    simple("M_RainSplash",r'''
float t=frac(Time*(1.5+CD*.7)+CD*13.7);
float2 d=(UV-.5)*2;float l=length(d);
float ring=exp(-pow((l-t*.9)*14,2))*(1-t);
float core=exp(-l*l*40)*smoothstep(.25,0,t)*2;
float k=(ring+core)*.34;
return float4(float3(.6,.7,.85)*k,k);''',lambda g:[UV(g),TM(g),CD(g)],BM.BLEND_ADDITIVE,[("","rgb",EM),("","a",OP)],used_with_instanced_static_meshes=True)
    simple("M_RainDrip",'''
float t=Time*(1.1+CD*.5)+CD*17;float k=0;
for(int i=0;i<3;i++){float y=frac(t+i*.37+CD*i);y*=y;float d=(UV.y-y);k=max(k,exp(-pow((UV.x-.5)*9,2))*smoothstep(-.035,0,d)*smoothstep(.004,0,d));}
k*=.9;return float4(float3(.6,.7,.85)*k,k);''',lambda g:[UV(g),TM(g),CD(g)],BM.BLEND_ADDITIVE,[("","rgb",EM),("","a",OP)],two_sided=True,used_with_instanced_static_meshes=True)
    simple("M_FxSmoke","float4 t=Texture2DSample(TX,TXSampler,UV);float a=t.a*saturate(CD)*.5;return float4(float3(.16,.165,.18)*(.6+t.r*.6),a);",lambda g:[UV(g),CD(g),TX(g,"T_Puff")],BM.BLEND_TRANSLUCENT,[("","rgb",EM),("","a",OP)],two_sided=True,used_with_instanced_static_meshes=True)
    simple("M_FxBlood","float4 t=Texture2DSample(TX,TXSampler,UV);float a=saturate(t.a*1.3-(1-saturate(CD))*.5)*saturate(CD*1.5);return float4(float3(.085,.004,.003)*(.5+t.r),a);",lambda g:[UV(g),CD(g),TX(g,"T_Splat")],BM.BLEND_TRANSLUCENT,[("","rgb",EM),("","a",OP)],two_sided=True,used_with_instanced_static_meshes=True)
    simple("M_FxSpark","float2 d=abs(UV-.5)*2;float a=saturate(1-d.x)*saturate(1-d.y)*CD;return float4(float3(9,4,1.1)*a*a*4,a);",lambda g:[UV(g),CD(g)],BM.BLEND_ADDITIVE,[("","rgb",EM),("","a",OP)],two_sided=True,used_with_instanced_static_meshes=True)
    simple("M_MuzzleFlash","float4 t=Texture2DSample(TX,TXSampler,UV);float k=t.a*(.4+t.r);return float4(float3(1,.55,.18)*k*38,k);",lambda g:[UV(g),TX(g,"T_Flash")],BM.BLEND_ADDITIVE,[("","rgb",EM),("","a",OP)],two_sided=True)
    # glass and lit windows with a fake room behind
    def windows(g): return [UV(g),("TX",g.tex("Tex",T("T_Noise"),LIN)),("Lit",g.scalar("Lit",0)),("Col",g.vec("Col",(1,.6,.28,1))),("Level",g.scalar("Level",1))]
    simple("M_Window",r'''
float3 WP=LWCHackToFloat(GetWorldPosition(Parameters));
float2 q=float2(WP.x+WP.y,WP.z);
float4 n=Texture2DSample(TX,TXSampler,q*.0011);float4 m=Texture2DSample(TX,TXSampler,q*.009);
float2 uv=frac(UV);
float fold=.55+.45*sin(uv.x*70+sin(uv.y*6)*.6);
float cur=smoothstep(.26,.22,uv.x)+smoothstep(.74,.78,uv.x);
float shade=smoothstep(.1,.9,uv.y);
float3 room=Col.rgb*lerp(.35,1.15,1-shade)*(.6+n.r*.7);
float3 drape=Col.rgb*float3(.5,.32,.25)*fold*.5;
E=lerp(room,drape,saturate(cur))*Lit*Level*(1-m.g*.35);
float drops=smoothstep(.62,.8,m.g);
return float4(float3(.012,.014,.016)+m.r*.012,lerp(.05,.3,saturate(m.r*.8+drops*.3)));''',windows,BM.BLEND_OPAQUE,[("","rgb",MP.MP_BASE_COLOR),("","a",MP.MP_ROUGHNESS),("E","",EM)],SM.MSM_DEFAULT_LIT,(("E",3),))
    W_=E.load_asset(R+"/Materials/M_Window"); inst("M_WindowWarm",W_,Lit=1.6,Col=(1,.52,.2,1)); inst("M_WindowCold",W_,Lit=.7,Col=(.35,.6,.75,1)); inst("M_WindowRed",W_,Lit=.9,Col=(1,.12,.07,1))
    # real see-through shop glass
    simple("M_ShopGlass","float3 WP=LWCHackToFloat(GetWorldPosition(Parameters));float4 n=Texture2DSample(TX,TXSampler,float2(WP.x+WP.y,WP.z)*.006);float a=.07+smoothstep(.55,.8,n.r)*.22;return float4(float3(.05,.055,.06),a);",lambda g:[TX(g)],BM.BLEND_TRANSLUCENT,[("","rgb",EM),("","a",OP)],two_sided=True)
    sg=mat("M_Sign",two_sided=True); g=G(sg)
    c=g.hlsl(r'''float3 WP=LWCHackToFloat(GetWorldPosition(Parameters));
float4 t=Texture2DSample(TX,TXSampler,UV);float4 n=Texture2DSample(TY,TYSampler,float2(WP.x+WP.y,WP.z)*.004);
float d=smoothstep(.35,.75,n.r*.7+n.g*.4);E=t.rgb*t.rgb*Glow*Level*lerp(1,.35,d);return t.rgb*lerp(.8,.2,d);''',[UV(g),("TX",g.tex("Tex",T("T_Signs"),ST.SAMPLERTYPE_COLOR)),("TY",g.tex("Noise",T("T_Noise"),LIN)),("Glow",g.scalar("Glow",0)),("Level",g.scalar("Level",1))],3,(("E",3),))
    ML.connect_material_property(c,"",MP.MP_BASE_COLOR); g.out(c,"E",EM); r=g.n(unreal.MaterialExpressionConstant,r=.45); g.out(r,"",MP.MP_ROUGHNESS); done(sg)
    inst("M_SignGlow",sg,Glow=9.0)
    # decals
    DL=dict(material_domain=unreal.MaterialDomain.MD_DEFERRED_DECAL)
    def decal(name,code,tex,rough,normal=False):
        m=mat(name,blend_mode=BM.BLEND_TRANSLUCENT,**DL); g=G(m); c=g.hlsl(code,[UV(g),TX(g,tex)],4)
        for mk,prop in (("rgb",MP.MP_BASE_COLOR),("a",OP)):
            q=g.n(unreal.MaterialExpressionComponentMask,r="r" in mk,g="g" in mk,b="b" in mk,a="a" in mk); ML.connect_material_expressions(c,"",q,""); g.out(q,"",prop)
        r=g.n(unreal.MaterialExpressionConstant,r=rough); g.out(r,"",MP.MP_ROUGHNESS); done(m)
    decal("M_DecalBlood","float4 t=Texture2DSample(TX,TXSampler,UV);return float4(float3(.018,.0016,.0012)*(.4+t.r),saturate(t.a*1.2));","T_Splat",.16)
    decal("M_DecalBullet","float4 t=Texture2DSample(TX,TXSampler,UV);return float4(t.rrr*.18,t.a);","T_Hole",.8)
    decal("M_DecalGrime","float4 t=Texture2DSample(TX,TXSampler,UV);return float4(float3(.012,.01,.008),t.a*.85);","T_Grime",.5)
    decal("M_DecalLitter","float4 t=Texture2DSample(TX,TXSampler,UV);return float4(t.rgb*.5,t.a);","T_Litter",.55)
    p("fx mats")
p("done")
if "extra" in only or not only:
    M=E.load_asset(R+"/Materials/M_Master"); inst("M_RoadPaint",M,Color=T("T_Asphalt_C"),Normal=T("T_Asphalt_N"),Mask=T("T_Asphalt_M"),Tint=(3.2,3.1,2.8,1),Flat=.8,Wet=1.0,Puddle=1.0,Grime=.3)
    if E.does_directory_exist("/Game/Vehicles"): p("leftover",E.list_assets("/Game/Vehicles",True)[:5])

if "extra" in only or not only:
    for n,t,g,tx in (("M_CarGrey",(.13,.14,.15,1),.75,"Metal"),("M_CarBlue",(.05,.09,.17,1),.8,"Metal"),("M_CarRust",(.75,.6,.5,1),.7,"Rust"),("M_CarOlive",(.045,.05,.03,1),.95,"Rust"),("M_CarOld",(.17,.18,.11,1),.9,"Metal")):
        inst(n,M,Color=T(f"T_{tx}_C"),Normal=T(f"T_{tx}_N"),Mask=T(f"T_{tx}_M"),Tint=t,Flat=.8 if tx=="Metal" else .1,MetalSet=.35,Wet=.9,Grime=g,RoughScale=.75,Bump=.25,Tile=1.5,GrimeTop=45)
def skel(name,code,tex,params,props=(("Nrm",MP.MP_NORMAL),),blend=BM.BLEND_OPAQUE,shading=SM.MSM_DEFAULT_LIT,**k):
    m=mat(name,used_with_skeletal_mesh=True,blend_mode=blend,shading_model=shading,**k); g=G(m)
    I=[("UV",g.n(unreal.MaterialExpressionTextureCoordinate)),("VC",g.n(unreal.MaterialExpressionVertexColor)),("TC",g.tex("Color",T(f"T_{tex}_C"),ST.SAMPLERTYPE_COLOR)),("TN",g.tex("Normal",T(f"T_{tex}_N"),ST.SAMPLERTYPE_NORMAL)),("TX",g.tex("Noise",T("T_Noise"),LIN))]
    for n,v in params: I.append((n,g.vec(n,v) if isinstance(v,tuple) else g.scalar(n,v)))
    c=g.hlsl(code,I,3,(("Nrm",3),("Ro",1),("Me",1),("Op",1))); ML.connect_material_property(c,"",MP.MP_BASE_COLOR)
    g.out(c,"Nrm",MP.MP_NORMAL); g.out(c,"Ro",MP.MP_ROUGHNESS); g.out(c,"Me",MP.MP_METALLIC)
    if blend==BM.BLEND_MASKED: g.out(c,"Op",MP.MP_OPACITY_MASK)
    done(m); return m
if "zom" in only or not only:
    sk=skel("M_ZSkin",r'''
float2 uv=UV*Tile;
float4 C=Texture2DSample(TC,TCSampler,uv);float2 nr=(Texture2DSample(TN,TNSampler,uv).rg*2-1)*Bump;
float4 a=Texture2DSample(TX,TXSampler,UV*3.1);float4 b=Texture2DSample(TX,TXSampler,UV*9.3+.3);
float g=dot(C.rgb,float3(.35,.5,.15));
float3 col=lerp(g.xxx,C.rgb,.35)*Tint.rgb*.95;
col=lerp(col,col*float3(.62,.55,.75),saturate(VC.b*.8+a.r*.5-.45));
col=lerp(col,col*float3(1.1,1.05,.6),smoothstep(.45,.8,a.r)*.5);
float vein=smoothstep(.72,.93,b.b)*smoothstep(.35,.7,a.r+VC.b*.3);
col=lerp(col,float3(.055,.045,.075),vein*.5);
col*=lerp(float3(1,1,1),float3(.11,.075,.08),saturate(VC.g*(.95+a.g*.6)));
float bl=saturate(smoothstep(.34,.72,VC.r*(.35+1.15*b.r)+VC.r*VC.r*.12))*(.72+.28*a.g);
float3 blood=lerp(float3(.040,.0035,.0025),float3(.009,.0025,.002),b.g);
col=lerp(col,blood,bl*.93);
Nrm=normalize(float3(nr*(1+bl),1));
Ro=lerp(lerp(.5,.3,b.r*Wet),.2+b.g*.25,bl);Me=0;Op=1;
return col;''',"Flesh",[("Tint",(.55,.53,.46,1)),("Tile",4.0),("Bump",1.1),("Wet",1.0)])
    for i,t in ((1,(.50,.50,.43,1)),(2,(.60,.57,.53,1)),(3,(.46,.43,.34,1)),(4,(.47,.51,.47,1))): inst(f"M_ZSkin_{i}",sk,Tint=t)
    cl=skel("M_ZCloth",r'''
float2 uv=UV*Tile;
float4 C=Texture2DSample(TC,TCSampler,uv);float2 nr=(Texture2DSample(TN,TNSampler,uv).rg*2-1)*Bump;
float4 a=Texture2DSample(TX,TXSampler,UV*2.3);float4 b=Texture2DSample(TX,TXSampler,UV*8.1+.3);
float g=dot(C.rgb,float3(.35,.5,.15));
float3 base=Tint.rgb;
float2 p=abs(frac(UV*Plaid.x)-.5);base=lerp(base,base*float3(.25,.2,.25),step(.25,p.x)*.5*Plaid.y+step(.25,p.y)*.5*Plaid.y);
float3 col=base*(.45+g*1.5)*lerp(.65,1.2,a.r);
col=lerp(col,float3(.022,.017,.011),saturate(VC.g*(.35+a.g*.8))*.8);
float bl=smoothstep(.34,.66,VC.r*(.4+1.1*b.r));
col=lerp(col,lerp(float3(.034,.0035,.003),float3(.009,.003,.0025),saturate(a.g*.7+b.g*.6)),bl*(.6+.35*b.b));
float2 fu=UV*float2(3.1,7.3);float e=.006;float h0=Texture2DSampleLevel(TX,TXSampler,fu+a.r*.05,2).r;float hx=Texture2DSampleLevel(TX,TXSampler,fu+float2(e*3,0)+a.r*.05,2).r;float hy=Texture2DSampleLevel(TX,TXSampler,fu+float2(0,e*3)+a.r*.05,2).r;
nr+=float2(h0-hx,h0-hy)*Fold;col*=lerp(.55,1.12,smoothstep(.25,.65,h0));
Nrm=normalize(float3(nr,1));Ro=lerp(.78,.42,saturate(bl+Wet*a.r));Me=0;
Op=1-step(.60,VC.b*.9+b.r*.28+a.g*.22);
if(!Parameters.TwoSidedSign>0){}
return col*.62;''',"Cloth",[("Tint",(.2,.2,.2,1)),("Plaid",(8,0,0,0)),("Tile",7.0),("Bump",.9),("Wet",.6),("Fold",2.0)],blend=BM.BLEND_MASKED,two_sided=True)
    for n,t,pl in (("M_ZShirtGrey",(.085,.088,.092,1),0),("M_ZJacketOlive",(.065,.07,.04,1),0),("M_ZJeans",(.035,.05,.085,1),0),("M_ZShirtWhite",(.17,.16,.135,1),0),("M_ZTrousers",(.035,.033,.033,1),0),("M_ZShirtRed",(.2,.035,.028,1),1.6),("M_ZJacketOrange",(.21,.055,.009,1),0),("M_ZCap",(.022,.022,.028,1),0),("M_ZShoe",(.028,.022,.018,1),0)): inst(n,cl,Tint=t,Plaid=(9,pl,0,0))
    skel("M_ZEye",r'''float2 d=UV-.5;float l=length(d);float4 a=Texture2DSample(TX,TXSampler,UV*2.1);
float3 col=lerp(float3(.50,.47,.40),float3(.30,.05,.035),smoothstep(.16,.5,l)*.8*a.b+smoothstep(.2,.5,l)*.25);
float iris=smoothstep(.17,.145,l);col=lerp(col,float3(.42,.46,.46)*(.7+.5*a.r),iris);col=lerp(col,float3(.25,.28,.29),smoothstep(.06,.04,l));col=lerp(col,col*.45,smoothstep(.02,.0,abs(l-.15)));
Nrm=float3(0,0,1);Ro=.12;Me=0;Op=1;return col;''',"Flesh",[("Tint",(1,1,1,1))])
    skel("M_ZTeeth",r'''float4 a=Texture2DSample(TX,TXSampler,UV*5);float3 col=lerp(float3(.30,.24,.13),float3(.10,.045,.02),a.r);col=lerp(col,float3(.05,.006,.004),smoothstep(.3,.6,VC.r*(.3+a.g)));Nrm=float3(0,0,1);Ro=.25;Me=0;Op=1;return col;''',"Flesh",[("Tint",(1,1,1,1))])
    skel("M_ZHair",r'''float4 a=Texture2DSample(TX,TXSampler,float2(UV.x*1.7+VC.r*9,UV.y*.12+VC.r));float e=abs(UV.x-.5)*2;
Nrm=normalize(float3((a.g-.5)*1.5,0,1));Ro=.5;Me=0;Op=step(e+UV.y*.55,.5+a.g*.9);return Tint.rgb*(.5+a.g);''',"Cloth",[("Tint",(.018,.013,.009,1))],blend=BM.BLEND_MASKED,two_sided=True)
    p("zombie mats")
