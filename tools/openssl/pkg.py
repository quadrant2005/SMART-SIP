import os,re,shutil,collections
src='/tmp/ossl'; dst='/tmp/pkg/openssl35'
shutil.rmtree('/tmp/pkg',ignore_errors=True)
os.makedirs(dst)
exts=('.c','.h','.inc')
for top in ('include','crypto','ssl','providers'):
    for r,d,f in os.walk(os.path.join(src,top)):
        for n in f:
            if n.endswith(exts):
                p=os.path.join(r,n); rel=os.path.relpath(p,src)
                os.makedirs(os.path.dirname(os.path.join(dst,rel)),exist_ok=True)
                shutil.copy2(p,os.path.join(dst,rel))
for n in ('LICENSE.txt','VERSION.dat'):
    shutil.copy2(os.path.join(src,n),dst)
# source lists
groups={'crypto':collections.defaultdict(list),'ssl':collections.defaultdict(list)}
for l in open('/tmp/srclist.txt'):
    lib,s=l.split(); k='crypto' if lib=='libcrypto' else 'ssl'
    groups[k][os.path.dirname(s)].append(s)
os.makedirs(dst+'/rsp')
bat=[]; objs={'crypto':[],'ssl':[]}
for k in groups:
    for d,files in sorted(groups[k].items()):
        flat=k+'_'+d.replace('/','_')
        with open(f'{dst}/rsp/{flat}.rsp','w') as f:
            f.write(f'/Foobj\\{flat}\\\n')
            for s in files: f.write('"'+s.replace('/','\\')+'"\n')
        bat.append(flat)
        for s in files: objs[k].append(f'obj\\{flat}\\'+os.path.basename(s)[:-2]+'.obj')
open(dst+'/rsp/_dirs.txt','w').write('\n'.join(bat)+'\n')
for k in objs:
    open(f'{dst}/rsp/objs_{k}.rsp','w').write('\n'.join('"'+o+'"' for o in objs[k])+'\n')
open(dst+'/rsp/cflags.rsp','w').write('''/nologo /c /W3 /wd4090 /wd4018 /wd4244 /wd4267 /O2 /MT /Zl /GF /Gy /MP
/I. /Iinclude /Icrypto /Icrypto/modes /Iproviders/common/include /Iproviders/common/include/prov /Iproviders/implementations/include /Iproviders/fips/include
/DL_ENDIAN /DOPENSSL_PIC /DOPENSSL_BUILDING_OPENSSL /DOPENSSL_SYS_WIN32 /DWIN32_LEAN_AND_MEAN /DUNICODE /D_UNICODE /D_CRT_SECURE_NO_DEPRECATE /D_WINSOCK_DEPRECATED_NO_WARNINGS /DNDEBUG
/D"OPENSSLDIR=\\"C:/SSL\\"" /D"ENGINESDIR=\\"C:/SSL/engines\\"" /D"MODULESDIR=\\"C:/SSL/modules\\""
''')
print(len(bat),sum(len(v) for g in groups.values() for v in g.values()))
