"""Run normal-use examples in Linux; checks stay outside the C programs."""
from pathlib import Path
import subprocess, tempfile, shutil, os, select, json, re

BASE=Path(__file__).resolve().parent; ROOT=BASE.parent
WORK=Path(tempfile.mkdtemp(prefix='vsrv-simple-'))
os.environ.update(LC_ALL='C.UTF-8',TZ='Europe/Moscow')
def ids():
    return {s:sorted(line.split()[1] for line in Path('/proc/sysvipc',s).read_text().splitlines()[1:]) for s in ('shm','sem','msg')}
before=ids()
def log(n,name,s):
    (ROOT/f'ПР{n}'/'logs'/f'{name}.txt').write_text(s,encoding='utf-8')
def run(n,name,args,data=None):
    p=subprocess.run(args,cwd=WORK/str(n),input=data,text=True,capture_output=True,timeout=15)
    log(n,name,'$ '+' '.join(args)+'\n'+p.stdout+p.stderr)
    assert p.returncode==0,(args,p.stderr)
    print(f'PR{n} {name}: PASS',flush=True)
    return p.stdout
def ready(n,args,marker):
    p=subprocess.Popen(args,cwd=WORK/str(n),stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
    head=b''
    while marker.encode() not in head or not head.endswith(b'\n'):
        assert select.select([p.stdout],[],[],10)[0],head
        ch=os.read(p.stdout.fileno(),1); assert ch,head
        head+=ch
    return p,head.decode()
for n in (8,9,10):
    shutil.copytree(ROOT/f'ПР{n}'/'project',WORK/str(n))
    for f in (ROOT/f'ПР{n}'/'logs').glob('*.txt'):f.unlink()
    run(n,'build',['make','--always-make'])
    log(n,'environment',subprocess.check_output(['bash','-c',
       'date --iso-8601=seconds; uname -sr; gcc --version | head -n 1; getconf GNU_LIBC_VERSION'],text=True))
(WORK/'8/file1').write_text('pear\napple\npear\nbanana\napple\n')
assert run(8,'sort_uniq',['./pipeline','sort','file1'])=='apple\nbanana\npear\n'
for c in ('ls','who'):
    value=run(8,'pipeline_'+c,['./pipeline',c])
    shell=subprocess.check_output(['bash','-c',c+' | wc -l'],cwd=WORK/'8',text=True)
    assert value.strip()==shell.strip()
    log(8,'compare_'+c,'$ '+c+' | wc -l\n'+shell+'$ ./pipeline '+c+'\n'+value)
assert 'Hello from parent!' in run(8,'pipe_oneway',['./pipe_demo'])
assert 'Parent received: ACK' in run(8,'pipe_twoway',['./pipe_demo','two'])
run(8,'fifo_parent_child',['./fifo_demo',str(WORK/'parent.fifo')])
for two in (False,True):
    paths=[str(WORK/'request.fifo')]+([str(WORK/'response.fifo')] if two else [])
    server,head=ready(8,['./fifo_server',*paths],'Server ready')
    client=run(8,'fifo_client_two' if two else 'fifo_client_one',['./fifo_client',*paths],
               'LINUX IPCs\nInter Process Communication\n\nend\n')
    tail=server.communicate(timeout=10)[0].decode();assert server.returncode==0
    log(8,'fifo_twoway' if two else 'fifo_oneway','$ ./fifo_server REQUEST'+(' RESPONSE' if two else '')+'\n'+head+tail+'\nClient output:\n'+client)
    assert not any(Path(s).exists() for s in paths)
    if two:assert 'sCPI XUNIL' in client and 'noitacinummoC ssecorP retnI' in client
run(9,'posix_shared',['./shared_posix'])
key=WORK/'key';key.touch()
p,head=ready(9,['./shm_write',str(key)],'Writer ready')
data=run(9,'shm_read',['./shm_read',str(key)])
tail=p.communicate(timeout=10)[0].decode();assert p.returncode==0
log(9,'shm_write','$ ./shm_write KEYFILE\n'+head+tail)
assert all(f'Read block {i+1}: {ch}, 1023 bytes' in data for i,ch in enumerate('ABCDE'))
p,head=ready(9,['./msgq_send',str(key)],'Sender ready')
tail=p.communicate(b'this is line 1\nthis is line 2\n\n',timeout=10)[0].decode();assert p.returncode==0
log(9,'msgq_send','$ ./msgq_send KEYFILE\n'+head+tail)
data=run(9,'msgq_recv',['./msgq_recv',str(key)])
assert data=='Received: this is line 1\nReceived: this is line 2\nReceived: \nReceived: end\n'
rows=[]; output=''
for trial in range(1,6):
    for mode in ('unsafe','semaphore'):
        args=['./counter']+(['sem'] if mode=='semaphore' else [])
        data=run(10,f'counter_{mode}_{trial}',args)
        actual=int(re.search(r'actual=(\d+)',data)[1])
        if mode=='semaphore':assert actual==20000
        rows.append(dict(trial=trial,mode=mode,expected=20000,actual=actual))
        output+='$ '+' '.join(args)+'\n'+data
log(10,'counter_all',output)
assert any(row['actual']!=20000 for row in rows if row['mode']=='unsafe')
assert 'actual=20000' in run(10,'mutex',['./mutex_counter'])
p,head=ready(10,['./sem_server',str(key)],'Server ready')
client=subprocess.Popen(['./sem_client',str(key)],cwd=WORK/'10',stdout=subprocess.PIPE)
tail=p.communicate(b'Shared data protected by semaphore\n',timeout=10)[0].decode()
data=client.communicate(timeout=10)[0].decode()
assert p.returncode==client.returncode==0 and 'Client read: Shared data protected by semaphore' in data
log(10,'sem_server_client','$ ./sem_server KEYFILE\n'+head+tail+'$ ./sem_client KEYFILE\n'+data)
after=ids();assert before==after
result={'all_passed':True,'workdir':str(WORK),'before':before,'after':after,'counter':rows}
(BASE/'simple_results.json').write_text(json.dumps(result,ensure_ascii=False,indent=2),encoding='utf-8')
print('All simplified programs PASS; no new System V objects left',flush=True)
