"""Single take of button-driven mGBA. No scene substitutions or added audio."""
import subprocess as sp
from pathlib import Path
rate='16777216/561792'
ff=['ffmpeg','-v','error','-y','-nostdin','-threads','1','-filter_threads','1']
with open('reports/Tour.txt','wb') as out,sp.Popen(['build/tour'],stdout=sp.PIPE,stderr=out) as emu:
    sp.run(ff+['-f','rawvideo','-pixel_format','rgb0','-s','240x160','-framerate',rate,'-i','pipe:0','-vf',
            'scale=960:640:flags=neighbor,format=yuv420p','-c:v','libx264','-crf','14','-preset','veryfast','-threads','1',
            'build/take.mp4'],stdin=emu.stdout,check=True)
    assert emu.wait()==0
sp.run(ff+['-i','build/take.mp4','-f','s16le','-ar','32768','-ac','2','-i','build/tour.pcm',
           '-af','highpass=f=23,volume=2','-c:v','copy','-c:a','aac','-b:a','128k','-movflags','+faststart','media/Estuary.mp4'],check=True)
sp.run(['python3','-IB','tools/png.py']+[l.split()[0] for l in Path('reports/Tour.txt').read_text().splitlines() if ' at scan ' in l],check=True)
