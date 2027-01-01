"""Lossless silent masters and integer-scaled screening files from verified ROM frames."""
import argparse,hashlib,json,os,subprocess as sp,sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from farm import files,sha,load,write,require
import rgb555

media=Path('media')
ff=['ffmpeg','-nostdin','-loglevel','error','-y','-threads','1','-filter_threads','1','-filter_complex_threads','1']
def encoder(path,fps,master):
    cmd=ff+['-f','rawvideo','-s','240x160' if master else '960x640','-pix_fmt','rgb24','-framerate',fps,'-i','-','-an','-threads','1']
    if master:cmd+=['-c:v','libx264rgb','-crf','0','-preset','veryfast']
    else:cmd+=['-c:v','libx264','-pix_fmt','yuv420p','-preset','veryfast','-crf','13','-movflags','+faststart']
    return sp.Popen(cmd+[str(path)],stdin=sp.PIPE)
def probe(path,count):
    data=json.loads(sp.check_output(['ffprobe','-v','error','-count_packets','-show_streams','-of','json',str(path)]))
    streams=data['streams']
    require(len(streams)==1 and streams[0]['codec_type']=='video' and int(streams[0]['nb_read_packets'])==count,'track/length')
    return streams[0]['r_frame_rate']
def cut(name):
    edit=load(Path('cinema/edit.json'))[name]
    rate,den=edit['fps'];fps=f'{rate}/{den}'
    master=media/(name+'.mkv')
    records=[];acc=hashlib.sha256()
    process=encoder(master,fps,True)
    rom=sha(Path('OpenSP-Cinema.gba').read_bytes())
    for group,a,b,c in edit['cuts']:
        for i in range(a,b,c):
            p,s,_,j=files(media/group,i);info=load(j);raw=p.read_bytes()
            require(info['verified'] and info['frame']==i and info['framebuffer_sha256']==sha(raw)
                    and info['world_state_sha256']==sha(s.read_bytes()) and info['rom_sha256']==rom,'invalid input')
            records.append([str(j.relative_to(media)),sha(j.read_bytes())])
            data=rgb555.rgb(raw);acc.update(data);process.stdin.write(data)
    process.stdin.close();require(process.wait()==0,'master encoder')
    probe(master,len(records))
    # Read back each pixel in order. This checks that the master stayed lossless.
    p=sp.Popen(ff+['-i',str(master),'-f','rawvideo','-pix_fmt','rgb24','-threads','1','-'],stdout=sp.PIPE)
    test=hashlib.sha256()
    while True:
        block=p.stdout.read(1<<20)
        if not block:break
        test.update(block)
    require(not p.wait() and test.digest()==acc.digest(),'master decode failed')
    screening=media/(name+'.mp4')
    out=encoder(screening,fps,False)
    def card(kind,count):
        if not count:return
        data=sp.check_output(['build/slate',kind])
        require(len(data)==960*640*3,'slate')
        for i in range(count):out.stdin.write(data)
    first,last=(36,60) if name=='awakens' else (0,0)
    card('in',first)
    up=sp.Popen(ff+['-i',str(master),'-vf','scale=960:640:flags=neighbor','-f','rawvideo','-pix_fmt','rgb24','-threads','1','-'],stdout=out.stdin)
    require(up.wait()==0,'integer scale')
    card('out',last)
    out.stdin.close();require(out.wait()==0,'screening encode failed')
    actual=probe(screening,first+len(records)+last)
    write(media/(name+'.json'),dict(edit,master_rgb_sha256=acc.hexdigest(),records=records,head=first,tail=last,screening_fps=actual))
    print('PASS silent',name,len(records),'lossless RGB frames decoded exactly, screening',actual,'fps,',first+last,'title frames')
if __name__=='__main__':
    for name in sys.argv[1:]:cut(name)
