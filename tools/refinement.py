"""Compare emulator RGB crops. No external imaging library or reference pictures."""
from pathlib import Path
import math
def data(name):
    b=Path('build/'+name+'.rgb').read_bytes()
    assert len(b)==240*160*3
    return b[12*720:128*720]
def rms(a,b):
    return (sum((x-y)**2 for x,y in zip(a,b))/len(a))**.5
print("RGB, 0..255. Crop all columns, rows 12 through 127 excluding overlay and first bands.")
for q in [2,3,4]:
    a,b=data('sample'+str(q)),data('finished'+str(q))
    changed=sum(a[i:i+3]!=b[i:i+3] for i in range(0,len(a),3))
    print(f"Preset {q}, first sample to finished: {changed}/{len(a)//3} pixels changed, RGB RMS change {rms(a,b):.3f}")
print("Different lighting/sampling estimators. This measures change, not accuracy.")
