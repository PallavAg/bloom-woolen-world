from fungi import *
tracks()
forest()
from ramble import path
path()
s.group('An invitation')
for i in range(10):
    t=i/9.
    y=2.18+t*7.91
    x=midline(y)-radius(y)*1.354-.146*cos(i*1.43)
    z=level(y)+.677+.131*sin(4.32*t)
    haze((x,y,z),rnd(.182,.389),rnd(.836,1.244),1,t)
s.group('Between the trees')
for i in range(290):
    x=rnd(-11.,15.)
    y=rnd(-3.,22.)
    z=rnd(-2.62,7.4)
    if abs(x-midline(y))<1.:continue
    haze((x,y,z),rnd(.043,.156),rnd(.14,.744),2,rand())
import wisps
wisps.moss(s)
save()
