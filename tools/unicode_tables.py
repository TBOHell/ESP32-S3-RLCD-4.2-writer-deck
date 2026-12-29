"""Generate compact grapheme properties from the Unicode 17.0.0 UCD."""
from pathlib import Path
import sys

src = Path(sys.argv[1])
classes = 'Other CR LF Control Extend ZWJ Regional_Indicator Prepend SpacingMark L V T LV LVT'.split()
props = bytearray(0x110000)
for name in ('GraphemeBreakProperty','emoji-data','DerivedCoreProperties'):
    for line in (src/(name+'.txt')).read_text().splitlines():
        item = line.partition('#')[0].strip()
        if not item:
            continue
        span, field, *tail = [s.strip() for s in item.split(';')]
        if field in ('LV','LVT'):
            continue  # Hangul syllables are calculated directly
        if name == 'GraphemeBreakProperty':
            bits = classes.index(field)
        elif field == 'Extended_Pictographic':
            bits = 16
        elif field == 'InCB':
            bits = {'Consonant':32,'Linker':64,'Extend':128}[tail[0]]
        else:
            continue
        bounds = span.split('..')
        for i in range(int(bounds[0],16),int(bounds[-1],16)+1):
            props[i] |= bits

print('// Generated from Unicode 17.0.0 by tools/unicode_tables.py. See UNICODE-LICENSE.')
print('static constexpr Range ranges[]={')
start = 0
for i in range(1,len(props)):
    if props[i]!=props[start]:
        if props[start]:
            print('  {0x%x,0x%x,%d},'%(start,i-1,props[start]))
        start=i
print('};')
print('static constexpr Accent accents[]={')
for line in (src/'UnicodeData.txt').read_text().splitlines():
    fields=line.split(';')
    cp=int(fields[0],16)
    parts=fields[5].split()
    if cp<=0x17f and len(parts)==2 and not parts[0].startswith('<'):
        base,mark=[int(x,16) for x in parts]
        if base<128:
            print('  {%d,%d,%d},'%(base,mark,cp))
print('};')
