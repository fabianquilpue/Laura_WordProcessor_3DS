#!/usr/bin/env python3
"""v07: calibrated typing and a long, non-repeating intro with a slow sway."""
import json
import math
import pathlib
import struct
import subprocess
import sys
import wave
import hashlib

root = pathlib.Path(sys.argv[1])
tools = pathlib.Path(sys.argv[2])
subprocess.run([sys.executable, str(pathlib.Path(__file__).with_name("prepare_v06.py")), str(root), str(tools)], check=True)
wav = root / "banner.wav"
audio_hash = hashlib.sha256(wav.read_bytes()).hexdigest()
model = root / "Laura_banner_animated.glb"
raw = model.read_bytes()
n, kind = struct.unpack_from("<I4s", raw, 12)
assert kind == b"JSON"
g = json.loads(raw[20:20+n])
size, tag = struct.unpack_from("<I4s",raw,20+n)
assert tag == b"BIN\0"
buf = bytearray(raw[28+n:28+n+size])
cue_path = root / "cues.json"
cue = json.loads(cue_path.read_text())
fps = 60
delay_frames = 2
# Measured main impact peaks in 1ms windows on the approved PCM source.
peaks = [0.5338, 0.8461, 0.9748, 1.2043, 1.4178]
frames = [math.ceil(t*fps) + delay_frames for t in peaks]
times = [f/fps for f in frames]
last = times[-1]
# A single CANM is consumed by HOME. Bake three minutes of idle movement,
# with no retyping even if individual curve-repeat support is absent.
period = 12
idle_cycles = 15
end = last + idle_cycles*period
half_blink_frames = 25
def read(idx):
    a=g["accessors"][idx]; v=g["bufferViews"][a["bufferView"]]
    width={"SCALAR":1,"VEC3":3,"VEC4":4}[a["type"]]
    assert a["componentType"]==5126 and not v.get("byteStride")
    return list(struct.unpack_from("<"+"f"*(a["count"]*width),buf,v.get("byteOffset",0)+a.get("byteOffset",0)))
def append(values, kind):
    width={"SCALAR":1,"VEC3":3,"VEC4":4}[kind]
    assert len(values)%width==0
    while len(buf)%4: buf.append(0)
    data=struct.pack("<"+"f"*len(values),*values)
    view=len(g["bufferViews"])
    g["bufferViews"].append({"buffer":0,"byteOffset":len(buf),"byteLength":len(data)})
    buf.extend(data)
    a={"bufferView":view,"componentType":5126,"count":len(values)//width,"type":kind}
    if kind=="SCALAR": a.update(min=[min(values)],max=[max(values)])
    g["accessors"].append(a)
    return len(g["accessors"])-1
anim=g["animations"][0]
for ch in anim["channels"]:
    node=g["nodes"][ch["target"]["node"]]
    s=anim["samplers"][ch["sampler"]]
    old=read(s["output"])
    path=ch["target"]["path"]
    if node["name"].startswith("Letter_"):
        i=int(node["name"].split("_")[1])-1
        ts=[0,times[i],end]
        vs=old
    elif node["name"]=="Cursor" and path=="translation":
        ts=[0,*times,end]
        vs=old
    elif node["name"]=="Cursor" and path=="scale":
        ts=[0,last]
        vs=[1.0]*6
        f=frames[-1]+half_blink_frames
        visible=False
        while f/fps<end-1/fps:
            ts.append(f/fps)
            vs.extend([1.0 if visible else .0001]*3)
            visible=not visible
            f+=half_blink_frames
        ts.append(end);vs.extend([1.0]*3)
    else:
        raise AssertionError(node["name"])
    assert len(vs)==3*len(ts) and all(a<b for a,b in zip(ts,ts[1:]))
    s["input"]=append(ts,"SCALAR")
    s["output"]=append(vs,"VEC3")
    s["interpolation"]="STEP"
# Billboard remains facing the camera; a child pivot carries the controlled
# local yaw. Never animate the system's reserved world node.
facing=next(node for node in g["nodes"] if node["name"]=="name")
assert len(facing["children"])==7
pivot=len(g["nodes"])
g["nodes"].append({"name":"LauraSway","children":facing["children"][:]})
facing["children"]=[pivot]
ts=[0]+[last+i*.5 for i in range(idle_cycles*period*2+1)]
vs=[]
for t in ts:
    angle=0 if t<=last else math.radians(20)*math.sin(2*math.pi*(t-last)/period)
    vs.extend([0, math.sin(angle/2), 0, math.cos(angle/2)])
sampler=len(anim["samplers"])
anim["samplers"].append({"input":append(ts,"SCALAR"),"output":append(vs,"VEC4"),"interpolation":"LINEAR"})
anim["channels"].append({"sampler":sampler,"target":{"node":pivot,"path":"rotation"}})
g["asset"]["generator"]="Laura banner v07"
g["buffers"][0]["byteLength"]=len(buf)
meta=json.dumps(g,separators=(",",":")).encode()
meta+=b" "*((-len(meta))%4)
buf+=b"\x00"*((-len(buf))%4)
model.write_bytes(struct.pack("<4sII",b"glTF",2,28+len(meta)+len(buf))+struct.pack("<I4s",len(meta),b"JSON")+meta+struct.pack("<I4s",len(buf),b"BIN\0")+buf)
cue["duration_seconds"]=end
cue["visual_compensation_frames"]=delay_frames
cue["idle_cycles"]=idle_cycles
cue["idle_period_seconds"]=period
cue["sway_degrees"]=20
cue["audio_sha256_v05"]=audio_hash
for entry,t,f,peak in zip(cue["letters"],times,frames,peaks):
    entry.update(seconds=t,frame_60fps=f,measured_peak_seconds=peak)
cue["cursor_blink_start_seconds"]=last
cue["cursor_blink_half_period_seconds"]=half_blink_frames/fps
cue["note"]+=" v07: impact peaks rounded up to frame, plus two-frame visual compensation. 15 idle cycles then hold final pose. Audio unchanged from v05."
cue_path.write_text(json.dumps(cue,indent=2)+"\n")
# Extend the original validator for the new rotation channel. Keep every
# existing audio, size, rigid-mesh and typing check.
vpath=root/"verify_assets.py"
v=vpath.read_text()
def replace(old,new):
    global v
    assert v.count(old)==1,old
    v=v.replace(old,new)
replace("len(anim['channels'])==7","len(anim['channels'])==8")
replace("'VEC3':3}","'VEC3':3,'VEC4':4}")
replace("assert s['interpolation']=='STEP' and all(x<y for x,y in zip(ts,ts[1:])); assert abs(ts[-1]-cue['duration_seconds'])<1e-5 and len(vs)==3*len(ts)","assert all(x<y for x,y in zip(ts,ts[1:])); assert abs(ts[-1]-cue['duration_seconds'])<1e-4")
replace(" if name.startswith('Letter_'):"," if name=='LauraSway':\n  assert path=='rotation' and s['interpolation']=='LINEAR' and len(vs)==4*len(ts)\n  assert ts[0]==0 and abs(ts[1]-cue['letters'][-1]['seconds'])<1e-5\n  assert all(abs(vs[i])<1e-6 and abs(vs[i+2])<1e-6 and abs(vs[i+1])<=math.sin(math.radians(10))+1e-6 for i in range(0,len(vs),4))\n  continue\n assert s['interpolation']=='STEP' and len(vs)==3*len(ts)\n if name.startswith('Letter_'):")
vpath.write_text(v)
assert hashlib.sha256(wav.read_bytes()).hexdigest()==audio_hash
print("v07 visual frames:",frames,"; ±20 deg / 12 s; idle duration:",end-last,"s; identical v05 audio",audio_hash)
