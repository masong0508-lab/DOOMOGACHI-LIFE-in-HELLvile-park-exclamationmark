import csv, collections, json, sys
B='/home/user/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/show/build/anime_study/'
K=list(csv.DictReader(open(B+'digest/codes.csv')))
INNER=set(json.loads(l)['series'] for l in open(B+'digest/lens_comps.jsonl'))
G={
 'comps ep1':[r for r in K if r['comp']=='1' and r['episode']=='1'],
 'rest ep1':[r for r in K if r['comp']=='0' and r['episode']=='1'],
 'comps all':[r for r in K if r['comp']=='1'],
 'rest all':[r for r in K if r['comp']=='0'],
 'deep23 ep1':[r for r in K if r['series'] in INNER and r['episode']=='1'],
}
def cnt(rows,dim):
    c=collections.Counter()
    for r in rows:
        for v in set(r[dim].split('|')): c[v]+=1
    return c
def tab(dim, groups=list(G)):
    allc=collections.Counter()
    C={g:cnt(G[g],dim) for g in groups}
    for g in groups: allc.update(C[g])
    out=['**%s** (cards carrying each code; multi-code cells count once per code)'%dim,'',
         '| code | '+' | '.join('%s, n of %d'%(g,len(G[g])) for g in groups)+' |','|---|'+'---|'*len(groups)]
    for v,_ in allc.most_common():
        out.append('| %s | '%v+' | '.join('%d (%d%%)'%(C[g][v],round(100*C[g][v]/len(G[g]))) for g in groups)+' |')
    return '\n'.join(out)+'\n'
dims=sys.argv[1:] or ['first_wrongness','dark_level','shift','ending_kind','lead_type','lead_agency','climax_kind','exposition','avant_job','want_kind','c_part_job','comedy_engine','midpoint_kind','ep_shape','payoff_style','want_shown_by']
txt='\n'.join(tab(d) for d in dims)
open('tables.md','w').write(txt)
print(txt)
