import sys, struct
from PIL import Image, ImageDraw
def load(name):
    data = open(f'out/{name}.frames.bin', 'rb').read()
    fr = []
    for i in range(0, len(data), 8196):
        t = struct.unpack('<I', data[i:i+4])[0]
        fr.append((t, data[i+4:i+8196]))
    return fr
def img(buf, scale=3, twotone=True):
    im = Image.new('RGB', (128*scale, 64*scale), (5, 7, 11))
    px = im.load()
    for y in range(64):
        col = (255, 210, 31) if (twotone and y < 16) else (95, 208, 255)
        for x in range(128):
            if buf[y*128+x]:
                for dy in range(scale):
                    for dx in range(scale): px[x*scale+dx, y*scale+dy] = col
    return im
def sheet(name, times, cols=4, out=None):
    fr = load(name)
    pick = []
    for T in times:
        best = min(fr, key=lambda f: abs(f[0]-T*1000))
        pick.append(best)
    s = 2
    W, H = 128*s+10, 64*s+22
    rows = (len(pick)+cols-1)//cols
    sh = Image.new('RGB', (cols*W, rows*H), (30, 30, 30))
    d = ImageDraw.Draw(sh)
    for i, (t, b) in enumerate(pick):
        x, y = (i % cols)*W, (i//cols)*H
        sh.paste(img(b, s), (x+5, y+18))
        d.text((x+5, y+3), f'{name} t={t/1000:.1f}s', fill=(220, 220, 220))
    sh.save(out or f'out/{name}.sheet.png')
if __name__ == '__main__':
    sheet(sys.argv[1], [float(v) for v in sys.argv[2].split(',')], int(sys.argv[3]) if len(sys.argv) > 3 else 4)
