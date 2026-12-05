#!/usr/bin/env python3
"""v06: retain v05 art/audio; independent frontal hierarchy and one-shot CANM."""
import json
import pathlib
import struct
import subprocess
import sys

root = pathlib.Path(sys.argv[1])
tools = pathlib.Path(sys.argv[2])
subprocess.run([sys.executable, str(pathlib.Path(__file__).with_name("prepare_v05.py")), str(root), str(tools)], check=True)
model = root / "Laura_banner_animated.glb"
raw = model.read_bytes()
n, kind = struct.unpack_from("<I4s", raw, 12)
assert kind == b"JSON"
g = json.loads(raw[20:20+n])
size, tag = struct.unpack_from("<I4s",raw,20+n)
assert tag == b"BIN\0"
buf = raw[28+n:28+n+size]
# HOME Menu targets world for rotation. All visible meshes live instead under
# the independent identity-transform billboard called name.
scene = g["scenes"][g.get("scene",0)]
assert scene["nodes"] == [0] and g["nodes"][0]["name"] == "COMMON"
common = g["nodes"][0]
children = common["children"][:]
assert len(children)==7 and all("mesh" in g["nodes"][i] for i in children)
world_id = len(g["nodes"])
g["nodes"].append({"name":"world"})
name_id = len(g["nodes"])
g["nodes"].append({"name":"name","children":children})
common["children"] = [world_id,name_id]
g["asset"]["generator"] = "Laura banner rigid geometry v06"
# All original animated target indices and accessors remain unchanged.
meta = json.dumps(g,separators=(",",":")).encode()
meta += b" "*((-len(meta))%4)
model.write_bytes(struct.pack("<4sII",b"glTF",2,28+len(meta)+len(buf))+struct.pack("<I4s",len(meta),b"JSON")+meta+struct.pack("<I4s",len(buf),b"BIN\0")+buf)
# Patch the exact pinned converter: remove the previous COMMON billboard,
# use name, and serialize CANM.looping=False rather than its default True.
p = tools/"main.py"
s = p.read_text()
def replace_once(old,new):
    global s
    assert s.count(old)==1, "Unexpected converter anchor: "+old
    s=s.replace(old,new,1)
replace_once('if bone.name == "COMMON":','if bone.name == "name":')
replace_once('        skeletal_animation = CANM()\n','        skeletal_animation = CANM()\n        skeletal_animation.looping = False\n')
p.write_text(s)
cue_path = root/"cues.json"
cue=json.loads(cue_path.read_text())
cue["note"] += " v06: independent name billboard, empty world rotation node; one-shot CANM, final pose retained if HOME respects loop flag."
cue_path.write_text(json.dumps(cue,indent=2)+"\n")
print("v06: seven visible rigid meshes under name; empty world; CANM looping=False; original five attacks and v05 audio unchanged.")
