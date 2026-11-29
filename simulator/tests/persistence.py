#!/usr/bin/env python3
import subprocess,tempfile,socket,urllib.request,json,http.cookiejar
from pathlib import Path
root=Path(__file__).resolve().parents[2]
def start(path):
 sock=socket.socket();sock.bind(('127.0.0.1',0));port=sock.getsockname()[1];sock.close()
 p=subprocess.Popen([str(root/'build/simulator'),str(port),str(path)],stdout=subprocess.PIPE,stderr=subprocess.DEVNULL,text=True)
 first=p.stdout.readline();secret=first.strip().split(': ')[-1] if first.startswith('Setup secret') else None
 if secret:p.stdout.readline()
 url=f'http://127.0.0.1:{port}/api/v1';client=urllib.request.build_opener(urllib.request.HTTPCookieProcessor(http.cookiejar.CookieJar()));csrf=''
 def req(route,method='GET',body=None):
  nonlocal csrf
  r=client.open(urllib.request.Request(url+route,method=method,data=None if body is None else json.dumps(body).encode(),headers={'Content-Type':'application/json','X-CSRF-Token':csrf}));j=json.load(r)
  if 'csrf' in j:csrf=j['csrf']
  return j
 req('/auth/setup' if secret else '/auth/login','POST',{'secret':secret,'password':'Persistence-test-only-123'})
 return p,req
with tempfile.TemporaryDirectory() as d:
 file=Path(d)/'config';p,req=start(file)
 try:
  c=req('/config');c['mode']='day';c=req('/config','PUT',c);assert c['revision']==1
  c['mode']='night';c=req('/config','PUT',c);assert c['revision']==2
 finally:p.terminate();p.wait()
 (Path(str(file)+'.tmp')).write_text('{interrupted')
 p,req=start(file)
 try:assert req('/config')['revision']==2;assert req('/config')['mode']=='night';assert req('/frame')['diagnosticState'] is None
 finally:p.terminate();p.wait()
 file.write_text('{corrupted')
 p,req=start(file)
 try:assert req('/config')['revision']==1;assert req('/config')['mode']=='day';assert req('/status')['warnings']
 finally:p.terminate();p.wait()
print('Persistence: restart, interrupted write, corrupt current / previous generation recovery passed')
