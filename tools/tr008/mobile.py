"""Feed controlled mobile lights to the original selector for wall 11-2, pixel (70,95)."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1]/'tr006/table'))
from dos import DOS, SI

dos = DOS()
table = Path('research/tr005/turn/11/dos/SHOT02.RAW').read_bytes()[67368:71464]
dos.write(0x8b0a, 0)
dos.write(0x8949, 0)
dos.write(0x3014, 3456, 3456, 9088, 9216)
for radius, offset, expected in [(0, 0, 110), (300, 180, 187), (500, 300, 57),
                                 (1000, 600, 57), (500, -300, 110)]:
    mobile = [(9152,3456-offset,radius)] if radius else []
    dos.lamps([(9792,2225,1100)],mobile)
    delta = dos.run(0xc339, regs=((SI,0x3000),))
    row = dos.read(0x65f2) >> 8
    assert delta == 0 and table[256*row+22] == expected
    print(mobile, 'row', row, 'index', table[256*row+22])
