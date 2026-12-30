"""Fresh unclocked launches reserved for the final selector regression."""
import sys
import itertools
from archive import read, POINTER
from diff import main, pose_string
from trace import run

NEW = [('reserve2',2,-49,13,None), ('reserve3',3,-17,24,None), ('reserve4',4,33,17,None),
       ('reserve5',5,-25,-35,None), ('reserve6',6,-18,23,None)]

# First batch used for diagnosis after the pivot contact was discovered.
# Launch these five new placements only after the final code freeze.
FINAL = [('final2',2,-14,31,None), ('final3',3,19,-8,None), ('final4',4,26,-32,None),
         ('final5',5,17,-23,None), ('final6',6,-21,-29,None)]

if __name__ == '__main__':
    final = '--final' in sys.argv
    if final:
        sys.argv.remove('--final')
        NEW=FINAL
    if len(sys.argv)>1:
        for i in map(int,sys.argv[1:]):
            run(*NEW[i-2])
    else:
        for label,kind,x,y,_ in NEW:
            rows,draws,seed,_=read(label)
            print(label,seed,[(hex(owner),len(list(g))) for owner,g in itertools.groupby(r[3] for r in rows)])
            print(pose_string(kind,[draws[j].actor(POINTER[kind])[5] for j in range(3 if kind<4 else 2,94,2)]))
        main(NEW,'final-' if final else 'reserve-')
