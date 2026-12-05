#!/usr/bin/env python3
"""v11 experimental: corrected native mesh links, bounded yaw, no tiny scales.
Run after the v10 prepare/build/verify sequence. Output is not hardware certified.
"""
import hashlib
import json
import math
import pathlib
import struct
import subprocess
import sys
import wave

root, tools = map(pathlib.Path, sys.argv[1:3])
root, tools = root.resolve(), tools.resolve()
sys.path.insert(0, str(tools))
import gltflib
import main as pycgfx
from cgfx.sobj import BillboardMode
from cgfx.canm import (FloatAnimationCurve, FloatSegment, StepLinear64Key,
                       InterpolationType, QuantizationType, RepeatMethod)
model_path=root/"Laura_banner_animated.glb"
cue_path=root/"cues.json"
cue=json.loads(cue_path.read_text())
assert cue["letters"][-1]["frame_60fps"]==88
assert (root/"build/validation.json").is_file(), "Run v10 validation first"
base_cgfx=(root/"build/banner.cgfx").read_bytes()
base_bin=(root/"build/banner.bin").read_bytes()
wav=root/"banner.wav"
audio_hash=hashlib.sha256(wav.read_bytes()).hexdigest()
raw=model_path.read_bytes()
n,tag=struct.unpack_from("<I4s",raw,12)
assert tag==b"JSON" and raw[24+n:28+n]==b"BIN\0"
g=json.loads(raw[20:20+n])
buf=bytearray(raw[28+n:])
assert len(g["nodes"])==8 and len(g["meshes"])==7
assert g["nodes"][0]["name"]=="COMMON" and not g.get("skins")
assert all(m.get("alphaMode","OPAQUE")=="OPAQUE" for m in g["materials"])
anim=g["animations"][0]
times=[x["frame_60fps"]/60 for x in cue["letters"]]
last=times[-1]
period=12
cycles=15
end=last+period*cycles
hidden_z=-1.6

def read(idx):
    a=g["accessors"][idx]; v=g["bufferViews"][a["bufferView"]]
    width={"SCALAR":1,"VEC3":3,"VEC4":4}[a["type"]]
    assert a["componentType"]==5126 and not v.get("byteStride")
    return list(struct.unpack_from("<"+"f"*(a["count"]*width),buf,v.get("byteOffset",0)+a.get("byteOffset",0)))

def append(values,kind):
    width={"SCALAR":1,"VEC3":3,"VEC4":4}[kind]
    assert len(values)%width==0 and all(math.isfinite(x) for x in values)
    while len(buf)%4: buf.append(0)
    data=struct.pack("<"+"f"*len(values),*values)
    view=len(g["bufferViews"])
    g["bufferViews"].append({"buffer":0,"byteOffset":len(buf),"byteLength":len(data)})
    buf.extend(data)
    a={"bufferView":view,"componentType":5126,"count":len(values)//width,"type":kind}
    if kind=="SCALAR": a.update(min=[min(values)],max=[max(values)])
    g["accessors"].append(a)
    return len(g["accessors"])-1

def channel(node,path,ts,vs,kind="VEC3",interpolation="STEP"):
    assert all(a<b for a,b in zip(ts,ts[1:]))
    idx=len(anim["samplers"])
    anim["samplers"].append({"input":append(ts,"SCALAR"),"output":append(vs,kind),"interpolation":interpolation})
    anim["channels"].append({"sampler":idx,"target":{"node":node,"path":path}})

# Preserve exact positions from v10. Hide behind the opaque paper instead of
# scaling to 0.0001, which has caused freezes in other real HOME Menu banners.
cursor_channel=next(c for c in anim["channels"] if c["target"]=={"node":7,"path":"translation"})
cursor_values=read(anim["samplers"][cursor_channel["sampler"]]["output"])
assert len(cursor_values)==21
anim["channels"]=[]; anim["samplers"]=[]
for i,t in enumerate(times,2):
    node=g["nodes"][i]
    x,y,z=node["translation"]
    mesh=g["meshes"][node["mesh"]]
    assert all(g["accessors"][p["attributes"]["POSITION"]]["max"][2]+hidden_z<-.2 for p in mesh["primitives"])
    node["scale"]=[1,1,1]
    node["translation"]=[x,y,hidden_z]
    channel(i,"translation",[0,t,end],[x,y,hidden_z,x,y,z,x,y,z])
cursor=g["nodes"][7]
assert all(g["accessors"][p["attributes"]["POSITION"]]["max"][2]+hidden_z<-.2 for p in g["meshes"][cursor["mesh"]]["primitives"])
channel(7,"translation",[0,*times,end],cursor_values)
# Explicit reserved world node; billboard parent is separate from the
# animated local pivot so billboarding cannot overwrite its yaw directly.
common=g["nodes"][0]
children=common["children"][:]
world=len(g["nodes"]);g["nodes"].append({"name":"world"})
facing=len(g["nodes"]);g["nodes"].append({"name":"name"})
pivot=len(g["nodes"]);g["nodes"].append({"name":"LauraSway","children":children})
common["children"]=[world,facing]
g["nodes"][facing]["children"]=[pivot]
# Eight keys per cycle; no frame-by-frame rotation or extra mesh geometry.
ts=[0]+[last+i*period/8 for i in range(cycles*8+1)]
values=[]
for t in ts:
    a=0 if t<=last else math.radians(20)*math.sin(2*math.pi*(t-last)/period)
    values.extend([0,math.sin(a/2),0,math.cos(a/2)])
channel(pivot,"rotation",ts,values,"VEC4","LINEAR")
g["asset"]["generator"]="Laura v11 experimental"
g["buffers"][0]["byteLength"]=len(buf)
meta=json.dumps(g,separators=(",",":")).encode()
meta+=b" "*((-len(meta))%4)
buf+=b"\0"*((-len(buf))%4)
model_path.write_bytes(struct.pack("<4sII",b"glTF",2,28+len(meta)+len(buf))+struct.pack("<I4s",len(meta),b"JSON")+meta+struct.pack("<I4s",len(buf),b"BIN\0")+buf)

# Reuse v05 material corrections and v10 one-shot flag; explicitly bind each
# rigid mesh to its real node. The converter's defaults leave these blank.
native=pycgfx.convert_gltf(gltflib.GLTF.load(str(model_path),load_file_resources=True))
m=native.data.models["COMMON"]
bones=m.skeleton.bones
bones["COMMON"].billboard_mode=BillboardMode.Off if hasattr(BillboardMode,"Off") else 0
bones["name"].billboard_mode=BillboardMode.YAxial
bones.dict.regenerate()
bone_names=list(bones)
links=[]
for mesh in m.meshes.data.contents:
    shape=m.shapes.data.contents[mesh.shape_index]
    ps=shape.primitive_sets.data.contents
    assert len(ps)==1 and ps[0].skinning_mode==0
    refs=ps[0].related_bones.data.contents
    assert len(refs)==1 and 0<=refs[0]<len(bone_names)
    name=bone_names[refs[0]]
    mesh.mesh_node_name=name
    links.append(name)
assert len(links)==7 and set(links)=={g["nodes"][i]["name"] for i in children}
a=native.data.skeletal_animations["COMMON"]
assert not a.looping
assert abs(a.frame_size-end*60)<.01
assert a.member_animations_data["LauraSway"] is not None
# One short native repeating Z curve for blinking. X/Y keep their original
# clamped typing curves. Start visible; blink at 0.4 s; finish visible after
# exactly 225 complete blink periods in 180 seconds.
c=a.member_animations_data["Cursor"]
z=cursor_values[2]
assert all(abs(cursor_values[i]-z)<1e-6 for i in range(2,len(cursor_values),3))
blink=FloatAnimationCurve()
blink.start_frame=88
blink.end_frame=136
blink.pre_repeat_method=RepeatMethod.Clamp
blink.post_repeat_method=RepeatMethod.Repeat
seg=FloatSegment()
seg.start_frame=88
seg.end_frame=136
seg.interpolation=InterpolationType.Nearest
seg.quantization=QuantizationType.StepLinear64
seg.keys=[StepLinear64Key(88,z),StepLinear64Key(112,hidden_z),StepLinear64Key(136,z)]
blink.segments.append(seg)
c.pos_z=blink

def check_dict(info,label):
    nodes=info.dict.nodes
    def ref(i): return math.inf if i==0 else nodes[i].refbit
    for entry in nodes[1:]:
        current,nxt=0,nodes[0].left_index
        steps=0
        while ref(current)>ref(nxt):
            current=nxt
            i=nodes[current].refbit
            data=entry.name.encode()
            bit=i//8<len(data) and (data[i//8]>>(i&7))&1
            nxt=nodes[current].right_index if bit else nodes[current].left_index
            assert 0<=nxt<len(nodes)
            steps+=1
            assert steps<=len(nodes)
        assert nodes[nxt] is entry,(label,entry.name)
tables={"models":native.data.models,"textures":native.data.textures,
        "lights":native.data.lights,"scenes":native.data.scenes,
        "animations":native.data.skeletal_animations,"bones":bones,
        "materials":m.materials,"animation groups":m.animation_group_descriptions,
        "animation members":a.member_animations_data}
for name,info in tables.items(): check_dict(info,name)
for name in m.animation_group_descriptions:
    check_dict(m.animation_group_descriptions[name].members,name)
data=pycgfx.write(native)
assert data[:4]==b"CGFX" and len(data)<=0x80000
assert all((x+"\0").encode() in data for x in links)
out=root/"build/banner.cgfx"
out.write_bytes(data)
banner=root/"build/banner.bin"
tmp=root/"build/banner_v11.tmp"
subprocess.run([sys.argv[3],"makebanner","-ci",str(out),"-a",str(wav),"-o",str(tmp)],check=True)
new=tmp.read_bytes()
assert new[:4]==base_bin[:4]==b"CBMD"
old_off=struct.unpack_from("<I",base_bin,0x84)[0]
new_off=struct.unpack_from("<I",new,0x84)[0]
assert base_bin[old_off:old_off+4]==new[new_off:new_off+4]==b"CWAV"
assert base_bin[old_off:]==new[new_off:]
assert hashlib.sha256(wav.read_bytes()).hexdigest()==audio_hash
with wave.open(str(wav)) as w:
    assert w.getnchannels()==2 and w.getnframes()/w.getframerate()<=3
tmp.replace(banner)
cue.update(duration_seconds=end,idle_cycles=cycles,idle_period_seconds=period,sway_degrees=20,cursor_blink_half_period_seconds=.4)
cue["note"]+=" v11 experimental: rigid translation hide; explicit mesh links; 15 sparse yaw cycles; native repeating Z blink."
cue_path.write_text(json.dumps(cue,indent=2)+"\n")
report={"hardware_tested":False,"cgfx_bytes":len(data),"baseline_cgfx_bytes":len(base_cgfx),
        "audio_cwav_identical":True,"mesh_links":links,"all_name_lookups_resolve":True,
        "near_zero_scale":False,"yaw_keys":len(ts),"yaw_degrees":20,"period_seconds":period,
        "idle_seconds":cycles*period,"looping":False,"blink_curve_repeat_experimental":True}
(root/"build/validation_v11.json").write_text(json.dumps(report,indent=2)+"\n")
print(json.dumps(report,indent=2))
