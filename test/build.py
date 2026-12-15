import re, sys, os
src, out, ts = sys.argv[1], sys.argv[2], sys.argv[3] if len(sys.argv) > 3 else '0'
main = open(os.path.join(src, os.path.basename(src) + '.ino')).read()
tabs = sorted(f for f in os.listdir(src) if f.endswith('.ino') and f != os.path.basename(src) + '.ino')
body = main + '\n' + '\n'.join(open(os.path.join(src, f)).read() for f in tabs)
if ts == '1':
    body = body.replace('#define USE_THINGSPEAK 0', '#define USE_THINGSPEAK 1')
cfg = open(os.path.join(src, 'config.h')).read()
if ts == '1': cfg = cfg.replace('#define USE_THINGSPEAK 0', '#define USE_THINGSPEAK 1')
os.makedirs('build', exist_ok=True)
open('build/config.h', 'w').write(cfg.replace('unsigned long', 'uint32_t'))
import shutil; [shutil.copy(os.path.join(src, h), 'build') for h in os.listdir(src) if h.endswith('.h') and h not in ('config.h', 'secrets.h', 'secrets_example.h')]
open('build/secrets.h', 'w').write('#define WIFI_SSID "x"\n#define WIFI_PASSWORD "y"\n#define TS_WRITE_KEY "z"\n')
protos = []
for m in re.finditer(r'^([A-Za-z_][\w \*&<>:]*?\b([A-Za-z_]\w*))\s*\(([^;{}()]*)\)\s*\{', body, re.M):
    if m.group(2) in ('if', 'for', 'while', 'switch') or m.group(1).strip().startswith(('struct', 'enum', 'return', 'else')): continue
    protos.append(f"{m.group(1)}({re.sub(r'=[^,)]*', '', m.group(3))});")
first = re.search(r'^\w[\w \*]*\b\w+\s*\([^;]*\)\s*\{', body, re.M).start()
body = body[:first] + '\n'.join(dict.fromkeys(protos)) + '\n' + body[first:]
body = body.replace('unsigned long', 'uint32_t')
open(out, 'w').write('#include "Arduino.h"\n' + body + ('\n#include "../harness.cpp"\n' if ts == '0' else ''))
