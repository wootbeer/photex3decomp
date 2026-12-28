#!/usr/bin/env python3
"""Lists Hellbender's functions of never.txt that have a twin of the same name that is right in another game, by how alike the texts are.

    python decomp/tools/twins.py

A wording must be right with each game's compiler, so what one compiler can't tell apart another may.
"""
import re,os,sys
R=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','..','')
def same(g):
    s=set()
    if g=='tv':return s
    for l in open(R+'decomp/%s/compiled.txt'%g):
        p=l.split()
        if l[0]!='#' and len(p)>2:s.add(p[-1])
    return s
def funcs(g):
    d={}
    for f in sorted(os.listdir(R+'src/'+g)):
        if f.endswith('.c'):
            t=open(R+'src/%s/%s'%(g,f),errors='replace').read()
            for m in re.finditer(r'^(?:static )?[\w\* ]+?\**(\w+)\([^;{]*\)\n\{\n(.*?)^\}',t,re.S|re.M): d[m[1]]=(f,m[2])
    return d
G=('tv','fury3','furyedit','hellbender'); S={g:same(g) for g in G}; F={g:funcs(g) for g in G}
S['tv']=set(F['tv'])
print({g:(len(S[g]),len(F[g])) for g in G})
never=set(l.split()[1] for l in open(R+'decomp/hellbender/never.txt') if l[0]!='#' and len(l.split())>2)
import difflib
norm=lambda b:[re.sub(r'\s+',' ',re.sub(r'/\*.*?\*/','',x)).strip() for x in b.split('\n') if x.strip()]
for g in ('hellbender',):
    bad=[n for n in F[g] if n not in S[g]]
    if g=='hellbender':bad=[n for n in bad if n in never]
    k=0;out=[]
    for n in bad:
        tw=[h for h in G if h!=g and n in F[h]]
        ok=[h for h in tw if n in S[h]]
        if ok:
            k+=1
            r=max((difflib.SequenceMatcher(None,norm(F[g][n][1]),norm(F[h][n][1])).ratio(),h) for h in ok)
            out.append((r[0],n,F[g][n][0],r[1],'/'.join(ok)))
    print('\n%s: %d wrong%s, %d have a twin that matches elsewhere, %d with same text'%(g,len(bad),' at every number' if g=='hellbender' else ' with numbers.txt',k,sum(o[0]==1 for o in out)))
    for o in sorted(out,reverse=True): print('  %.2f %-26s %-12s nearest %s; ok in %s'%o)
