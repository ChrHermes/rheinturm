#!/usr/bin/env python3
"""Package only actual local build outputs; refuse a stale/missing UI or firmware."""
from pathlib import Path
import hashlib,json,shutil,subprocess,tarfile
root=Path(__file__).resolve().parents[1]
version=(root/'VERSION').read_text().strip();dest=root/'artifacts'/f'rheinturm-{version}-rc';dest.mkdir(exist_ok=True,parents=True)
manifest={'version':version,'status':'Release Candidate; hardware acceptance open','idf':'5.4.2','target':'esp32s3','flashMiB':8,'appSlotBytes':0x3d0000,'sourceCommit':subprocess.check_output(['git','rev-parse','HEAD'],cwd=root,text=True).strip(),'files':{}}
files={'firmware/build/rheinturm.bin':'rheinturm.bin','firmware/build/bootloader/bootloader.bin':'bootloader.bin','firmware/build/partition_table/partition-table.bin':'partition-table.bin','firmware/build/ota_data_initial.bin':'ota_data_initial.bin','firmware/build/flasher_args.json':'flasher_args.json','firmware/partitions.csv':'partitions.csv','hardware/led-mapping.example.json':'led-mapping.example.json','shared/fixtures/config.example.json':'config.example.json','docs/recovery.md':'RECOVERY.md','docs/testing.md':'TESTING.md','artifacts/assets-manifest.json':'assets-manifest.json','frontend/package-lock.json':'frontend-package-lock.json','firmware/dependencies.lock':'dependencies.lock'}
for p in (root/'artifacts').glob('*.png'):files[str(p.relative_to(root))]=p.name
for source,name in files.items():
 p=root/source
 if not p.is_file():raise SystemExit(f'Missing required output: {source}')
 shutil.copyfile(p,dest/name)
 if name=='flasher_args.json':
  j=json.loads((dest/name).read_text());j['flash_files']={k:Path(v).name for k,v in j['flash_files'].items()}
  for k in ['bootloader','app','partition-table','otadata']:j[k]['file']=Path(j[k]['file']).name
  (dest/name).write_text(json.dumps(j,indent=2)+'\n')
 output=dest/name;manifest['files'][name]={'sha256':hashlib.sha256(output.read_bytes()).hexdigest(),'bytes':output.stat().st_size}
app=root/'firmware/build/rheinturm.bin'
if app.stat().st_size>0x3d0000:raise SystemExit('App too large')
embedded=json.loads((root/'artifacts/assets-manifest.json').read_text())
for name,digest in embedded.items():
 p=root/'frontend/dist'/name.lstrip('/')
 if not p.is_file() or hashlib.sha256(p.read_bytes()).hexdigest()!=digest:raise SystemExit('Stale embedded UI: '+name)
# Check embedded asset generation is at least as fresh as built frontend source files.
if app.stat().st_mtime<(root/'firmware/main/assets.hpp').stat().st_mtime:raise SystemExit('Firmware older than embedded assets')
manifest['toolchains']={'node':subprocess.check_output(['node','--version'],text=True).strip(),'frontend':json.loads((root/'frontend/package.json').read_text())['devDependencies']}
(dest/'manifest.json').write_text(json.dumps(manifest,indent=2)+'\n')
(dest/'SHA256SUMS').write_text(''.join(f'{v["sha256"]}  {name}\n' for name,v in sorted(manifest['files'].items())))
(dest/'FLASH.txt').write_text('ESP-IDF 5.4.2 / ESP32-S3 / 8 MiB. Board first!\npython -m esptool --chip esp32s3 -p PORT write_flash --flash_size 8MB 0x0 bootloader.bin 0x8000 partition-table.bin 0x29000 ota_data_initial.bin 0x30000 rheinturm.bin\nOTA: authenticated System upload of rheinturm.bin. See RECOVERY.md. Never erase NVS implicitly.\n')
(dest/'SHA256SUMS').write_text(''.join(f'{hashlib.sha256(p.read_bytes()).hexdigest()}  {p.name}\n' for p in sorted(dest.iterdir()) if p.is_file() and p.name!='SHA256SUMS'))
archive=dest.parent/(dest.name+'.tar.gz')
with tarfile.open(archive,'w:gz') as tar:tar.add(dest,arcname=dest.name)
print(archive)
