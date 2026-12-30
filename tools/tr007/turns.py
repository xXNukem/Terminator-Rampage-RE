"""Cross-check both edge arrays and render three successive real turns per landing."""
from pathlib import Path
import csv
import shlex
import subprocess as sp
import sys
import numpy as np
from PIL import Image,ImageDraw
from texels import lab,root,docs,read
sys.path.insert(0,str(root/'tools/tr005'))
from metrics import palette,raw,union

def render():
    for version in [6,7]:
        build=root/('build/baseline7' if version==6 else 'build/release')
        src=lab/'base/src' if version==6 else root/'src'
        engine=lab/'engine-base' if version==6 else root.parent/'VortexEngine'
        code=(root/'tools/tr005/visual.cpp').read_text()
        code=code.replace('research/tr005','research/tr007').replace('lab / "turn"','lab / "landing"')
        code=code.replace('int view = 0','int view = 1').replace('(view + 1) * 72 - 1','149 + view * 25')
        fixture=lab/f'turns{version}.cpp'
        fixture.write_text(code)
        link=shlex.split((build/'CMakeFiles/tr_tests.dir/link.txt').read_text().split('-o tr_tests  ')[1])
        sp.run(['clang++','-std=c++17','-DTR_GPU=1','-O3','-DNDEBUG','-I'+str(src),'-I'+str(engine/'include'),
                '-I/opt/homebrew/include',fixture,*link,'-o',fixture.with_suffix('')],cwd=build,check=True)
        sp.run([fixture.with_suffix(''),lab/f'motion{version}','partial'],cwd=root,check=True)


def verify():
    with (lab/'scene7/views.csv').open() as stream:
        heights={r['id'].split('-')[0]:int(r['ceilingUnits']) for r in csv.DictReader(stream)}
    def edges(angle,height):
        query=f'0 0 {angle} {height} 0 0\n'.encode()
        return np.array(sp.check_output([lab/'check'],input=query).split(),dtype=int).reshape(200,4)
    output=[]
    for level,h in heights.items():
        folder=lab/f'landing/{level}/dos'
        if not (folder/'READ.RAW').exists():continue
        state=np.fromfile(folder/'READ.RAW','<u2').reshape(-1,22)
        old=int(state[84,2])
        sheet=Image.new('RGB',(1600,660))
        for i in range(4):
            yaw=int(state[149+i*25,2])
            data=np.fromfile(folder/f'SHOT0{i}.RAW','u1')
            vectors=data[75044:].view('<i2').reshape(200,4)
            count=lambda ref:np.count_nonzero((vectors==ref).all(1))
            sameLegacy=int(np.count_nonzero(raw(level+'-0')[:64000]==data[:64000]))
            row=[level,i,old,yaw,h,count(edges(old,100)),count(edges(old,h)),count(edges(yaw,h)),sameLegacy]
            if i:
                ref=palette[data[:64000].reshape(200,320)]
                frames,errors=[ref],[]
                for version in (6,7):
                    pics=[read(f'motion{version}',level+'-'+str(i),device) for device in ('cpu','metal')]
                    row.extend([float(np.abs(pic[union].astype(int)-ref[union]).mean()) for pic in pics])
                    row.append(np.count_nonzero((pics[0]!=pics[1]).any(2)))
                    frames.append(pics[0])
                    delta=np.abs(pics[0].astype(int)-ref)
                    delta[~union]=0
                    errors.append(np.minimum(delta*3,255).astype('u1'))
                y=(i-1)*220
                sheet.paste(Image.fromarray(np.hstack(frames+errors)),(0,y+20))
                pen=ImageDraw.Draw(sheet)
                for j,label in enumerate([f'{level} DOS yaw {yaw}','TR-006 CPU','TR-007 CPU',
                                          'TR-006 x3 ROI','TR-007 x3 ROI']):
                    pen.text((320*j+4,y+3),label,fill='white')
            else:
                row.extend(['']*6)
            output.append(row)
        out=root/'captures/tr007/world'
        out.mkdir(parents=True,exist_ok=True)
        sheet.save(out/f'turn-{int(level):02d}.png')
    with (docs/'turns7.csv').open('w') as stream:
        out=csv.writer(stream,lineterminator='\n')
        out.writerow('level step priorYaw yaw ceiling prior100 priorHeight currentHeight equalLegacyPixels cpu6 metal6 changed6 cpu7 metal7 changed7'.split())
        out.writerows(output)
    for i in range(4):
        rows=np.array([r[2:9] if not i else r[2:] for r in output if r[1]==i],dtype=float)
        print(i,len(rows),'vectors',rows[:,3:6].sum(0),'equal historical frames',(rows[:,6]==64000).sum(),
              'means',rows[:,7:].mean(0))
    assert len(output)==128

if __name__=='__main__':
    if '--read' not in sys.argv:render()
    verify()
