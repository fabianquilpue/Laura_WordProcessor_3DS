#!/usr/bin/env python3
"""Conservative v10: only change existing animation times and CANM loop flag.
No extra nodes, geometry, rotation channels, long curves, or audio changes.
"""
import hashlib
import json
import math
import pathlib
import struct
import sys

mode, root_arg, converter_arg = sys.argv[1:4]
root = pathlib.Path(root_arg)
converter = pathlib.Path(converter_arg) / "main.py"
baseline = root / "baseline"
model = root / "Laura_banner_animated.glb"
cue_path = root / "cues.json"
cue = json.loads(cue_path.read_text())
frames = [35, 53, 61, 75, 88]
def f32(x):
    return struct.unpack("<f", struct.pack("<f", x))[0]

if mode == "prepare":
    assert not baseline.exists()
    baseline.mkdir()
    for name in ("banner.cgfx", "banner.bin"):
        (baseline/name).write_bytes((root/"build"/name).read_bytes())
    (baseline/"audio.sha256").write_text(hashlib.sha256((root/"banner.wav").read_bytes()).hexdigest())
    raw = model.read_bytes()
    n, kind = struct.unpack_from("<I4s", raw, 12)
    assert kind == b"JSON" and raw[24+n:28+n] == b"BIN\0"
    g = json.loads(raw[20:20+n])
    buf = bytearray(raw[28+n:])
    anim = g["animations"][0]
    assert len(g["nodes"])==8 and len(g["meshes"])==7 and len(anim["channels"])==7
    assert not g.get("skins") and all(m.get("alphaMode","OPAQUE")=="OPAQUE" for m in g["materials"])
    assert g["nodes"][0]["children"]==list(range(1,8))
    assert 3 < cue["duration_seconds"] < 3.2
    changes = {}
    for ch in anim["channels"]:
        s=anim["samplers"][ch["sampler"]]
        assert s["interpolation"]=="STEP"
        a=g["accessors"][s["input"]]
        v=g["bufferViews"][a["bufferView"]]
        assert a["type"]=="SCALAR" and a["componentType"]==5126 and not v.get("byteStride")
        off=v.get("byteOffset",0)+a.get("byteOffset",0)
        ts=list(struct.unpack_from("<"+"f"*a["count"],buf,off))
        old=ts[:]
        node=g["nodes"][ch["target"]["node"]]["name"]
        path=ch["target"]["path"]
        if node.startswith("Letter_"):
            assert len(ts)==3 and path=="scale"
            ts[1]=frames[int(node.split("_")[1])-1]/60
        elif node=="Cursor" and path=="translation":
            assert len(ts)==7
            ts[1:-1]=[f/60 for f in frames]
        elif node=="Cursor" and path=="scale":
            assert len(ts)==7
            ts[1]=frames[-1]/60
        else:
            raise ValueError(node)
        assert all(x<y for x,y in zip(ts,ts[1:]))
        for a0,a1 in zip(old,ts):
            before=struct.pack("<f",a0*60).hex()
            after=struct.pack("<f",f32(a1)*60).hex()
            if before!=after:
                changes[before]=after
        struct.pack_into("<"+"f"*len(ts),buf,off,*ts)
    for item,f in zip(cue["letters"],frames):
        item.update(seconds=f/60,frame_60fps=f)
    cue["cursor_blink_start_seconds"]=frames[-1]/60
    cue["note"]+=" v10: only existing attack keys retimed, native loop flag off; no new curves."
    cue_path.write_text(json.dumps(cue,indent=2)+"\n")
    meta=json.dumps(g,separators=(",",":")).encode()
    meta+=b" "*((-len(meta))%4)
    model.write_bytes(struct.pack("<4sII",b"glTF",2,28+len(meta)+len(buf))+struct.pack("<I4s",len(meta),b"JSON")+meta+struct.pack("<I4s",len(buf),b"BIN\0")+buf)
    s=converter.read_text()
    anchor="        skeletal_animation = CANM()\n"
    assert s.count(anchor)==1
    converter.write_text(s.replace(anchor,anchor+"        skeletal_animation.looping = False\n",1))
    (baseline/"allowed.json").write_text(json.dumps(changes))
    print("v10: unchanged eight nodes, seven rigid channels, original duration and audio; frames",frames)
elif mode=="verify":
    a=(baseline/"banner.cgfx").read_bytes()
    b=(root/"build/banner.cgfx").read_bytes()
    assert a[:4]==b[:4]==b"CGFX" and len(a)==len(b)<=0x80000
    # The native CANM layout stores the loop flag at +16.
    sig=[i for i in range(0,len(a)-20,4) if a[i:i+4]==b"CANM" and a[i+4:i+8]==b"\0\0\0\x05"]
    assert len(sig)==1, sig
    loop=sig[0]+16
    assert a[loop:loop+4]==b"\x01\0\0\0" and b[loop:loop+4]==b"\0"*4
    allowed=json.loads((baseline/"allowed.json").read_text())
    touched={}
    for i in range(0,len(a),4):
        old,new=a[i:i+4],b[i:i+4]
        if old==new or i==loop:
            continue
        assert allowed.get(old.hex())==new.hex(), f"Unexpected CGFX mutation at {i:#x}: {old.hex()} -> {new.hex()}"
        touched[old.hex()]=touched.get(old.hex(),0)+1
    assert set(touched)==set(allowed)
    assert sum(touched.values())==33, touched
    # CBMD stores the CWAV offset at 0x84. Compare the actual encoded stream.
    ab=(baseline/"banner.bin").read_bytes()
    bb=(root/"build/banner.bin").read_bytes()
    assert ab[:4]==bb[:4]==b"CBMD"
    # Locate the CWAV header by signature and verify the entire suffix.
    aa=ab.find(b"CWAV"); ba=bb.find(b"CWAV")
    assert aa>0 and ba>0 and ab[aa:]==bb[ba:]
    assert hashlib.sha256((root/"banner.wav").read_bytes()).hexdigest()==(baseline/"audio.sha256").read_text()
    report={"cgfx_bytes":len(b),"native_changed_time_words":sum(touched.values()),"native_loop_flag":False,"audio_cwav_identical":True,"baseline_cgfx_sha256":hashlib.sha256(a).hexdigest(),"candidate_cgfx_sha256":hashlib.sha256(b).hexdigest(),"frames":frames,"hardware_tested":False}
    (root/"build"/"validation.json").write_text(json.dumps(report,indent=2)+"\n")
    print(json.dumps(report,indent=2))
else:
    raise ValueError(mode)
