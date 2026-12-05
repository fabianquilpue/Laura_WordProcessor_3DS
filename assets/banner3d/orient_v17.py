#!/usr/bin/env python3
"""v17 static -90 degree yaw, baked into rigid geometry and cursor trajectory.
Keep the v16/v17 skeleton, animation channels, native HOME rotation and audio.
"""
import hashlib
import json
import pathlib
import struct
import sys

mode, root_arg = sys.argv[1:3]
root=pathlib.Path(root_arg)
model=root/"Laura_banner_animated.glb"
cue_path=root/"cues.json"
base=root/"v17_angle_baseline"
def yaw(v):
    assert len(v)%3==0
    return [a for x,y,z in zip(v[0::3],v[1::3],v[2::3]) for a in (-z,y,x)]
def f32(x):
    return struct.unpack("<f",struct.pack("<f",x))[0]
def native_word(t):
    return struct.pack("<f",f32(t)*60)
def canm_header(b):
    matches=[i for i in range(0,len(b)-24,4) if b[i:i+8]==b"CANM\0\0\0\x05"]
    assert len(matches)==1
    return b[matches[0]+16:matches[0]+24]
if mode=="prepare":
    base.mkdir()
    for name in ("banner.cgfx","banner.bin"):
        (base/name).write_bytes((root/"build"/name).read_bytes())
    (base/"audio.sha256").write_text(hashlib.sha256((root/"banner.wav").read_bytes()).hexdigest())
    raw=model.read_bytes()
    n,tag=struct.unpack_from("<I4s",raw,12)
    assert tag==b"JSON" and raw[24+n:28+n]==b"BIN\0"
    g=json.loads(raw[20:20+n])
    buf=bytearray(raw[28+n:])
    before=bytes(buf)
    assert len(g["nodes"])==8 and len(g["meshes"])==7 and len(g["animations"])==1
    assert g["nodes"][0]=={"name":"COMMON","children":list(range(1,8))}
    anim=g["animations"][0]
    assert len(anim["channels"])==7 and not g.get("skins")
    allowed=[]
    def read_acc(idx):
        a=g["accessors"][idx];v=g["bufferViews"][a["bufferView"]]
        assert a["componentType"]==5126 and not v.get("byteStride")
        dim={"SCALAR":1,"VEC3":3}[a["type"]]
        off=v.get("byteOffset",0)+a.get("byteOffset",0)
        return a,off,list(struct.unpack_from("<"+"f"*(dim*a["count"]),buf,off))
    def rotate_acc(idx):
        a,off,old=read_acc(idx)
        assert a["type"]=="VEC3"
        new=yaw(old)
        struct.pack_into("<"+"f"*len(new),buf,off,*new)
        allowed.append((off,off+len(new)*4))
        if "min" in a:
            a["min"]=[min(new[i::3]) for i in range(3)]
            a["max"]=[max(new[i::3]) for i in range(3)]
    for node in g["nodes"][1:]:
        assert "rotation" not in node and "matrix" not in node
        if "translation" in node:
            node["translation"]=yaw(node["translation"])
        for p in g["meshes"][node["mesh"]]["primitives"]:
            assert set(p["attributes"])=={"POSITION","NORMAL","TEXCOORD_0"}
            rotate_acc(p["attributes"]["POSITION"])
            rotate_acc(p["attributes"]["NORMAL"])
    for ch in anim["channels"]:
        s=anim["samplers"][ch["sampler"]]
        assert s["interpolation"]=="STEP"
        if ch["target"]["path"]=="translation":
            assert g["nodes"][ch["target"]["node"]]["name"]=="Cursor"
            rotate_acc(s["output"])
        else:
            assert ch["target"]["path"]=="scale"
            _,_,v=read_acc(s["output"])
            assert all(x==y==z for x,y,z in zip(v[0::3],v[1::3],v[2::3]))
    assert len(allowed)==15
    assert all(a==b or any(lo<=i<hi for lo,hi in allowed) for i,(a,b) in enumerate(zip(before,buf)))
    paper=g["meshes"][0]["primitives"][0]["attributes"]["POSITION"]
    _,_,p=read_acc(paper)
    assert set(p[2::3])=={-14.25,14.25} and set(p[1::3])=={-4.75,6.75}
    assert max(p[0::3])-min(p[0::3])<0.201
    meta=json.dumps(g,separators=(",",":")).encode()
    meta+=b" "*((-len(meta))%4)
    model.write_bytes(struct.pack("<4sII",b"glTF",2,28+len(meta)+len(buf))
                      +struct.pack("<I4s",len(meta),b"JSON")+meta
                      +struct.pack("<I4s",len(buf),b"BIN\0")+buf)
    cue=json.loads(cue_path.read_text())
    cue["initial_yaw_degrees"]=-90
    cue["note"]+=" Static -90 degree yaw baked into all seven meshes, normals, node offsets and cursor translation; no new channels."
    cue_path.write_text(json.dumps(cue,indent=2)+"\n")
    print("v17: static -90 degree yaw applied, topology and all seven animation input accessors unchanged.")
elif mode=="verify":
    a=(base/"banner.cgfx").read_bytes()
    b=(root/"build/banner.cgfx").read_bytes()
    assert a[:4]==b[:4]==b"CGFX" and len(b)<=0x80000 and a!=b
    assert canm_header(a)==canm_header(b)
    cue=json.loads(cue_path.read_text())
    for e in cue["letters"]:
        word=native_word(e["seconds"])
        count=lambda blob:sum(blob[i:i+4]==word for i in range(0,len(blob),4))
        assert count(a)==count(b) and count(b)>=6
    aa=(base/"banner.bin").read_bytes()
    bb=(root/"build/banner.bin").read_bytes()
    ao=struct.unpack_from("<I",aa,0x84)[0]
    bo=struct.unpack_from("<I",bb,0x84)[0]
    assert aa[:4]==bb[:4]==b"CBMD" and aa[ao:ao+4]==bb[bo:bo+4]==b"CWAV" and aa[ao:]==bb[bo:]
    assert hashlib.sha256((root/"banner.wav").read_bytes()).hexdigest()==(base/"audio.sha256").read_text()
    report={"hardware_tested":False,"initial_yaw_degrees":-90,
            "geometry_transformation":"rigid yaw; positions, normals, translations only",
            "animation_channels_unchanged":7,"native_cue_counts_unchanged":True,
            "native_loop_and_duration_unchanged":True,"audio_cwav_identical":True,
            "cgfx_bytes":len(b)}
    (root/"build/validation_v17_angle.json").write_text(json.dumps(report,indent=2)+"\n")
    print(json.dumps(report,indent=2))
else:
    raise ValueError(mode)
