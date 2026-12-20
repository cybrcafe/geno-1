# SPDX-License-Identifier: GPL-3.0-only
"""Straight-alpha, 8-bit indexed native poses. One fixed CLUT per depth
keeps the small cortex folds and glass edges consistent as Grow turns."""
from pathlib import Path
import numpy as np
from PIL import Image

def emit_cell(f, prefix, names, sizes):
    frames=[]
    for n in names:
        with Image.open(Path('growth',n+'.png')) as im:
            assert im.size==(240,240) and im.mode=='RGBA'
            frames.append(np.asarray(im))
    src=np.stack(frames)
    a=src[:,:,:,3]
    data=np.zeros_like(a)
    rgb=[0]
    opacity=[0]
    # Allocation favours translucent skin at the back and opaque tissue in front.
    bins=[13,46,78,111,146,185,223,247,256]
    counts=[24,24,24,22,22,24,28,87] if prefix=='bud' else [10,12,12,14,14,20,22,151]
    for i,count in enumerate(counts):
        mask=(a>=bins[i]) & (a<bins[i+1])
        p=Image.fromarray(src[mask,:3].reshape(-1,1,3))
        q=p.quantize(count,method=0,dither=Image.Dither.NONE)
        indexes=np.asarray(q).ravel()
        data[mask]=indexes+len(rgb)
        sums=np.bincount(indexes,weights=a[mask],minlength=count)
        totals=np.maximum(1,np.bincount(indexes,minlength=count))
        opacity.extend(np.rint(sums*32/(totals*255)).astype(int).tolist())
        for r,g,b in np.asarray(q.getpalette()).reshape(-1,3)[:count].tolist():
            rgb.append((r>>3)<<11 | (g>>2)<<5 | b>>3)
    assert len(rgb)==len(opacity)==256
    def table(t,name,vals):
        print('static const',t,name+'[]={',file=f)
        for j in range(0,len(vals),96): print(','.join(map(str,vals[j:j+96]))+',',file=f)
        print('};',file=f)
    table('uint16_t',prefix+'_ink',rgb)
    table('uint8_t',prefix+'_opacity',opacity)
    sizes[prefix+'_clut']=len(rgb)*3
    for name,pix in zip(names,data):
        codes=[]
        for y,row in enumerate(pix):
            nz=np.flatnonzero(row)
            if not len(nz): continue
            assert 61<=y<185 and 60<=nz[0]<=nz[-1]<180
            for run in np.split(nz,np.flatnonzero(np.diff(nz)>4)+1):
                x,end=int(run[0]),int(run[-1])+1
                codes.extend([y,x,end-x])
                codes.extend(row[x:end].tolist())
        codes.append(255)
        sizes[name]=len(codes)
        table('uint8_t','spr_'+name,codes)
    table('uint8_t *const',prefix+'_poses',['spr_'+n for n in names])
