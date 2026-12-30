"""Cross the two groups of DOS probes and trace the first difference by layer."""
from metrics import csv, lab, docs, out, read, palette, union, x, y, np, Image
import struct
import sys

gains=np.array([255,240,227,215,202,189,176,163,148,134,120,105,92])
def plane(key):
    folder=lab/'ems'/key/'dos'
    k,n=key.split('-')
    history=(folder/'READ.RAW').read_bytes()
    compare=(lab/'turn'/k/'dos/READ.RAW').read_bytes()
    cam=struct.unpack_from('<4H',compare,44*((int(n)+1)*72-1))
    layers=[]
    for i in range(1,7):
        row=struct.unpack_from('<27H',history,54*((i+1)*72-1))
        assert row[:4]==cam and row[18]==0 and row[4]%256+1==int(k), (key,cam,row)
        raw=np.fromfile(folder/f'SHOT0{i}.RAW','u1')
        layers.append(raw[:64000].reshape(200,320))
    visible,texel,shade,slot,u,v=layers
    # Slot is recovered twice. V encodes the low two bits of the slot
    # in the high bits. A pixel outside the altered bank must be ignored.
    mask=union & (u<64) & (slot<12) & (shade<=12) & ((slot&3)==(v>>6)) & ((u!=v)|(u!=slot))
    lut=raw[67368:71464].reshape(16,256)
    value=lut[np.minimum(shade,15),texel]
    mat,cu,cv=[read(name,key)[:,:,0].astype(int)-1 for name in ('material','uv','v')]
    idx=read('texel',key)[:,:,0]
    gain=read('gain',key)[:,:,0]
    tr4=np.abs(read('scene4',key).astype(int)-palette[visible])
    tr5=np.abs(read('scene5',key).astype(int)-palette[visible])
    agree=(value==visible)
    texture=(slot==mat)
    uv=texture&(cu==u)&(cv==(v&63))
    exact=texture&(idx==texel)
    sameRow=gains[np.minimum(shade,12)]==np.maximum(gain,gains[12])
    rows=[]
    for part,side in [('ceiling',y<99),('floor',y>99)]:
        area=mask&side
        if not area.any(): continue
        def count(test):
            return np.count_nonzero(area&test)
        rows.append([key,part,int(area.sum()),count(agree),count(texture),count(uv),count(exact),count(sameRow),
                     count(exact&sameRow),round(tr4[area].mean(),5),round(tr5[area].mean(),5)])
    crop=out/key
    with (crop/'plane.csv').open('w') as stream:
        writer=csv.writer(stream)
        writer.writerow(['x','y','material','u','v','raw','row','visible','trMaterial','trU','trV','trIndex','trGain','channelMAE'])
        for j,i in zip(*np.nonzero(mask)):
            writer.writerow([i,j,slot[j,i],u[j,i],v[j,i]&63,texel[j,i],shade[j,i],visible[j,i],mat[j,i],cu[j,i],cv[j,i],idx[j,i],max(gain[j,i],92),round(tr5[j,i].mean(),3)])
    # Keep the original raw VGA view, projected material, input palette index,
    # row and verification mask next to each other in the private archive.
    mapped=np.stack((u*4,(v&63)*4,slot*20),axis=2)
    Image.fromarray(np.hstack((palette[visible],mapped,palette[texel],np.repeat((shade*19)[:,:,None],3,axis=2),np.stack((mask,agree&mask,exact&mask),axis=2).astype('u1')*255))).save(crop/'probe.png')
    return rows

if __name__=='__main__':
    with (docs/'texels5.csv').open('w') as stream:
        t=csv.writer(stream)
        t.writerow(['camera','surface','probed','DOSlut','material','materialUV','materialIndex','gainRow','materialIndexRow','maeTR4','maeTR5'])
        for key in sys.argv[1:] or ['1-1','1-2','1-3','17-2','25-1','31-2']:
            entries=plane(key)
            t.writerows(entries)
            print(*entries)
