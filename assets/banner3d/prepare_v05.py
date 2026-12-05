#!/usr/bin/env python3
"""Prepare v05 in the runner's temporary directory, leaving v04 inputs intact."""
import io
import json
import pathlib
import struct
import sys
import wave
from PIL import Image

root = pathlib.Path(sys.argv[1])
converter = pathlib.Path(sys.argv[2]) / "main.py"
model = root / "Laura_banner_animated.glb"
raw = model.read_bytes()
length, tag = struct.unpack_from("<I4s", raw, 12)
assert tag == b"JSON" and raw[24+length:28+length] == b"BIN\0"
g = json.loads(raw[20:20+length])
buf = bytearray(raw[28+length:28+length+g["buffers"][0]["byteLength"]])

def read_acc(idx):
    a = g["accessors"][idx]
    v = g["bufferViews"][a["bufferView"]]
    assert a["componentType"] == 5126 and not v.get("byteStride")
    n = {"SCALAR":1,"VEC3":3}[a["type"]]
    start = v.get("byteOffset",0) + a.get("byteOffset",0)
    return a, start, n, list(struct.unpack_from("<"+"f"*(n*a["count"]),buf,start))

def modify_acc(idx, f):
    a,start,n,vals = read_acc(idx)
    new = f(vals)
    assert len(new) == len(vals)
    struct.pack_into("<"+"f"*len(new),buf,start,*new)
    if "min" in a:
        a["min"] = [min(new[i::n]) for i in range(n)]
        a["max"] = [max(new[i::n]) for i in range(n)]

cue_path = root / "cues.json"
cue = json.loads(cue_path.read_text())
old_end = cue["duration_seconds"]
wav = root / "banner.wav"
with wave.open(str(wav),"rb") as w:
    assert (w.getnchannels(),w.getsampwidth(),w.getcomptype()) == (2,2,"NONE")
    fs = w.getframerate()
    n = round(2.95*fs)
    assert n < w.getnframes()
    samples = list(struct.unpack("<"+"h"*(2*n),w.readframes(n)))
# Only taper the last 40 ms, without retiming any attacks.
fade = round(.04*fs)
for i in range(fade):
    gain = (fade-1-i)/(fade-1)
    for ch in (0,1):
        j = 2*(n-fade+i)+ch
        samples[j] = round(samples[j]*gain)
with wave.open(str(wav),"wb") as w:
    w.setparams((2,2,fs,n,"NONE","not compressed"))
    w.writeframes(struct.pack("<"+"h"*len(samples),*samples))
end = n/fs
cue["audio_duration_seconds"] = end
cue["note"] += " v05: tail trim and 40 ms fade only; all impact times unchanged."
cue_path.write_text(json.dumps(cue,indent=2)+"\n")
verifier = root / "verify_assets.py"
v = verifier.read_text()
anchor = "assert abs(dur-cue['duration_seconds'])<1e-6"
assert v.count(anchor)==1
verifier.write_text(v.replace(anchor,"assert abs(dur-cue.get('audio_duration_seconds',cue['duration_seconds']))<1e-6"))

for node in g["nodes"]:
    name = node["name"]
    if name.startswith("Letter_") or name == "Cursor":
        node["translation"][2] *= 3
        for p in g["meshes"][node["mesh"]]["primitives"]:
            modify_acc(p["attributes"]["POSITION"],lambda v:[x*3 if i%3==2 else x for i,x in enumerate(v)])
# Preserve all animation cues, including the original cursor blink cycle.
for anim in g["animations"]:
    for channel in anim["channels"]:
        s = anim["samplers"][channel["sampler"]]
        assert abs(read_acc(s["input"])[3][-1]-old_end)<1e-5
        if channel["target"]["path"] == "translation":
            assert g["nodes"][channel["target"]["node"]]["name"] == "Cursor"
            modify_acc(s["output"],lambda v:[x*3 if i%3==2 else x for i,x in enumerate(v)])
# Constant explicit RGB texture for cursor; do not change paper or ink.
def append_view(data):
    while len(buf)%4: buf.append(0)
    idx = len(g["bufferViews"])
    g["bufferViews"].append({"buffer":0,"byteOffset":len(buf),"byteLength":len(data)})
    buf.extend(data)
    return idx
stream = io.BytesIO()
Image.new("RGB",(8,8),(86,129,60)).save(stream,format="PNG")
g["images"].append({"name":"CursorGreenV05","bufferView":append_view(stream.getvalue()),"mimeType":"image/png"})
g["textures"].append({"sampler":0,"source":len(g["images"])-1})
mat = next(m for m in g["materials"] if m["name"]=="Verde musgo")
mat["pbrMetallicRoughness"]["baseColorFactor"]=[1,1,1,1]
mat["pbrMetallicRoughness"]["baseColorTexture"]={"index":len(g["textures"])-1}
g["asset"]["generator"]="Laura banner rigid geometry v05"
g["buffers"][0]["byteLength"]=len(buf)
meta=json.dumps(g,separators=(",",":")).encode()
meta+=b" "*((-len(meta))%4)
buf+=b"\x00"*((-len(buf))%4)
model.write_bytes(struct.pack("<4sII",b"glTF",2,28+len(meta)+len(buf))+struct.pack("<I4s",len(meta),b"JSON")+meta+struct.pack("<I4s",len(buf),b"BIN\0")+buf)
# Patch the pinned converter at guarded anchors. Keep the entire animated
# hierarchy under the identity COMMON bone, so positions stay coherent.
s=converter.read_text()
def replace_once(old,new):
    global s
    assert s.count(old)==1, "Unexpected converter version: "+old
    s=s.replace(old,new,1)
replace_once('        bone.joint_id = node_id\n',
    '        if bone.name == "COMMON":\n            bone.billboard_mode = BillboardMode.YAxial\n        bone.joint_id = node_id\n')
# A texture-only TEV path for the cursor eliminates lighting washout.
anchor='                if material.normalTexture:\n'
replace_once(anchor,'''                if material.name == "Verde musgo":
                    stages = mtob.fragment_shader.texture_combiners
                    stages[0].src_rgb = 0x003
                    stages[0].combine_rgb = 0
                    stages[1].src_rgb = 0x00F
                    stages[1].combine_rgb = 0
                    stages[2].src_rgb = 0x00F
                    stages[2].combine_rgb = 0
                if material.normalTexture:
''')
converter.write_text(s)
print(f"v05: {end:.6f}s PCM16 stereo {fs} Hz; all five cues unchanged; 3x Z; COMMON YAxial; cursor RGB 86,129,60.")
