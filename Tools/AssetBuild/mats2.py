# second update: fire and scorch materials
def mats2():
    fl="float2 q=UV;q.y=1-q.y;float n=Texture2DSample(TX,TXSampler,float2(q.x*.55+Obj*.37,q.y*.45+Time*.62)).r*.6+Texture2DSample(TX,TXSampler,float2(q.x*1.3-Time*.06,q.y*.9+Time*1.05)).r*.4;"
    fl=fl.replace("q.y*.45+Time","(1-q.y)*.45+Time").replace("q.y*.9+Time","(1-q.y)*.9+Time")
    simple("M_Fire",fl+"float h=q.y;float w=abs(q.x-.5+(n-.5)*.35*h)*2;float a=saturate((1-w*(1.05+h*1.6))*1.5)*saturate(h*9);a*=saturate((n*1.75-h*1.12)*2.6);float3 c=lerp(float3(1,.16,.02),float3(1,.62,.2),saturate(a*1.2-h*.5));return float4(c*a*13,a);",
        lambda g:[UV(g),TX(g),TM(g),("Obj",g.scalar("Obj",.3))],BM.BLEND_ADDITIVE,[("","rgb",EM),("","a",OP)],two_sided=True)
    simple("M_FxFire","float4 t=Texture2DSample(TX,TXSampler,UV);float a=t.a*saturate(CD*1.3);float h=saturate(CD*t.r*1.7);return float4(lerp(float3(.10,.035,.015),lerp(float3(1.3,.2,.015),float3(5.5,1.9,.3),h*h),saturate(h*1.6)),a);",lambda g:[UV(g),CD(g),TX(g,"T_Puff")],BM.BLEND_TRANSLUCENT,[("","rgb",EM),("","a",OP)],two_sided=True,used_with_instanced_static_meshes=True)
    DL=dict(material_domain=unreal.MaterialDomain.MD_DEFERRED_DECAL); m=mat("M_DecalScorch",blend_mode=BM.BLEND_TRANSLUCENT,**DL); g=G(m)
    c=g.hlsl("float4 t=Texture2DSample(TX,TXSampler,UV);float d=length(UV-.5)*2;return float4(float3(.006,.005,.0045),saturate((1-d)*2.2)*saturate(.55+t.a*.7)*.93);",[UV(g),TX(g,"T_Splat")],4)
    for mk,prop in (("rgb",MP.MP_BASE_COLOR),("a",OP)): q=g.n(unreal.MaterialExpressionComponentMask,r="r" in mk,g="g" in mk,b="b" in mk,a="a" in mk); ML.connect_material_expressions(c,"",q,""); g.out(q,"",prop)
    r=g.n(unreal.MaterialExpressionConstant,r=.95); g.out(r,"",MP.MP_ROUGHNESS); done(m)
    # blood: thick drops, a fine mist, a splash, and what stays on things
    simple("M_FxBlood","float2 d=(UV-.5)*2;float r=length(d);float a=smoothstep(1,.55,r)*saturate(CD*2);float s=saturate(1-length(d-float2(-.25,-.3))*2.2);return float4(lerp(float3(.13,.004,.003),float3(.34,.014,.010),saturate(1-r)),a)+float4(s*s*.16*float3(1,.5,.45),0);",lambda g:[UV(g),CD(g)],BM.BLEND_TRANSLUCENT,[("","rgb",EM),("","a",OP)],two_sided=True,used_with_instanced_static_meshes=True)
    simple("M_FxMist","float4 t=Texture2DSample(TX,TXSampler,UV);float a=t.a*saturate(CD)*.72;return float4(float3(.27,.010,.007)*(.55+t.r*.6),a);",lambda g:[UV(g),CD(g),TX(g,"T_Puff")],BM.BLEND_TRANSLUCENT,[("","rgb",EM),("","a",OP)],two_sided=True,used_with_instanced_static_meshes=True)
    simple("M_FxSplash","float4 t=Texture2DSample(TX,TXSampler,UV);float a=saturate(t.a*1.5-(1-saturate(CD))*.8)*saturate(CD*2);return float4(float3(.30,.010,.007)*(.5+t.r),a);",lambda g:[UV(g),CD(g),TX(g,"T_Splat")],BM.BLEND_TRANSLUCENT,[("","rgb",EM),("","a",OP)],two_sided=True,used_with_instanced_static_meshes=True)
    def dec(name,code,rough):
        m=mat(name,blend_mode=BM.BLEND_TRANSLUCENT,**DL); g=G(m); c=g.hlsl(code,[UV(g),TX(g,"T_Splat")],4)
        for mk,prop in (("rgb",MP.MP_BASE_COLOR),("a",OP)): q=g.n(unreal.MaterialExpressionComponentMask,r="r" in mk,g="g" in mk,b="b" in mk,a="a" in mk); ML.connect_material_expressions(c,"",q,""); g.out(q,"",prop)
        r=g.n(unreal.MaterialExpressionConstant,r=rough); g.out(r,"",MP.MP_ROUGHNESS); done(m)
    dec("M_DecalBlood","float4 t=Texture2DSample(TX,TXSampler,UV);return float4(float3(.115,.0035,.0025)*(.45+t.r*.8),saturate(t.a*1.35)*.97);",.14)
    dec("M_DecalBloodPool","float4 t=Texture2DSample(TX,TXSampler,UV*.5+.25);float2 d=(UV-.5)*2;float an=atan2(d.y,d.x);float r=length(d)+.09*sin(an*3+1)+.06*sin(an*5+2.3)+.035*sin(an*11);float a=smoothstep(.86,.78,r);return float4(lerp(float3(.11,.003,.002),float3(.05,.0015,.001),smoothstep(.85,.35,r)),a*.98);",.05)
