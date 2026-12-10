import struct,sys,pathlib
b=pathlib.Path(sys.argv[1]).read_bytes()
assert len(b)>=40 and b[:4]==b'\0PBP', 'invalid PBP magic'
v,*offset=struct.unpack_from('<9I',b,4)
assert 40<=offset[0] and offset==sorted(offset) and offset[-1]<=len(b)
assert offset[6]<offset[7], 'empty executable'
assert b[offset[6]:offset[6]+4] in (b'\x7fELF',b'~PSP'), 'invalid embedded program'
print('PBP header and embedded executable present:',len(b),'bytes')
