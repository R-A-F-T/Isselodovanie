"""Generate seamless, linear data maps for Alder Falls. All patterns are original."""
import math, random, struct, zlib, sys
from pathlib import Path
out=Path(__file__).resolve().parents[1] / 'Resources' / 'Surface'
if '--district' in sys.argv:
    out=Path(__file__).resolve().parents[1] / 'Intermediate' / 'UralMaps4'
out.mkdir(parents=True,exist_ok=True)
rng=random.Random(3107)
N=512
grid=[[rng.random() for x in range(256)] for y in range(256)]
def n(x,y,k,j=None):
    j=j or k
    X=x*k;Y=y*j; ix=int(X//1);iy=int(Y//1); u=X-ix;v=Y-iy
    u*=u*(3-2*u);v*=v*(3-2*v)
    row0=grid[iy%j];row1=grid[(iy+1)%j]
    return (row0[ix%k]*(1-u)+row0[(ix+1)%k]*u)*(1-v)+(row1[ix%k]*(1-u)+row1[(ix+1)%k]*u)*v
def clamp(v):return max(0,min(1,v))
def png(path, buf):
    def chunk(t,v):return struct.pack('>I',len(v))+t+v+struct.pack('>I',zlib.crc32(t+v)&0xffffffff)
    rows=b''.join(b'\0'+buf[y*N*3:(y+1)*N*3] for y in range(N))
    path.write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',N,N,8,2,0,0,0))+chunk(b'IDAT',zlib.compress(rows,8))+chunk(b'IEND',b''))
for mode in (('Asphalt','Meadow') if '--district' in sys.argv else ('Stone','Soil','Bark','Timber','Steel','Leaf','Water','Ice','Canvas','Glass','Foam')):
    packed=bytearray();height=[]; tau=math.tau
    for yy in range(N):
        y=yy/N
        for xx in range(N):
            x=xx/N; g=n(x,y,128); f=n(x,y,45);m=n(x,y,12);l=n(x,y,4);b=n(x,y,2)
            if mode=='Asphalt':
                # Aggregate embedded in tar, open pores and short irregular cracks.
                grit=n(x,y,251)
                facet=clamp((grit-.52)*4.5)
                pore=clamp((.36-grit)*6.)
                seam=clamp(1-abs(m+g*.055+f*.08-.574)*75)*clamp((l-.51)*8.)
                h=.31+.12*f+.10*g+.19*facet-.20*pore-.39*seam
                shade=.54+.22*g+.24*facet-.17*pore+.07*l-.43*seam
                rough=.65+.22*f+.11*pore-.12*facet
            elif mode=='Meadow':
                # Soil, dry thatch and finely striated blades. Phase wrapping
                # maintains the same tangent across opposite edges of the tile.
                stems=n(x+y+.04*m,y,226,32)
                straw=n(x,y-x+.02*f,39,209)
                patch=clamp((.38*m+.41*l+.21*f-.34)*3)
                root=clamp((stems-.59)*5)*patch
                bits=clamp((straw-.58)*4.3)
                h=.13*l+.12*g+.24*f+.38*root+.16*bits
                shade=.33+.24*f+.11*g+.35*root+.15*bits+.06*patch
                rough=.78+.15*l-.10*bits
            elif mode=='Stone':
                band=.5+.5*math.sin(tau*(10*y+3*x+.67*l+.24*m))
                vein=max(0,(band-.86)*6); mica=clamp((g-.72)*5.5);h=.28*m+.21*f+.27*g+.14*l-.30*vein
                shade=.62+.29*g-.13*vein+.08*l+.13*mica;rough=.68+.24*f-.33*mica
            elif mode=='Soil':
                pebbles=clamp((f-.59)*3);h=.30*l+.25*m+.26*g+.38*pebbles
                shade=.45+.21*m+.2*g+.22*pebbles;rough=.67+.31*f
            elif mode in ('Bark','Timber'):
                lines=n(x+.034*l,y,87,7); rib=(.5+.5*math.sin(tau*(15*x+.64*l+.10*m)))**6
                h=.36*lines+.17*g+.24*f+.38*rib;shade=(.49+.27*lines+.14*g+.13*rib) if mode=='Bark' else (.57+.25*lines+.15*g+.08*rib);rough=.63+.31*m
            elif mode=='Steel':
                pits=clamp((f+.5*m-.94)*2.7); line=n(x,y,12,201)
                h=.10*g+.23*line+.30*pits;shade=.65+.22*g-.25*pits+.08*l;rough=.39+.46*pits+.13*g
            elif mode=='Leaf':
                central=abs((x+.5)%1-.5);v=(.5+.5*math.cos(tau*(8*y+5*central)))**11;h=.12*f+.13*g+.36*v
                shade=.62+.13*g+.14*l+.14*v;rough=.60+.27*f
            elif mode in ('Water','Ice'):
                ridge=abs(math.sin(tau*(8*y+2*x+l+.4*m)));crack=max(0,1-20*abs(m-.49))
                h=.32*ridge+.19*f if mode=='Water' else .05*g+.19*crack
                shade=.68+.2*ridge+.10*f if mode=='Water' else .62+.16*l+.25*crack;rough=.15+.11*f if mode=='Water' else .24+.29*crack
            elif mode=='Canvas':
                weave=(.5+.5*math.cos(tau*96*x))*(.5+.5*math.sin(tau*96*y))
                h=.3*weave+.18*g+.18*l;shade=.67+.18*weave+.09*m;rough=.83+.11*g
            elif mode=='Glass':
                h=.025*f;shade=.83+.12*l+.03*g;rough=.13+.12*f
            else:
                h=.12*f+.3*l;shade=.67+.23*f+.11*g;rough=.57+.18*f
            height.append(h);packed.extend((round(255*clamp(shade)),round(255*clamp(rough)),round(255*clamp(h))))
    normals=bytearray()
    for yy in range(N):
        for xx in range(N):
            dx=(height[yy*N+(xx-1)%N]-height[yy*N+(xx+1)%N])*1.9
            dy=(height[((yy-1)%N)*N+xx]-height[((yy+1)%N)*N+xx])*1.9
            mag=math.sqrt(dx*dx+dy*dy+1)
            normals.extend(round(127.5*(1+v/mag)) for v in (dx,dy,1))
    png(out/(mode+'_Surface.png'),packed);png(out/(mode+'_Normal.png'),normals)
    print(mode,flush=True)
