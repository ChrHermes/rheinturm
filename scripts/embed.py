#!/usr/bin/env python3
import gzip,hashlib,json
from pathlib import Path
root=Path(__file__).resolve().parents[1]
files=sorted((root/'frontend/dist').rglob('*'))
if not files:raise SystemExit('frontend build missing')
lines=['#pragma once','struct Asset {const char* path;const char* mime;const unsigned char* data;unsigned size;};']
assets=[];manifest={}
for i,p in enumerate(f for f in files if f.is_file()):
 data=p.read_bytes();compressed=gzip.compress(data,mtime=0);path='/'+str(p.relative_to(root/'frontend/dist'))
 mime={'.js':'application/javascript','.css':'text/css','.html':'text/html'}.get(p.suffix,'application/octet-stream')
 lines.append(f'const unsigned char asset_{i}[]={{'+','.join(map(str,compressed))+'};')
 assets.append(f'{{"{path}","{mime}",asset_{i},sizeof(asset_{i})}}');manifest[path]=hashlib.sha256(data).hexdigest()
lines.append('const Asset assets[]={'+','.join(assets)+'};')
(root/'firmware/main/assets.hpp').write_text('\n'.join(lines))
(root/'artifacts').mkdir(exist_ok=True)
(root/'artifacts/assets-manifest.json').write_text(json.dumps(manifest,indent=2))
