"""AID2 build: turns an animated GIF into the two files of the hidden page of the menu (hmi/egg/radio.bin and hmi/egg/cluster.bin).

Usage:  python tools/make-egg.py <picture.gif> [<ffmpeg>]      (needs Pillow and an ffmpeg with libx264)

radio.bin    the pictures for the screen of the radio, on white, not packed: "EGG3", number, time per picture in ms, width, height (2 bytes each, low byte first), then red, green,
             blue, alpha (one byte each, top line first; the only kind with colours that the drawing of the radio shows) in the size of the GIF; the radio draws them twice as
             large. Only every second picture of the dance: the radio paints its whole screen for each of them, and the cluster needs the graphics chip too
cluster.bin  the same dance as H.264 (High, level 3.1, 1010x376, full range, no B pictures, one key picture at the start: what the cluster gets from the phone too)
             "EGG1", number of pieces (2 bytes, low byte first), time per piece in ms (2), then per piece its length (4, bit 31 = key picture), then the pieces.
Neither the GIF nor the two files belong to the repository; without them the bundle is built without the page."""
import os, struct, subprocess, sys
from PIL import Image

MAP_W, MAP_H, SAFE_Y, SAFE_H = 1010, 376, 38, 262      # the window of the cluster and the part of it that nothing covers


def frames(path):
    gif = Image.open(path)
    out, at = [], []
    t = 0
    for i in range(gif.n_frames):
        gif.seek(i)
        out.append(gif.convert('RGBA'))
        at.append(t)
        t += gif.info.get('duration', 40)
    return out, at, t


def on_white(frame, height):
    w = int(round(frame.width * height / float(frame.height) / 2)) * 2
    big = frame.resize((w, height), Image.LANCZOS)
    white = Image.new('RGBA', big.size, (255, 255, 255, 255))
    white.alpha_composite(big)
    return white.convert('RGB')


def pack(pieces, keys, ms):
    head = b'EGG1' + struct.pack('<HH', len(pieces), ms)
    return head + b''.join(struct.pack('<I', len(p) | (0x80000000 if k else 0)) for p, k in zip(pieces, keys)) + b''.join(pieces)


def units(stream):
    """Annex B stream -> access units (parameter sets go with the picture behind them), every start code with four bytes, no SEI."""
    at, i = [], 0
    while True:
        i = stream.find(b'\0\0\1', i)
        if i < 0:
            break
        at.append(i + 3)
        i += 3
    out, now = [], b''
    for n, start in enumerate(at):
        end = at[n + 1] - 3 if n + 1 < len(at) else len(stream)
        nal = stream[start:end].rstrip(b'\0')
        kind = nal[0] & 31
        if kind in (6, 9):
            continue
        now += b'\0\0\0\1' + nal
        if kind in (1, 5):
            out.append((now, kind == 5))
            now = b''
    return out


def main():
    source, ffmpeg = sys.argv[1], sys.argv[2] if len(sys.argv) > 2 else 'ffmpeg'
    folder = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'hmi', 'egg')
    if not os.path.isdir(folder):
        os.makedirs(folder)
    all_frames, at, total = frames(source)
    ms = 80
    count = max(1, int(round(total / float(ms))))
    ms = int(round(total / float(count)))
    chosen = [all_frames[max(i for i, t in enumerate(at) if t <= n * total // count)] for n in range(count)]
    some = chosen[::2]
    radio = b'EGG3' + struct.pack('<HHHH', len(some), ms * 2, some[0].width, some[0].height)
    for f in some:
        radio += on_white(f, f.height).convert('RGBA').tobytes()
    open(os.path.join(folder, 'radio.bin'), 'wb').write(radio)
    raw = b''
    for f in chosen:
        small = on_white(f, SAFE_H)
        whole = Image.new('RGB', (MAP_W, MAP_H), (255, 255, 255))
        whole.paste(small, ((MAP_W - small.width) // 2, SAFE_Y))
        raw += whole.tobytes()
    made = subprocess.run([ffmpeg, '-v', 'error', '-f', 'rawvideo', '-pix_fmt', 'rgb24', '-s', '%dx%d' % (MAP_W, MAP_H), '-r', '25/2', '-i', '-',
                           '-vf', 'scale=out_color_matrix=bt709:out_range=pc', '-pix_fmt', 'yuvj420p', '-color_range', 'pc', '-colorspace', 'bt709', '-c:v', 'libx264', '-profile:v', 'high', '-level', '3.1', '-preset', 'veryslow', '-crf', '20',
                           '-x264-params', 'keyint=%d:min-keyint=%d:scenecut=0:bframes=0:ref=1:threads=1:sliced-threads=0:slices=1:aud=0:nal-hrd=none:force-cfr=1' % (count * 2, count * 2),
                           '-f', 'h264', '-'], input=raw, stdout=subprocess.PIPE, check=True).stdout
    au = units(made)
    if len(au) != count or not au[0][1] or any(k for _, k in au[1:]):
        sys.exit('unexpected stream: %d pictures' % len(au))
    open(os.path.join(folder, 'cluster.bin'), 'wb').write(pack([u for u, _ in au], [k for _, k in au], ms))
    print('%d pictures, %d ms each, radio %dx%d %d bytes, cluster %d bytes, largest unit %d' % (
        count, ms, chosen[0].width, chosen[0].height, os.path.getsize(os.path.join(folder, 'radio.bin')),
        os.path.getsize(os.path.join(folder, 'cluster.bin')), max(len(u) for u, _ in au)))


main()
