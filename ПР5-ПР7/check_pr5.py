#!/usr/bin/env python3
"""Focused regression check for the self-contained PR5 programs."""
from pathlib import Path
import json
import random
import re
import subprocess
import verify as suite

def main():
    root=suite.ROOT
    environment=subprocess.check_output(['sh','-c',
        'date -Is; uname -a; gcc --version | head -1; make --version | head -1; '
        'getconf GNU_LIBC_VERSION'],text=True)
    suite.save(5,'environment.txt',environment)
    rc,text=suite.run(5,['make','-B','all'],log='build.txt')
    suite.check('PR5 make all without a project header',rc==0,text)
    suite.check('PR5 no input.h dependency',not (suite.project(5)/'input.h').exists()
        and 'input.h' not in (suite.project(5)/'Makefile').read_text())
    rc,text=suite.run(5,['make','run'],log='make_run.txt')
    suite.check('PR5 make run demonstrates three programs',rc==0 and
        'realloc:' in text and 'row_stride=' in text and 'modes=4 frequency=3' in text,text)
    for name,args,offsets in [('array1d',['5'],list(range(0,20,4))),
                              ('array2d',['3','4'],list(range(0,48,4)))]:
        rc,text=suite.run(5,['./'+name]+args,log=name+'.txt')
        suite.check('PR5 address strides '+name,rc==0 and
            list(map(int,re.findall(r'offset=(\d+) bytes',text)))==offsets,text)
    examples=[]
    for values,name in [([1,2,2,3,4,4,4,8],'one mode'),([1,1,2,2,3],'tied modes'),
                         ([3,1,2],'unique'),([-5,-5,0,10],'negative'),
                         ([7],'singleton'),([-2147483648,2147483647],'integer extremes')]:
        examples.append('INPUT: '+str(values)+'\n'+suite.verify_stats(values,name))
    random.seed(26)
    for i in range(30):
        suite.verify_stats([random.randint(-20,20) for _ in range(random.randint(1,60))],
                           f'random {i+1}')
    suite.save(5,'stats26.txt','\n'.join(examples))
    for data in ['0\n','-1\n','abc\n','10001\n','2\n1\n','1\n2147483648\n','1\nx\n']:
        rc,text=suite.run(5,['./stats26'],data)
        suite.check('PR5 reject invalid '+repr(data),rc!=0,text)
    for args in [['./array1d','0'],['./array2d','10000','10000']]:
        rc,text=suite.run(5,args)
        suite.check('PR5 reject dimension '+' '.join(args),rc!=0,text)
    logs=[]
    for name,data in [('array1d',None),('array2d',None),('stats26','5\n3 1 3 2 3\n')]:
        output='/tmp/vsrv-pr5-'+name+'-asan'
        rc,text=suite.run(5,['gcc','-std=c89','-g','-fsanitize=address,undefined',
                             '-fno-omit-frame-pointer',name+'.c','-o',output])
        suite.check('PR5 sanitizer build '+name,rc==0,text)
        rc,text=suite.run(5,[output],data)
        suite.check('PR5 sanitizer '+name,rc==0 and 'ERROR:' not in text,text)
        logs.append('$ '+output+'\n'+text+f'exit_status={rc}\n')
    suite.save(5,'memory_check.txt','\n'.join(logs))
    summary={'environment':environment,'passed':sum(x['passed'] for x in suite.checks),
             'total':len(suite.checks),'checks':suite.checks}
    path=root/'ПР5-ПР7/pr5_checks.json'
    path.write_text(json.dumps(summary,ensure_ascii=False,indent=2),encoding='utf-8')
    suite.save(5,'checks.txt','\n'.join('PASS '+c['name'] for c in suite.checks)+'\n')
    print(f'PASS {summary["passed"]}/{summary["total"]}')

if __name__=='__main__':main()
