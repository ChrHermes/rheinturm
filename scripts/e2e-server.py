#!/usr/bin/env python3
import subprocess,tempfile,urllib.request,json,sys,os
from pathlib import Path
root=Path(__file__).resolve().parents[1];os.chdir(root)
with tempfile.TemporaryDirectory() as d:
 port=os.environ.get('RHEINTURM_TEST_PORT','8080')
 p=subprocess.Popen([str(root/'build/simulator'),port,d+'/test.store'],stdout=subprocess.PIPE,text=True)
 try:
  secret=p.stdout.readline().strip().split(': ')[-1]
  p.stdout.readline()
  req=urllib.request.Request(f'http://127.0.0.1:{port}/api/v1/auth/setup',data=json.dumps({'secret':secret,'password':'Ephemeral-test-only-123'}).encode(),headers={'Content-Type':'application/json'})
  urllib.request.urlopen(req).read()
  p.wait()
 finally:p.terminate()
