"""Verify the MCP interface of the original Studio engine."""
import json
import re
import subprocess
import sys
import tempfile
from pathlib import Path
binary=str(Path(sys.argv[1] if len(sys.argv)>1 else './engine').resolve())
p=subprocess.Popen([binary,'--mcp','--allow-write','--allow-lua'],stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=subprocess.PIPE,text=True,encoding="utf-8")
seq=0
def request(method,params=None):
    global seq
    seq+=1;p.stdin.write(json.dumps({'jsonrpc':'2.0','id':seq,'method':method,'params':params or {}})+'\n');p.stdin.flush()
    response=json.loads(p.stdout.readline());assert response['id']==seq,response
    return response

def call(tool,**args):return request('tools/call',{'name':tool,'arguments':args})['result']
init=request('initialize',{'protocolVersion':'2025-06-18'})['result']
assert init['protocolVersion']=='2025-06-18'
version=re.search(r'^#define LUNORYX_VERSION "([^"]+)"', (Path(__file__).resolve().parents[1]/'engine_version.h').read_text(encoding='utf-8'), re.M)[1]
assert init['serverInfo']=={'name':'Amiryx Studio','version':version},init
assert len(request('tools/list')['result']['tools'])>=11
result=call('add_object',name='Original engine box',type='cube');assert not result['isError']
obj=json.loads(result['content'][0]['text'])['id']
assert not call('set_transform',id=obj,position=[12,3,4])['isError']
assert call('set_transform',id=obj,position=[2,3,4],scale=[0,1,1])['isError']
assert json.loads(call('scene_list')['content'][0]['text'])[0]['position']==[12,3,4]
call('undo_objects');assert json.loads(call('scene_list')['content'][0]['text'])[0]['position']==[0,0,0]
call('redo_objects');assert json.loads(call('scene_list')['content'][0]['text'])[0]['position']==[12,3,4]
assert not call('run_lua',code="local x=find_object('Original engine box'); assert(x==0); set_property(x,'Health',100)")['isError']

with tempfile.TemporaryDirectory(dir=Path.cwd()) as tmp:
    project=str(Path(tmp)/'project.lunoryx')
    assert not call('add_sound',path=str(Path(tmp)/'sound.wav'),name='MCP sound')['isError']
    assert not call('project_save',path=project)['isError']
    data=json.loads(Path(project).read_text());assert data['schema']==4 and data['sounds'][0]['name']=='MCP sound'
    assert not call('remove_object',id=obj)['isError']
    assert not call('project_load',path=project)['isError']
    assert len(json.loads(call('scene_list')['content'][0]['text']))==1
uris=[r['uri'] for r in request('resources/list')['result']['resources']]
assert uris==['amiryx://scene','lunoryx://scene'],uris
canonical=request('resources/read',{'uri':uris[0]})['result']['contents'][0]
legacy=request('resources/read',{'uri':uris[1]})['result']['contents'][0]
assert [canonical['uri'],legacy['uri']]==uris
assert canonical['text']==legacy['text'] and canonical['mimeType']==legacy['mimeType']
p.stdin.write('[]\n');p.stdin.flush();assert json.loads(p.stdout.readline())['error']['code']==-32600
assert request('ping')['result']=={}
p.stdin.close();p.wait(timeout=10);assert p.returncode==0,p.stderr.read()
print('PASS: original Studio MCP, stable IDs, invalid-transform rollback, undo/redo, sounds and project compatibility')
