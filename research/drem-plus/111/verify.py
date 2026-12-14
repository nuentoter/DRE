"""Recompute the archive and directly test the factorial matching assumptions."""
import sys
sys.dont_write_bytecode=True
from array import array
from run import ROOT, generate, read, summary, json, hashlib, train, predict, cases
from analyze import analyze

def require(ok,context):
    if not ok:
        raise ValueError(context)


def decode(blob):
    data=array('I')
    data.frombytes(blob)
    start=1+2*16384
    frames=[]
    for _ in range(8):
        pair=[]
        for _ in range(2):
            count=data[start]
            pair.append(data[start+1:start+1+count])
            start+=count+1
        frames.append(pair)
    return data[1:1+16384],data[1+16384:1+2*16384],frames,data[start:]


def verify(stage):
    folder=ROOT/stage
    source='validation' if stage=='sensitivity' else stage
    lock=json.loads((ROOT/source/'locked.json').read_text())
    env=json.loads((folder/'environment.json').read_text())
    for name,sha in env['hashes'].items():
        require(hashlib.sha256((ROOT/name).read_bytes()).hexdigest()==sha,name)
    if stage!='train':
        require(lock['model']==json.loads((ROOT/'train/model.json').read_text()),'model')
    archive=json.loads((folder/'summary.json').read_text())
    cache={}
    trials=observations=peak=0
    for idx,(case,r,info) in enumerate(zip(cases(source),archive,lock['fixtures'],strict=True)):
        seed,n,s,q,flip=case
        blob,meta=generate(*case)
        record=dict(meta,case=list(case))
        if stage not in ('train','sensitivity'):
            record.update(predict(lock['model'],meta))
        require(meta['sha256']==info['sha256'],case)
        keys,res,frames,answers=decode(blob)
        if source!='train':
            ref=cache.setdefault((seed,n),(res,frames))
            require(res==ref[0],case)
            for (updates,ids),(u,v) in zip(frames,ref[1]):
                require(updates==u and sorted(ids)==sorted(v),case)
            fixed=cache.setdefault((seed,n,q,flip),(frames,answers))
            require(fixed==(frames,answers),case)
            if flip:
                require(frames[:3]==cache[seed,n,q,0][0][:3],case)
        g=read(folder/f'{idx:02}.csv')
        require(set(g)==set('PDLMAKU' if stage=='train' else 'PDLMAKSUO'),case)
        require(summary(g,record)==r,case)
        for m,rows in g.items():
            require(all(row['bytes']=='32774' and int(row['ns'])>0 for row in rows),case)
            if m=='S':
                vote=meta['votes'] if stage=='sensitivity' or info['buy'] else -1
                require(all(int(row['votes'])==vote for row in rows),case)
        trials+=102*len(g)
        observations+=102*len(g)*len(answers)
        peak=max(peak,r['rss'])
    require(analyze(folder)==json.loads((folder/'paired.json').read_text()),stage)
    if stage=='train':
        require(train(archive)==json.loads((folder/'model.json').read_text()),stage)
    print(stage,trials,observations,peak,flush=True)

if __name__=='__main__':
    for stage in sys.argv[1:] or ['train','validation','sensitivity','final']:
        verify(stage)
