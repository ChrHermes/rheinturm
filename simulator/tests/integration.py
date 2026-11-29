#!/usr/bin/env python3
import unittest,subprocess,tempfile,urllib.request,urllib.error,json,http.cookiejar,socket
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
class Api(unittest.TestCase):
 @classmethod
 def setUpClass(cls):
  cls.tmp=tempfile.TemporaryDirectory();sock=socket.socket();sock.bind(('127.0.0.1',0));cls.port=sock.getsockname()[1];sock.close();cls.url=f'http://127.0.0.1:{cls.port}/api/v1'
  cls.p=subprocess.Popen([str(ROOT/'build/simulator'),str(cls.port),cls.tmp.name+'/config'],stdout=subprocess.PIPE,text=True)
  secret=cls.p.stdout.readline().strip().split(': ')[-1];cls.p.stdout.readline();cls.jar=http.cookiejar.CookieJar();cls.client=urllib.request.build_opener(urllib.request.HTTPCookieProcessor(cls.jar));cls.csrf=''
  status,j=cls.req('/auth/setup','POST',{'secret':secret,'password':'Ephemeral-test-only-123'});assert status==200;cls.csrf=j['csrf']
 @classmethod
 def tearDownClass(cls):cls.p.terminate();cls.p.wait();cls.tmp.cleanup()
 @classmethod
 def req(cls,path,method='GET',data=None,headers=None):
  req=urllib.request.Request(cls.url+path,data=None if data is None else json.dumps(data).encode(),method=method,headers={'Content-Type':'application/json','X-CSRF-Token':cls.csrf,**(headers or {})})
  try:
   with cls.client.open(req,timeout=5) as r:return r.status,json.load(r)
  except urllib.error.HTTPError as e:return e.code,json.load(e)
 def test_config_atomic(self):
  _,c=self.req('/config');old=json.loads(json.dumps(c));c['nightStart']=c['nightEnd'];self.assertEqual(self.req('/config','PUT',c)[0],422);self.assertEqual(self.req('/config')[1],old)
  c=old.copy();c['mode']='night';status,next=self.req('/config','PUT',c);self.assertEqual(status,200);self.assertEqual(next['revision'],old['revision']+1);self.assertEqual(self.req('/config','PUT',c)[0],409)
 def test_csrf_origin_auth(self):
  self.assertEqual(self.req('/diagnostics/stop','POST',{}, {'X-CSRF-Token':'wrong'})[0],403)
  self.assertEqual(self.req('/status',headers={'Origin':'http://evil.example'})[0],403)
  self.assertEqual(self.req('/status',headers={'Host':'evil.example'})[0],403)
  self.assertEqual(self.req('/diagnostics/stop')[0],405)
 def test_preview_no_side_effect(self):
  _,c=self.req('/config');_,f=self.req('/preview','POST',{'timestampUtc':1795955696});self.assertTrue(f['preview']);self.assertEqual(self.req('/config')[1],c)
  self.assertEqual(self.req('/preview','POST',{'timestampUtc':0})[0],422)
 def test_future_backup_rejected(self):
  _,backup=self.req('/backup');backup['schemaVersion']=99;self.assertEqual(self.req('/restore/validate','POST',backup)[0],422)
 def test_secret_free_backup(self):
  _,b=self.req('/backup');text=json.dumps(b);self.assertFalse(b['credentialsIncluded']);self.assertNotIn('Ephemeral',text);self.assertNotIn('salt',text);self.assertNotIn('hash',text)
 def test_storage_failure(self):
  _,c=self.req('/config');self.req('/sim/fault','POST',{'storage':True});self.assertEqual(self.req('/config','PUT',c)[0],503);self.assertEqual(self.req('/config')[1],c);self.req('/sim/fault','POST',{'storage':False})
 def test_network_time_states(self):
  self.assertEqual(self.req('/time/sync','POST',{})[0],503)
  self.assertTrue(self.req('/network/configure','POST',{'ssid':'Test network','password':'test-only'})[1]['simulation'])
  self.assertEqual(self.req('/time/sync','POST',{})[1]['state'],'synced')
  self.req('/sim/ntp','POST',{'available':False});self.assertEqual(self.req('/frame')[1]['timeState'],'holdover')
  self.req('/time/manual','POST',{'timestampUtc':1795955696});self.assertEqual(self.req('/frame')[1]['timeState'],'manual')
  self.req('/sim/ntp','POST',{'available':True});self.req('/time/sync','POST',{});self.assertEqual(self.req('/frame')[1]['timeState'],'synced')
  self.req('/network/reset','POST',{});self.assertEqual(self.req('/frame')[1]['timeState'],'holdover')
 def test_bad_mapping_retains_config(self):
  _,c=self.req('/config');bad=json.loads(json.dumps(c));bad['mapping']['positions'][1]['ledIndices']=[0]
  self.assertEqual(self.req('/config','PUT',bad)[0],422);self.assertEqual(self.req('/config')[1],c)
 def test_invalid_json_size(self):
  req=urllib.request.Request(self.url+'/preview',data=b'{',method='POST',headers={'X-CSRF-Token':self.csrf})
  with self.assertRaises(urllib.error.HTTPError) as result:self.client.open(req)
  self.assertEqual(result.exception.code,400)
  req=urllib.request.Request(self.url+'/preview',data=b' '*65537,method='POST',headers={'X-CSRF-Token':self.csrf})
  with self.assertRaises(urllib.error.HTTPError) as result:self.client.open(req)
  self.assertEqual(result.exception.code,413)
 def test_sse(self):
  with self.client.open(self.url+'/events',timeout=3) as r:
   self.assertEqual(r.headers['Content-Type'],'text/event-stream');lines=[r.readline().decode() for _ in range(4)];self.assertTrue(lines[0].startswith('id: '));self.assertEqual(lines[1].strip(),'event: frame');f=json.loads(lines[2][6:]);self.assertEqual(len(f['pixels']),75);self.assertIn('mappingRevision',f)
 def test_update_rollback(self):
  for event,state in [('begin','receiving'),('complete','pending_verification'),('boot_fail','rolled_back')]:self.assertEqual(self.req('/sim/update','POST',{'event':event})[1]['state'],state)
if __name__=='__main__':unittest.main(verbosity=2)
