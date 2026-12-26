"""The two little carp. Rounded bubbles pan across a cushion of wet silk."""
from score import *
def splash(leaving):
    sec=1.38
    y=stereo(sec)
    t=line(sec)
    pos=-.328 if leaving else -.067
    for j in range(2):
        soft=noise(t,188.,1090.)*.447+noise(t,926.,5210.)*.201+noise(t,180.,450.)*.481
        prof=bell(t,.031 if leaving else .019,.042 if leaving else .011,.106 if leaving else .135)
        y[:,j]+=.116*soft*prof
    for k in range(21):
        pitch=u(448.,1761.) if k else (428. if leaving else 231.)
        bend=.59 if leaving else .366
        sec=.21
        w=line(sec)
        moment=u(.029,.091)
        drift=1.+bend*w/moment
        drop=np.sin(tau*pitch*w*drift)*bell(w,0,.0033,.019 if k else .036)
        place(y,u(.046,.394) if k else .008,drop,.15 if k==0 else u(.005,.031),pos+u(-.34,.341))
    bellows=noise(t,179.,706.)*bell(t,.0,.014,.06)
    place(y,.018,bellows,.061,pos)
    place(y,.124,tine(81 if leaving else 74),.025,pos)
    save('Plip' if leaving else 'Splosh',room(y,.194,1.06),.097 if leaving else .116,.71)
if __name__=='__main__':
    splash(True)
    splash(False)
