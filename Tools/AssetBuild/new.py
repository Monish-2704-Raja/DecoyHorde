import sys,os; sys.path.insert(0,"/private/tmp/claude-501/s/084649044005/scratchpad")
from kit import *
import traceback,time
DO=os.environ.get("DO","snd,mat,mesh,bp,street,depot"); t0=time.time(); g0=globals()
def step(n,f):
    if n in DO.split(","):
        try: f(); p("OK",n,round(time.time()-t0))
        except Exception: p("FAIL",n,traceback.format_exc()[-1500:])
def snd():
    import glob
    fs=glob.glob(S+"/gen/wavnew/*.wav"); ts=[]
    for f in fs: t=unreal.AssetImportTask(); t.filename=f; t.destination_path=R+"/Sounds"; t.automated=True; t.replace_existing=True; t.save=False; ts.append(t)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(ts)
    for f in fs:
        n=os.path.basename(f)[:-4]; a=E.load_asset(f"{R}/Sounds/{n}")
        if not a: p("no snd",n); continue
        if "Loop" in n: a.set_editor_property("looping",True)
        E.save_loaded_asset(a,False)
def mat_():
    src=open(S+"/mats.py").read().split("# ---------- import\n")[0]; g={}; os.environ["ONLY"]="none"
    exec(compile(open(S+"/mats.py").read(),"mats","exec"),g); exec(open(S+"/mats2.py").read(),g); g["mats2"]()
def mesh():
    exec(open(S+"/kit2.py").read(),g0); rifle(); ammo(); yard()
def mesh3():
    exec(open(S+"/kit2.py").read(),g0); exec(open(S+"/kit3.py").read(),g0); storm(); camp()
def solid():
    for n in ("SportsCar/SM_SportsCar","SportsCar/SM_SportsCar_Glass","SportsCar/SM_SportsCar_Wheel","OffroadCar/SM_Offroad_Body","OffroadCar/SM_Offroad_Tire"):
        m=E.load_asset(R+"/Vehicles/"+n); b=m.get_editor_property("body_setup"); b.set_editor_property("collision_trace_flag",unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE); m.modify(); p(n,b.get_editor_property("collision_trace_flag"),E.save_loaded_asset(m,False))
def bp():
    solid(); D=lambda n:unreal.get_default_object(E.load_asset(f"{R}/Blueprints/{n}").generated_class())
    if not E.does_asset_exist(R+"/Blueprints/BP_DecoyRifle"): E.duplicate_asset(R+"/Blueprints/BP_DecoyShotgun",R+"/Blueprints/BP_DecoyRifle")
    def st(n,**k):
        d=D(n)
        for a,v in k.items():
            try: d.set_editor_property(a,v)
            except Exception as x: p("SET",n,a,str(x)[:160])
        unreal.BlueprintEditorLibrary.compile_blueprint(E.load_asset(f"{R}/Blueprints/{n}")); E.save_asset(f"{R}/Blueprints/{n}",False)
    st("BP_DecoyPistol",slot=1,kick=1.7)
    st("BP_DecoyShotgun",slot=2,kick=5.5)
    st("BP_DecoyRifle",slot=3,kick=.85,long_gun=True,heavy=False,magazine_size=30,spare_rounds=60,refire_rate=.1,firing_recoil=-.34,damage=32.0,pellets_per_shot=1,spread_half_angle=.55,bloom_per_shot=.32,bloom_max=2.6,full_auto=True,range=9000.0,reload_time=2.2,display_name="Rifle",mesh_name="SM_Rifle",muzzle_offset_local=V3(0,72,5.9),eject_offset_local=V3(2.2,11,6.5),fire_sound="S_RifleShot",reload_sound="S_RifleReload")
    if not E.does_asset_exist(R+"/Blueprints/BP_DecoyStorm"): E.duplicate_asset(R+"/Blueprints/BP_DecoyRifle",R+"/Blueprints/BP_DecoyStorm")
    st("BP_DecoyStorm",slot=4,kick=.75,long_gun=True,heavy=False,magazine_size=75,spare_rounds=150,refire_rate=.075,firing_recoil=-.26,damage=46.0,pierce=2,pellets_per_shot=1,spread_half_angle=.5,bloom_per_shot=.2,bloom_max=2.2,full_auto=True,range=11000.0,reload_time=2.9,display_name="Storm MG",mesh_name="SM_Storm",muzzle_offset_local=V3(0,78,5.3),eject_offset_local=V3(2.6,12,6.0),fire_sound="S_StormShot",reload_sound="S_StormReload")
    z=D("BP_DecoyZombie")
    for k in ("wander_speed","investigate_speed","chase_speed","notice_time","attack_windup","attack_interval","attack_damage","lose_radius","pack_alert_radius","search_time","stagger_time","sight_range","head_shot_multiplier"):
        try: p("zombie",k,z.get_editor_property(k))
        except Exception: pass
    r=D("BP_DecoyRifle"); p("rifle",[r.get_editor_property(k) for k in ("slot","magazine_size","refire_rate","full_auto","spread_half_angle","heavy","long_gun")])
step("snd",snd); step("mat",mat_); step("mesh",mesh); step("mesh3",mesh3); step("bp",bp)
step("street",lambda:exec(open(S+"/place.py").read(),g0)); step("depot",lambda:exec(open(S+"/depot.py").read(),g0)); step("camp",lambda:exec(open(S+"/camp.py").read(),g0))
