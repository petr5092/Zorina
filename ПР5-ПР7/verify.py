#!/usr/bin/env python3
"""Build and verify PR5-PR7 in Linux. Uses only Python's standard library.
Runs only the local coursework binaries; every signal target is a child of this run.
"""
from pathlib import Path
import collections
import errno
import json
import math
import os
import pty
import random
import re
import resource
import select
import shutil
import signal
import statistics
import subprocess
import time

ROOT = Path(__file__).resolve().parent.parent
os.environ['LC_ALL'] = 'C.UTF-8'
resource.setrlimit(resource.RLIMIT_CORE, (0, 0))
checks = []

def check(name, condition, detail=''):
    checks.append({'name': name, 'passed': bool(condition), 'detail': detail})
    if not condition:
        raise AssertionError(f'{name}: {detail}')

def project(n):
    return ROOT / f'ПР{n}' / 'project'

def save(n, name, data):
    path = ROOT / f'ПР{n}' / 'logs' / name
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(data, encoding='utf-8')

def run(n, args, data=None, timeout=20, log=None):
    process = subprocess.Popen(args, cwd=project(n), stdin=subprocess.PIPE,
                               stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                               start_new_session=True)
    try:
        output, _ = process.communicate(None if data is None else data.encode(),
                                        timeout=timeout)
    except subprocess.TimeoutExpired:
        os.killpg(process.pid, signal.SIGKILL)
        output, _ = process.communicate()
        raise AssertionError(f'timeout: {args}')
    text = output.decode('utf-8', errors='replace')
    if log:
        save(n, log, '$ ' + ' '.join(args) + '\n' + text +
             f'\nexit_status={process.returncode}\n')
    return process.returncode, text

class Interactive:
    def __init__(self, n, args):
        self.process = subprocess.Popen(args, cwd=project(n), stdin=subprocess.PIPE,
                                        stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                        start_new_session=True)
        self.data = b''

    def until(self, needle, start=0, timeout=5):
        end = time.monotonic() + timeout
        needle = needle.encode()
        while needle not in self.data[start:]:
            if time.monotonic() >= end:
                raise AssertionError(f'missing {needle!r}: {self.data[-1500:]!r}')
            ready, _, _ = select.select([self.process.stdout], [], [], 0.1)
            if ready:
                chunk = os.read(self.process.stdout.fileno(), 65536)
                if not chunk:
                    raise AssertionError(f'early EOF: {self.data!r}')
                self.data += chunk
        return len(self.data)

    def send(self, text):
        self.process.stdin.write(text.encode())
        self.process.stdin.flush()

    def finish(self, timeout=5):
        self.process.stdin.close()
        self.process.stdin = None
        try:
            rest, _ = self.process.communicate(timeout=timeout)
        except subprocess.TimeoutExpired:
            os.killpg(self.process.pid, signal.SIGKILL)
            rest, _ = self.process.communicate()
            raise AssertionError('interactive timeout')
        self.data += rest
        return self.process.returncode, self.data.decode('utf-8', 'replace')

def verify_stats(values, name):
    rc, text = run(5, ['./stats26'], str(len(values)) + '\n' +
                   ' '.join(map(str, values)) + '\n')
    mean = float(re.search(r'mean=([^\n]+)', text)[1])
    median = float(re.search(r'median=([^\n]+)', text)[1])
    counts = collections.Counter(values)
    freq = max(counts.values())
    modes = sorted(v for v, k in counts.items() if k == freq) if freq > 1 else []
    expected = ('modes=' + ','.join(map(str, modes)) + f' frequency={freq}'
                if modes else 'modes=none')
    check('PR5 statistics ' + name, rc == 0 and
          math.isclose(mean, statistics.mean(values), rel_tol=1e-9, abs_tol=1e-9)
          and median == statistics.median(values) and expected in text, text)
    return text

def shell_test():
    pid, master = pty.fork()
    if pid == 0:
        os.chdir(project(7))
        os.execv('./signal_shell', ['./signal_shell', '1'])
    data = b''
    jobs = []
    def read_until(token, start=0, timeout=6):
        nonlocal data
        end = time.monotonic() + timeout
        while token not in data[start:]:
            if time.monotonic() > end:
                raise AssertionError(f'PTY timeout {token!r}: {data[-2000:]!r}')
            ready, _, _ = select.select([master], [], [], 0.1)
            if ready:
                data += os.read(master, 65536)
        return len(data)
    try:
        read_until(b'pr7> ')
        pos = len(data)
        os.write(master, b'start 2\n')
        read_until(b'pr7> ', pos)
        jobs = [int(p) for p in re.findall(rb'CREATED job=\d+ pid=(\d+)', data)]
        check('PR7 shell created two jobs', len(jobs) == 2)
        os.write(master, b'run\n')
        read_until(b'RUN job=2')
        pos = len(data)
        os.write(master, b'\x03\x03\x03')
        read_until(b'pr7> ', pos)
        states = subprocess.check_output(['ps', '-o', 'pid,ppid,stat', '-p',
                                          ','.join(map(str, jobs))], text=True)
        check('PR7 Ctrl+C stopped all jobs', len(re.findall(r'\bT\w*\s*$', states,
              re.MULTILINE)) == 2, states)
        os.write(master, b'list\nquit\n')
        read_until(b'All jobs collected.')
        _, status = os.waitpid(pid, 0)
        check('PR7 shell clean exit', os.waitstatus_to_exitcode(status) == 0)
        for child in jobs:
            try: os.kill(child, 0)
            except ProcessLookupError: continue
            raise AssertionError(f'orphan worker {child}')
        save(7, 'signal_shell.txt', data.decode('utf-8', 'replace') +
             '\n$ ps -o pid,ppid,stat -p JOB_PIDS (at shell prompt)\n' + states +
             '\nAll worker PIDs ceased to exist after quit.\n')
    finally:
        for child in jobs:
            try: os.kill(child, signal.SIGKILL)
            except ProcessLookupError: pass
        try: os.kill(pid, signal.SIGKILL)
        except ProcessLookupError: pass
        try: os.waitpid(pid, 0)
        except ChildProcessError: pass
        os.close(master)

def main():
    environment = subprocess.check_output(['sh', '-c',
        'date -Is; uname -a; gcc --version | head -1; make --version | head -1; '
        'getconf GNU_LIBC_VERSION'], text=True)
    for n in (5, 6, 7):
        save(n, 'environment.txt', environment)
        rc, text = run(n, ['make', '-B', 'all'], log='build.txt')
        check(f'PR{n} C89 build', rc == 0, text)
    rc, text = run(5, ['./array1d', '5'], log='array1d.txt')
    check('PR5 1D address stride', rc == 0 and
          re.findall(r'offset=(\d+) bytes', text) == ['0','4','8','12','16'], text)
    rc, text = run(5, ['./array2d', '3', '4'], log='array2d.txt')
    check('PR5 2D address stride', rc == 0 and
          list(map(int, re.findall(r'offset=(\d+) bytes', text))) == list(range(0,48,4)), text)
    examples = []
    for values, name in [([1,2,2,3,4,4,4,8], 'one mode'),
                         ([1,1,2,2,3], 'tied modes'), ([3,1,2], 'unique'),
                         ([-5,-5,0,10], 'negative'), ([7], 'singleton'),
                         ([-2147483648,2147483647], 'integer extremes')]:
        examples.append('INPUT: ' + str(values) + '\n' + verify_stats(values, name))
    random.seed(26)
    for i in range(30):
        verify_stats([random.randint(-20,20) for _ in range(random.randint(1,60))],
                     f'random {i+1}')
    save(5, 'stats26.txt', '\n'.join(examples))
    for data in ['0\n', '-1\n', 'abc\n', '10001\n', '2\n1\n',
                 '1\n2147483648\n', '1\nx\n']:
        rc, _ = run(5, ['./stats26'], data)
        check('PR5 reject invalid ' + repr(data), rc != 0)
    for args in [['./array1d','0'],['./array2d','10000','10000']]:
        rc, _ = run(5, args)
        check('PR5 reject dimension ' + ' '.join(args), rc != 0)
    # Sanitizers supply a real memory check when Valgrind is not installed.
    memory_logs = []
    for name, data in [('array1d',None),('array2d',None),('stats26','5\n3 1 3 2 3\n')]:
        output = '/tmp/vsrv-' + name + '-asan'
        rc, text = run(5, ['gcc','-D_POSIX_C_SOURCE=200809L','-std=c89','-g',
                          '-fsanitize=address,undefined','-fno-omit-frame-pointer',
                          name+'.c','-o',output])
        check('PR5 sanitizer build '+name, rc == 0, text)
        rc, text = run(5, [output], data)
        check('PR5 sanitizer '+name, rc == 0 and 'ERROR:' not in text, text)
        memory_logs.append('$ '+output+'\n'+text+f'exit_status={rc}\n')
    save(5, 'memory_check.txt', '\n'.join(memory_logs))
    rc, text = run(6, ['make','analyze'], log='analysis_run.txt')
    check('PR6 complete ELF analysis', rc == 0, text)
    types = {}
    for binary in ['elf_demo','elf_exec','elf_demo.o','libelfdemo.so','elf_stripped']:
        content = (project(6)/binary).read_bytes()
        check('PR6 ELF magic '+binary, content[:4] == b'\x7fELF')
        types[binary] = int.from_bytes(content[16:18], 'little')
    check('PR6 ET_REL / ET_EXEC / ET_DYN', types ==
          {'elf_demo':3,'elf_exec':2,'elf_demo.o':1,'libelfdemo.so':3,'elf_stripped':3},str(types))
    fixture = project(7)/'fixtures'/'termcap'
    fixture.parent.mkdir(exist_ok=True)
    cap = subprocess.run(['infocmp','-Cr','xterm'],capture_output=True,text=True)
    check('PR7 real termcap conversion', cap.returncode == 0, cap.stderr)
    fixture.write_text(cap.stdout,encoding='utf-8')
    save(7,'termcap_source.txt','$ test -f /etc/termcap\nexists='+
         str(Path('/etc/termcap').is_file())+'\n$ infocmp -Cr xterm > fixtures/termcap\n'+
         cap.stdout)
    for name, expected in [('pulse_base',0),('pulse',0),('dividebyzero1',-signal.SIGFPE),
                           ('dividebyzero2',2),('sleep_alarm_base',0)]:
        rc, text = run(7,['./'+name],timeout=15,log=name+'.txt')
        check('PR7 demo '+name,rc == expected,text)
    shell_test()
    view = Interactive(7,['./termcap_view'])
    view.until('FILE=')
    time.sleep(.15)
    pos=len(view.data);os.kill(view.process.pid,signal.SIGINT)
    view.until('Продолжать?',pos);view.send('r\n');view.until('RESTART offset=0',pos)
    time.sleep(.15);pos=len(view.data);os.kill(view.process.pid,signal.SIGINT)
    view.until('Продолжать?',pos);view.send('y\n')
    time.sleep(.15);pos=len(view.data);os.kill(view.process.pid,signal.SIGINT)
    view.until('Продолжать?',pos);view.send('n\n')
    rc,text=view.finish();save(7,'termcap_view.txt',text)
    check('PR7 viewer y/n/r',rc == 0 and 'RESTART offset=0' in text,text)
    for mode in ('read','fgets'):
        rc,text=run(7,['./input_timeout',mode],'hello\n',log='input_'+mode+'.txt')
        check('PR7 input '+mode,rc == 0 and 'Спасибо' in text,text)
        p=Interactive(7,['./input_timeout',mode])
        p.until('Waiting');p.until('Нет ввода',timeout=12)
        rc,text=p.finish();save(7,'timeout_'+mode+'.txt',text)
        check('PR7 actual 10-second timeout '+mode,rc == 0 and 'Нет ввода' in text,text)
    p=Interactive(7,['./fgets_interrupt']);p.until('READY');p.until('result=',timeout=3)
    rc,text=p.finish();save(7,'fgets_eintr.txt',text)
    check('PR7 fgets EINTR',rc == 0 and 'result=NULL' in text and 'EINTR=1' in text,text)
    p=Interactive(7,['./fgets_interrupt','restart']);p.until('READY')
    time.sleep(1.2);p.send('hello\n');rc,text=p.finish();save(7,'fgets_restart.txt',text)
    check('PR7 fgets SA_RESTART',rc == 0 and 'result=DATA signal=1' in text,text)
    for args in [['2'],['2','5'],['2','1'],['0']]:
        p=Interactive(7,['./sleep_alarm']+args);p.until('READY')
        if args[0] != '0':time.sleep(.2);os.kill(p.process.pid,signal.SIGUSR1)
        rc,text=p.finish(timeout=5);save(7,'sleep_'+'_'.join(args)+'.txt',text)
        elapsed=float(re.search(r'elapsed=([\d.]+)',text)[1])
        expected=int(args[0])
        check('PR7 alarm sleep '+str(args),rc == 0 and expected-.05 <= elapsed < expected+.8,text)
        if args == ['2','5']:check('PR7 restores later alarm','previous_remaining=3' in text,text)
        if args == ['2','1']:check('PR7 delivers earlier alarm','old_alarm_delivered=1' in text,text)
    result={'environment':environment,'checks':checks,'passed':sum(c['passed'] for c in checks),
            'total':len(checks)}
    destination=Path(__file__).parent/'verification.json'
    destination.write_text(json.dumps(result,ensure_ascii=False,indent=2),encoding='utf-8')
    summary='\n'.join(('PASS ' if c['passed'] else 'FAIL ')+c['name'] for c in checks)
    (Path(__file__).parent/'verification.txt').write_text(summary+'\n',encoding='utf-8')
    print(f'PASS {result["passed"]}/{result["total"]}',flush=True)

if __name__ == '__main__':
    try:main()
    except Exception:
        (Path(__file__).parent/'verification.partial.json').write_text(
            json.dumps(checks,ensure_ascii=False,indent=2),encoding='utf-8')
        raise
