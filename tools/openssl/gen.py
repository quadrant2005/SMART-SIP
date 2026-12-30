import re,subprocess,sys
mk=open('makefile').read().split('\n')
macros={}
for l in mk:
    m=re.match(r'^([A-Za-z_0-9]+)=(.*)$',l)
    if m: macros[m.group(1)]=m.group(2)
targets=[t for t in macros['GENERATED_MANDATORY'].split()+macros['GENERATED'].split() if t.endswith(('.c','.h','.inc'))]
skip=('OpenSSLConfigVersion.cmake','exporters/','openssl.pc','libcrypto.pc','libssl.pc','OpenSSLConfig.cmake')
rules={}
i=0
while i<len(mk):
    l=mk[i]
    m=re.match(r'^"?([^\s":=]+)"?\s*:(?!=)',l)
    if m and not l.startswith('\t'):
        j=i+1; rec=[]
        while j<len(mk) and mk[j].startswith('\t'):
            rec.append(mk[j][1:]); j+=1
        if m.group(1) not in rules: rules[m.group(1)]=rec
        i=j
    else: i+=1
def sub(s,t):
    s=s.replace('$@',t)
    for _ in range(3):
        s=re.sub(r'\$\(([A-Za-z_0-9]+)\)',lambda m:macros.get(m.group(1),''),s)
    return s
ok=0
for t in targets:
    if t.startswith(skip) or t in skip: continue
    if t not in rules: print('NORULE',t); continue
    for c in rules[t]:
        c=sub(c,t)
        r=subprocess.run(c,shell=True,capture_output=True,text=True)
        if r.returncode: print('FAIL',t,c[:200],r.stderr[:300]); break
    else: ok+=1
print('generated',ok)
