#!/usr/bin/env python3
"""v17: calibrated relative start delay; only timing changes from v16."""
import hashlib
import json
import pathlib
import struct
import sys

mode, root_arg = sys.argv[1:3]
root=pathlib.Path(root_arg)
model=root/"Laura_banner_animated.glb"
cue_path=root/"cues.json"
base=root/"v17_baseline"
attacks=[.533,.845,.975,1.204,1.417]
# Hardware observation: second glyph precedes the first audible impact slightly.
# Assume equal playback rates provisionally; infer audio/visual offset.
previous_delay=0.400+1/60
relative_delay=previous_delay+1/60
previous_times=[round(t+0.400,3)+1/60 for t in attacks]
times=[t+1/60 for t in previous_times]
blink_old=[1.837,2.257,2.677,3.097]
def f32(x):
    return struct.unpack("<f",struct.pack("<f",x))[0]
def native_word(t):
    return struct.pack("<f",f32(t)*60).hex()
if mode=="prepare":
    base.mkdir()
    for name in ("banner.cgfx","banner.bin"):
        (base/name).write_bytes((root/"build"/name).read_bytes())
    cue=json.loads(cue_path.read_text())
    previous=[e["seconds"] for e in cue["letters"]]
    assert previous==previous_times
    blink_new=[f32(t)+1/60 for t in blink_old]
    changes={native_word(a):native_word(b) for a,b in zip(previous+blink_old,times+blink_new)}
    (base/"allowed.json").write_text(json.dumps(changes))
    (base/"audio.sha256").write_text(hashlib.sha256((root/"banner.wav").read_bytes()).hexdigest())
    raw=model.read_bytes()
    n,tag=struct.unpack_from("<I4s",raw,12)
    assert tag==b"JSON" and raw[24+n:28+n]==b"BIN\0"
    g=json.loads(raw[20:20+n])
    buf=bytearray(raw[28+n:])
    assert len(g["nodes"])==8 and len(g["meshes"])==7
    anim=g["animations"][0]
    assert len(anim["channels"])==7
    seen=[]
    for ch in anim["channels"]:
        s=anim["samplers"][ch["sampler"]]
        assert s["interpolation"]=="STEP"
        a=g["accessors"][s["input"]]
        v=g["bufferViews"][a["bufferView"]]
        assert a["type"]=="SCALAR" and a["componentType"]==5126 and not v.get("byteStride")
        off=v.get("byteOffset",0)+a.get("byteOffset",0)
        ts=list(struct.unpack_from("<"+"f"*a["count"],buf,off))
        node=g["nodes"][ch["target"]["node"]]["name"]
        path=ch["target"]["path"]
        if node.startswith("Letter_"):
            i=int(node.split("_")[1])-1
            assert path=="scale" and len(ts)==3 and abs(ts[1]-previous[i])<1e-6
            ts[1]=times[i]
        elif node=="Cursor" and path=="translation":
            assert len(ts)==7 and all(abs(x-y)<1e-6 for x,y in zip(ts[1:-1],previous))
            ts[1:-1]=times
        elif node=="Cursor" and path=="scale":
            assert len(ts)==7 and abs(ts[1]-previous[-1])<1e-6
            ts[1]=times[-1]
            assert all(abs(a-b)<1e-6 for a,b in zip(ts[2:-1],blink_old))
            ts[2:-1]=blink_new
        else:
            raise ValueError(node)
        assert all(x<y for x,y in zip(ts,ts[1:]))
        struct.pack_into("<"+"f"*len(ts),buf,off,*ts)
        seen.append((node,path))
    assert len(set(seen))==7
    # Preserve the original JSON and all non-time bytes, including geometry.
    model.write_bytes(raw[:28+n]+buf)
    for item,t,attack in zip(cue["letters"],times,attacks):
        item.update(seconds=t,frame_60fps=t*60,measured_attack_seconds=attack)
    cue.update(cursor_blink_start_seconds=times[-1],visual_compensation_frames=relative_delay*60,visual_compensation_seconds=relative_delay)
    cue["note"]+=" v17: preserve exact Waveform markers and apply one additional native frame over v16 (+433.3333 ms total), with the remaining cursor blink transitions also shifted one frame; same-rate assumption."
    cue_path.write_text(json.dumps(cue,indent=2)+"\n")
    print("v17 calibrated animation times:",times,"; source attacks:",attacks)
elif mode=="verify":
    a=(base/"banner.cgfx").read_bytes()
    b=(root/"build/banner.cgfx").read_bytes()
    assert a[:4]==b[:4]==b"CGFX" and len(a)==len(b)==267672
    allowed=json.loads((base/"allowed.json").read_text())
    touched={}
    for i in range(0,len(a),4):
        old,new=a[i:i+4],b[i:i+4]
        if old==new: continue
        assert allowed.get(old.hex())==new.hex(),(hex(i),old.hex(),new.hex())
        touched[old.hex()]=touched.get(old.hex(),0)+1
    expected=dict(zip(allowed,[6,6,6,6,9,3,3,3,3]))
    assert touched==expected,(touched,expected)
    aa=(base/"banner.bin").read_bytes()
    bb=(root/"build/banner.bin").read_bytes()
    ao=struct.unpack_from("<I",aa,0x84)[0]
    bo=struct.unpack_from("<I",bb,0x84)[0]
    assert aa[ao:ao+4]==bb[bo:bo+4]==b"CWAV" and aa[ao:]==bb[bo:]
    assert hashlib.sha256((root/"banner.wav").read_bytes()).hexdigest()==(base/"audio.sha256").read_text()
    report={"hardware_tested":False,"native_changed_time_words":sum(touched.values()),
            "exact_waveform_markers_seconds":attacks,"animation_times_seconds":times,"native_frames":[t*60 for t in times],
            "visual_compensation_frames":relative_delay*60,"visual_compensation_seconds":relative_delay,"additional_visual_frames":1,"cursor_blink_transitions_shifted":True,"equal_clock_rates_assumed":True,"all_other_cgfx_bytes_identical":True,"audio_cwav_identical":True}
    (root/"build/validation_v17.json").write_text(json.dumps(report,indent=2)+"\n")
    print(json.dumps(report,indent=2))
else:
    raise ValueError(mode)
