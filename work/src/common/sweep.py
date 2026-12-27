"""Deterministic test stimulus. No normalization in the playback path."""
import wave, math, array, sys, pathlib
fs=48000
pcm=array.array("h")
def silence(ms): pcm.extend([0]*(ms*48))
def chirp(a,b,ms,gain,ramp):
    n=ms*48
    k=math.log(b/a)/n
    for i in range(n):
        fade=math.sin(math.pi/2*min(1,i/(48*ramp),(n-1-i)/(48*ramp)))**2
        pcm.append(round(32767*gain*fade*math.sin(2*math.pi*a/(fs*k)*math.expm1(k*i))))
silence(450)
chirp(5000,20000,700,.105,10)
silence(450)
chirp(20,20000,8000,.178,5)
silence(600)
chirp(5000,20000,700,.105,10)
silence(400)
assert len(pcm)==542400
if sys.byteorder!="little": pcm.byteswap()
with wave.open(str(pathlib.Path(__file__).with_name("sweep.wav")),"wb") as out:
    out.setparams((1,2,fs,0,"NONE","NONE"))
    out.writeframes(pcm.tobytes())
