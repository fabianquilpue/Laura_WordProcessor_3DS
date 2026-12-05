#!/usr/bin/env python3
"""v13: only paper geometry and five verified impact times, on the v05 base.
No changes to the native animation loop, rotation, hierarchy, audio or textures.
"""
import hashlib
import json
import math
import pathlib
import struct
import sys

mode, root_arg = sys.argv[1:3]
root = pathlib.Path(root_arg)
model = root / "Laura_banner_animated.glb"
cue_path = root / "cues.json"
baseline = root / "v13_baseline"
peaks = [0.533878, 0.846213, 0.974717, 1.204218, 1.417392]
# Five distinct attacks in the 5 kHz high-passed PCM; shift mechanism excluded.
# The previous file already used the correct attacks but the console rendered
# them early. Three extra frames are a provisional hardware latency adjustment.
delay_frames = 3
frames = [math.ceil(t * 60) + delay_frames for t in peaks]
times = [f / 60 for f in frames]
width, height = 28.5, 11.5
audio_sha = "2056f601187fc01994dfb1b95a1e9f0259081de86d77184ee315c5e94ae60b6b"

if mode == "prepare":
    assert hashlib.sha256((root/"banner.wav").read_bytes()).hexdigest()==audio_sha
    baseline.mkdir()
    for name in ("banner.cgfx","banner.bin"):
        (baseline/name).write_bytes((root/"build"/name).read_bytes())
    raw = model.read_bytes()
    n, tag = struct.unpack_from("<I4s",raw,12)
    assert tag==b"JSON" and raw[24+n:28+n]==b"BIN\0"
    g = json.loads(raw[20:20+n])
    buf = bytearray(raw[28+n:])
    old_buf = bytes(buf)
    assert len(g["nodes"])==8 and g["nodes"][0]["children"]==list(range(1,8))
    assert len(g["meshes"])==7 and len(g["animations"])==1 and not g.get("skins")
    anim = g["animations"][0]
    assert len(anim["channels"])==7
    allowed_ranges = []
    def read(idx):
        a=g["accessors"][idx];v=g["bufferViews"][a["bufferView"]]
        dim={"SCALAR":1,"VEC3":3}[a["type"]]
        assert a["componentType"]==5126 and not v.get("byteStride")
        off=v.get("byteOffset",0)+a.get("byteOffset",0)
        return a,off,dim,list(struct.unpack_from("<"+"f"*(a["count"]*dim),buf,off))
    def write(idx,vals):
        a,off,dim,old=read(idx)
        assert len(vals)==len(old) and all(math.isfinite(x) for x in vals)
        struct.pack_into("<"+"f"*len(vals),buf,off,*vals)
        allowed_ranges.append((off,off+4*len(vals)))
        if "min" in a:
            a["min"]=[min(vals[i::dim]) for i in range(dim)]
            a["max"]=[max(vals[i::dim]) for i in range(dim)]
    paper=g["nodes"][1]
    assert paper["name"]=="Paper" and paper["mesh"]==0
    prim=g["meshes"][0]["primitives"]
    assert len(prim)==1
    pos=prim[0]["attributes"]["POSITION"]
    a,off,dim,v=read(pos)
    assert dim==3 and len(v)==108
    assert set(v[0::3])=={-17.,17.} and set(v[1::3])=={-8.5625,10.5625}
    # Paper is already a true rectangular box. Only the X/Y dimensions change;
    # preserve the original 0.2 thickness, UVs, normals and topology.
    new=[(math.copysign(width/2,x) if i%3==0 else
          1+math.copysign(height/2,x-1) if i%3==1 else x)
         for i,x in enumerate(v)]
    write(pos,new)
    # Check visible glyph/cursor margins with their original geometry.
    for node in g["nodes"][2:]:
        for p in g["meshes"][node["mesh"]]["primitives"]:
            _,_,_,xyz=read(p["attributes"]["POSITION"])
            tx,ty,_=node["translation"]
            assert min(xyz[1::3])+ty>=1-height/2+1
            assert max(xyz[1::3])+ty<=1+height/2-1
            if node["name"]!="Cursor":
                assert min(xyz[0::3])+tx>=-width/2+1
                assert max(xyz[0::3])+tx<=width/2-1
    cue=json.loads(cue_path.read_text())
    duration=cue["duration_seconds"]
    for ch in anim["channels"]:
        s=anim["samplers"][ch["sampler"]]
        assert s["interpolation"]=="STEP"
        _,_,_,ts=read(s["input"])
        node=g["nodes"][ch["target"]["node"]]
        path=ch["target"]["path"]
        if node["name"].startswith("Letter_"):
            assert path=="scale" and len(ts)==3
            ts[1]=times[int(node["name"].split("_")[1])-1]
        elif node["name"]=="Cursor" and path=="translation":
            assert len(ts)==7
            ts[1:-1]=times
            _,_,_,xyz=read(s["output"])
            _,_,_,local=read(g["meshes"][node["mesh"]]["primitives"][0]["attributes"]["POSITION"])
            assert min(xyz[0::3])+min(local[0::3])>=-width/2+1
            assert max(xyz[0::3])+max(local[0::3])<=width/2-1
        elif node["name"]=="Cursor" and path=="scale":
            assert len(ts)==7
            ts[1]=times[-1]
        else:
            raise ValueError(node["name"])
        assert all(x<y for x,y in zip(ts,ts[1:]))
        assert abs(ts[-1]-duration)<1e-5
        write(s["input"],ts)
    assert len(allowed_ranges)==8
    assert all(a==b or any(lo<=i<hi for lo,hi in allowed_ranges)
               for i,(a,b) in enumerate(zip(old_buf,buf)))
    meta=json.dumps(g,separators=(",",":")).encode()
    meta+=b" "*((-len(meta))%4)
    model.write_bytes(struct.pack("<4sII",b"glTF",2,28+len(meta)+len(buf))
                      +struct.pack("<I4s",len(meta),b"JSON")+meta
                      +struct.pack("<I4s",len(buf),b"BIN\0")+buf)
    for entry,t,f,p in zip(cue["letters"],times,frames,peaks):
        entry.update(seconds=t,frame_60fps=f,measured_attack_seconds=p)
    cue.update(cursor_blink_start_seconds=times[-1],visual_compensation_frames=delay_frames,
               paper_width=width,paper_height=height)
    cue["note"]+=" v13: five high-frequency impacts; provisional +3 frame visual delay; paper only resized."
    cue_path.write_text(json.dumps(cue,indent=2)+"\n")
    print("v13 paper:",width,height,"; five measured attacks:",peaks,"; visual frames:",frames)
elif mode=="verify":
    a=(baseline/"banner.cgfx").read_bytes()
    b=(root/"build/banner.cgfx").read_bytes()
    assert a[:4]==b[:4]==b"CGFX" and len(a)==len(b)==267672
    def canm(data):
        matches=[i for i in range(0,len(data)-24,4) if data[i:i+8]==b"CANM\0\0\0\x05"]
        assert len(matches)==1
        return data[matches[0]+16:matches[0]+24]
    assert canm(a)==canm(b) and struct.unpack_from("<I",canm(b))[0]==1
    aa=(baseline/"banner.bin").read_bytes()
    bb=(root/"build/banner.bin").read_bytes()
    assert aa[:4]==bb[:4]==b"CBMD"
    ao=struct.unpack_from("<I",aa,0x84)[0]
    bo=struct.unpack_from("<I",bb,0x84)[0]
    assert aa[ao:ao+4]==bb[bo:bo+4]==b"CWAV" and aa[ao:]==bb[bo:]
    assert hashlib.sha256((root/"banner.wav").read_bytes()).hexdigest()==audio_sha
    report={"hardware_tested":False,"paper_width":width,"paper_height":height,
            "native_cgfx_size_unchanged":True,"native_loop_and_duration_unchanged":True,
            "audio_cwav_identical":True,"measured_attacks":peaks,"visual_frames":frames,
            "visual_delay_frames":delay_frames}
    (root/"build/validation_v13.json").write_text(json.dumps(report,indent=2)+"\n")
    print(json.dumps(report,indent=2))
else:
    raise ValueError(mode)
