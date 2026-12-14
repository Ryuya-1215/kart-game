"""JSON front end and JPEG codec for the C++ surface generator."""
import argparse, csv, json, subprocess
from pathlib import Path
from PIL import Image, ImageStat

root=Path(__file__).resolve().parent
kinds=['asphalt','concrete','stone','snowwall','sanddune']
p=argparse.ArgumentParser()
p.add_argument('files',type=Path,nargs='+')
p.add_argument('--size',type=int,choices=[512,1024,2048],default=2048)
p.add_argument('--out',type=Path,default=Path('output'))
args=p.parse_args()
out=args.out
for sub in ['assets','previews']:
    (out/sub).mkdir(parents=True,exist_ok=True)
def run(params,data=None):
    return subprocess.run([str(root/'surface'),*map(str,params)],input=data,stdout=subprocess.PIPE,check=True).stdout
def render(file):
    d=json.loads(file.read_text())
    name=file.stem
    n=args.size
    params=[d['seed'],kinds.index(d['type']),n,d['frequency'],d['meters'],d['relief'],d['roughness'],d['detail'],d['weather'],*d['rgb']]
    if d['meters']<=0 or not 1<=d['frequency']<=2048 or len(d['rgb'])!=3:
        raise ValueError(file)
    raw=run(params)
    decoded=bytearray()
    start=0
    sizes=[]
    for suffix,mode in [('basecolor','RGB'),('normal','RGB'),('roughness','L')]:
        path=out/'assets'/f'{name}_{suffix}.jpg'
        end=start+n*n*len(mode)
        im=Image.frombytes(mode,(n,n),raw[start:end])
        start=end
        for q in range(92,85,-2):
            im.save(path,quality=q,subsampling=0,optimize=True)
            if path.stat().st_size<=3000000: break
        else: raise ValueError(f'oversize {path}')
        sizes.append(path.stat().st_size)
        with Image.open(path) as check:
            assert check.size==(n,n) and check.mode==mode
            decoded.extend(check.tobytes())
            if suffix=='basecolor':
                avg=ImageStat.Stat(check).mean
    w=min(n,1024)
    proofs=run(['proof',n,w],decoded)
    for i,tag in enumerate(['tile3x3','day','evening']):
        size=w*w*3
        im=Image.frombytes('RGB',(w,w),proofs[i*size:(i+1)*size])
        im.save(out/'previews'/f'{name}_{tag}.jpg',quality=92,optimize=True,subsampling=0)
    return [name,d['meters'],*[round(x,2) for x in avg],round(sum(avg)/3,2),*sizes]
with (out/'measurements.csv').open('w',newline='') as f:
    writer=csv.writer(f)
    writer.writerow(['name','meters','R','G','B','mean_sRGB','basecolor_bytes','normal_bytes','roughness_bytes'])
    for file in args.files:
        row=render(file)
        writer.writerow(row)
        print(*row,flush=True)
