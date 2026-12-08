#!/usr/bin/env python3
"""Extract the banner's original stereo PCM16 sound for the About screen."""
import struct
import sys
from pathlib import Path

banner = Path(sys.argv[1]).read_bytes()
def u32(data, offset):
    return struct.unpack_from("<I", data, offset)[0]

assert banner[:4] == b"CBMD", "Invalid native banner"
offset = u32(banner, 132)
wav = banner[offset:]
assert wav[:4] == b"CWAV" and wav[4:6] == b"\xff\xfe", "Invalid CWAV"
assert u32(wav, 12) == len(wav), "Truncated CWAV"
info, data = u32(wav, 24), u32(wav, 36)
assert wav[info:info+4] == b"INFO" and wav[data:data+4] == b"DATA"
assert wav[info+8] == 1 and u32(wav, info+12) == 44100
samples = u32(wav, info+20)
assert samples == 130095 and u32(wav, info+28) == 2
# Channel references are relative to the channel-reference table at INFO+28.
channels = []
for channel in range(2):
    entry = info+28+4+channel*8
    assert struct.unpack_from("<H", wav, entry)[0] == 0x7100
    channel_info = info+28+u32(wav, entry+4)
    assert struct.unpack_from("<H", wav, channel_info)[0] == 0x1f00
    start = data+8+u32(wav, channel_info+4)
    assert start+samples*2 <= len(wav)
    channels.append(memoryview(wav)[start:start+samples*2])
pcm = bytearray(samples*4)
pcm[0::4], pcm[1::4] = channels[0][0::2], channels[0][1::2]
pcm[2::4], pcm[3::4] = channels[1][0::2], channels[1][1::2]
out = Path(sys.argv[2])
out.parent.mkdir(parents=True, exist_ok=True)
out.write_bytes(pcm)
print(f"About audio: {samples} stereo PCM16 frames at 44100 Hz")
