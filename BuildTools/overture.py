"""Yarn motion and impact sounds."""
from score import *

def opening():
    y=stereo(9.03)
    # Inverse of ScoreTime in Prologue.cpp. Retiming the beginnings of
    # notes leaves the felted attacks and the ringing tails at natural pitch.
    def cue(t):
        if t<=1.8:return t/2.25
        if t>=2.84:return t-1.4
        return 1.44-.512*(np.sqrt(1.+(2.84-t)*3.90625)-1.)
    # A roll in the stereo field, with quiet wool brushes and the soft
    # brush of a flyaway against the camera at the edge of the cover.
    for start,duration,gain,pos,edge in ((.027,1.673,.011,.63,-.45),(.336,1.928,.029,.477,-.683),
                                 (1.841,1.623,.021,-.634,-.151),(3.236,2.024,.021,-.321,.064),
                                 (4.982,1.958,.022,.06,.593),(6.596,1.271,.019,.516,.577)):
        start,duration=cue(start),cue(start+duration)-cue(start)
        t=line(duration)
        f=t/duration
        pulse=.76+.124*np.sin(tau*(9.+3.92*np.sin(f*3.87))*t)+.146*np.sin(t*81.)
        r=noise(t,168.,590.)*.69+noise(t,568.,2447.)*.323+noise(t,2729.,7406.)*.105
        place(y,start,(np.sin(pi*f)**1.384)*r*pulse,gain,pos+(edge-pos)*ease(f))
    for i in range(19):
        t=line(.196)
        at=cue(4.865+.052*i)
        click=.263*noise(t,820,3201)+.41*noise(t,195.,493.)+.394*np.sin(t*tau*(331+i*6))
        place(y,at,click*bell(t,0.,.0019,.019),.045,.025+.014*i)
    # A little current opens from the distance to the near bank before
    # the first landing. Two quiet eddies answer the crossing later on.
    for at,sec,start,end,gain in [(2.652,.742,-.26,.63,.041),(5.107,.529,-.08,.32,.025)]:
        w=line(sec)
        f=w/sec
        flow=noise(w,254.,986.)*.53+noise(w,1058.,3869.)*.21
        flow*=np.sin(pi*f)**1.62*(.78+.19*np.cos(21.*w)+.061*np.sin(47.*w))
        place(y,cue(at),flow,gain,start+(end-start)*ease(f))
        for j,n in enumerate([74,81,78,86,81]):
            pos=.131+.147*j
            t=line(.15)
            drop=np.sin(tau*hz(n)*t*(1.+t*4.31))*bell(t,0.,.004,.021)
            place(y,cue(at)+sec*pos,drop,gain*.47,start+(end-start)*pos)
    # A wool core compresses with a low, rounded attack and a soft brush.
    # Time each one to the change in direction of the ball, in score time.
    for at,force,side in [(3.411,1.,-.258),(3.913,.55,-.169),(4.226,.21,-.18),
                          (5.075,.66,.054),(5.351,.24,.136),(5.942,.39,.346)]:
        w=line(.33)
        thud=np.sin(tau*(109.*w+1.71*(1.-np.exp(-w*38.))))*bell(w,0.,.0041,.048)
        fluff=(noise(w,139.,486.)+.238*noise(w,621.,2987.))*bell(w,0.,.0026,.027)
        place(y,cue(at)-.006,thud+.59*fluff,.157*force,side)
    y=room(y,.28,1.41)
    y[-S:]*=ease(1.-line(1.))[:,None]
    save('Spindle',y,.042,.69)
if __name__=='__main__':
    opening()
