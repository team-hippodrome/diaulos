import re,sys,statistics as st,collections
for p in sys.argv[1:]:
    d=collections.defaultdict(list); last=None; since=0
    for l in open(p+'/port.log',errors='replace'):
        if not l.startswith('[detail] '): continue
        f=l.split(); r={f[i]:float(f[i+1]) for i in range(1,len(f)-1,2)}
        if r['frame']<5300: continue
        lv=int(r['level']); since=0 if lv!=last else since+1; last=lv
        if since<1: continue
        d[(lv,r['t']<0.99)].append(r)
    print(p)
    seq=[]; 
    for l in open(p+'/port.log',errors='replace'):
        if l.startswith('[detail] '):
            f=l.split(); seq.append((int(f[6]),float(f[4]),int(f[2])))
    g=collections.defaultdict(lambda:[0,0.0,0])
    for a,b in zip(seq,seq[1:]):
        if a[2]>=5300 and a[0]==b[0]: g[a[0]][0]+=1; g[a[0]][1]+=b[1]-a[1]; g[a[0]][2]+=b[2]-a[2]
    print('  pictures/s', {k:round(v[0]/v[1]*1000,1) for k,v in sorted(g.items())}, 'game speed', {k:round(v[2]/v[1]*1000/60,2) for k,v in sorted(g.items())})
    for k,v in sorted(d.items()):
        mx=st.median(sorted(a['tris'] for a in v)[-max(1,len(v)//4):]); v=[a for a in v if a['tris']>.9*mx]
        m=lambda x:st.median(a[x] for a in v); q=lambda x,z:sorted(a[x] for a in v)[int(len(v)*z)]
        print(f"  level {k[0]} {'between' if k[1] else 'game   '} n {len(v):4d} verts {m('verts'):8.0f} tris {m('tris'):8.0f} drawn {m('drawn'):7.0f} calls {m('calls'):5.0f} run p10 {q('run',.1):7.2f} p50 {m('run'):7.2f} p90 {q('run',.9):7.2f} | draw {m('draw'):6.2f} submit {m('submit'):6.2f} present {m('present'):6.2f}")
