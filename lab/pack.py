"""Pack the same ARM boot sequence with a distinct, storage-free homebrew ID."""
import sys,runpy,hashlib
from pathlib import Path
data = runpy.run_path('tools/rom.py')['pack'](Path(sys.argv[1]).read_bytes())
data[160:176]=b'BEYOND      4OBV'
data[189]=(-25-sum(data[160:189]))%256
assert sum(data[160:190])%256==231 and len(data)<=32*1024**2
assert all(x not in data for x in (b'SRAM_V',b'FLASH_V',b'FLASH1M_V',b'FLASH512_V',b'EEPROM_V'))
Path(sys.argv[2]).write_bytes(data)
print('Storage-free research image',len(data),hashlib.sha256(data).hexdigest())
