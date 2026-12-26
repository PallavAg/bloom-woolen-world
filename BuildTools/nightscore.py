"""Forest and flight effects."""
from score import *
def reed(note,sec,delay=0):
    # The breath lags the wooden attack and bends up softly into the note.
    t=line(sec); f=hz(note)
    wobble=.147*np.sin(t*tau*4.67+.118*np.sin(t*13.))*ease(t/.337)
    a=t*tau*f+wobble+.742*np.exp(-t*19.)+.07*np.sin(t*7.2)
    src=np.sin(a)+.196*np.sin(a*2.003)+.073*np.sin(a*3.+.979)+.057*np.sin(a*4.)
    src+=.027*noise(t,450,1690)+.011*noise(t,1320,4313)
    return (src*(.82+.099*np.sin(t*5.+.64)+.053*np.sin(29.*t))*ease(t/.147)*ease((sec-t)/.392)).astype('float32')
def grove():
    # A slow, wide bed of moss and rubbed bark with calls passed between the caps.
    y=stereo(29.)
    t=line(29.)
    for k in range(2):
        low=noise(t,122,379)*.041+noise(t,318,1713)*.015+noise(t,1197,7217)*.004
        y[:,k]+=low*(.774+.236*np.sin(t*.71+.431*k)+.157*np.sin(t*1.37+.14))
    for j in range(41):
        t=line(.735)
        ch=hz(int(rng.choice([90,93,95,98,102])))
        a=t*tau*ch+2.3*np.sin(t*21.)
        env=bell(t,.018,.036,.176)*(.512+.445*np.sin(181.*t))
        place(y,u(0.,28.),(.018*np.sin(a)+.007*np.sin(2.036*a))*env,u(.31,.87),u(-.948,.946))
    for j in range(5):
        at=j*5.1+1.38
        for k,n in enumerate(([81,78,76],[74,71],[69,66,71],[66,64],[69,74])[j]):
            place(y,at+.403*k,reed(n,.65),.019 if k==0 else .014,(-.77 if j%2 else .731))
    save('Grove',room(close_ring(y,1.),.413,3.23,True),.096,.58)
    t=line(13.);y=stereo(13.)
    for k in range(2):
        gust=.517+.389*np.sin(1.97*t+.137*k)+.153*np.cos(4.31*t)
        y[:,k]+=gust*(.048*noise(t,61,310)+.027*noise(t,348,1431)+.009*noise(t,1981,7213))
    save('Rush',close_ring(y,1.),.114,.591)
    t=line(.842);y=stereo(.842)
    for k in range(2):
        x=bell(t,.023+k*.019,.112,.127)*(.678*noise(t,84,453)+.265*noise(t,250,2112))
        x+=bell(t,.26,.083,.11)*noise(t,634,4100)*.105
        y[:,k]=x*ease((.842-t)/.167)
    save('Wing',room(y,.179,.811),.133,.71)
    y=stereo(6.1)
    for j,n in enumerate([62,69,71,74,78,81,83,86]):
        place(y,.026+j*.165,tine(n),.11,-.57+j*.159)
        place(y,.001+j*.128,hammer(n-12,True),.119,.57-j*.159)
        place(y,1.712-j*.148,bow(n-12,276),.021,.419-.123*j)
    place(y,.237,reed(69,2.092),.081,-.211)
    save('Keyhole',room(y,.523,3.44),.117,.69)
if __name__=='__main__':
    grove()
