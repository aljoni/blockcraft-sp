"""Test the actual cartridge in isolated mGBA processes, without editing guest memory."""
from pathlib import Path
import argparse, json, subprocess, sys, tempfile

def check(ok, msg):
    if not ok:
        raise SystemExit(msg)

def main():
    args = argparse.ArgumentParser(description=__doc__)
    args.add_argument('rom', type=Path)
    args.add_argument('--scene', type=int, default=0)
    args.add_argument('--preset', type=int, default=0)
    a = args.parse_args()
    # Retain results for inspection in a new directory on every run.
    p = Path(tempfile.mkdtemp(prefix='capture-check-', dir='build'))
    print('Writing emulation tests to',p,flush=True)
    def run(name, *options, reject=None):
        command = [sys.executable,'-IB',str(Path(__file__).with_name('expose.py')),
                   str(a.rom),str(a.scene),str(a.preset),str(p/name),*map(str,options)]
        r = subprocess.run(command, text=True, capture_output=True)
        if reject:
            check(r.returncode and reject in r.stderr, str(r))
            print('Rejected as expected.', reject,flush=True)
        else:
            check(r.returncode==0, str(r))
            print(r.stdout,end='',flush=True)
        return r.stdout
    run('baseline')
    run('baseline','--verify')
    run('lcd','--full-lcd','--compare',p/'baseline')
    check('interrupted' in run('recover','--stop-at',32,'--checkpoint-every',16),
          'Requested interruption did not happen')
    state = p/'recover.checkpoint'
    original = state.read_bytes()
    run('recover','--full-lcd',reject='Checkpoint identity mismatch')
    check(state.read_bytes()==original,'Rejected checkpoint changed')
    # Corrupt a private copy in the fresh test directory.
    wrong = bytearray(original)
    wrong[-1] ^= 1
    (p/'damaged.checkpoint').write_bytes(wrong)
    run('damaged',reject='Checkpoint checksum mismatch')
    check((p/'damaged.checkpoint').read_bytes()==wrong,'Damaged checkpoint changed')
    output = run('recover','--pause-at',16,'--compare',p/'baseline')
    check('unpause' in output and 'resume' in output, 'Resume or pause test skipped')
    check(not state.exists(),'Unexpected leftover checkpoint')
    info = json.loads((p/'recover.json').read_text())
    check(info['restores']==1 and info['verified'],'Incomplete restore receipt')
    # Test rejection of a single altered pixel without changing any archived capture.
    for ext in ['.json','.rgb555','.png','-4x.png']:
        data = bytearray((p/('baseline'+ext)).read_bytes())
        if ext=='.rgb555':
            data[0] ^= 1
        (p/('altered'+ext)).write_bytes(data)
    run('altered','--verify',reject='Native buffer or ROM checksum differs')
    print('PASS. Three independent mGBA paths produced',info['framebuffer_sha256'])

if __name__=='__main__':
    main()
