import wave, numpy as np, pathlib, csv, subprocess, shutil, sys, tempfile
root=pathlib.Path(__file__).resolve().parents[1]
src=root/'common/sweep.wav'
exe=pathlib.Path(sys.argv[1]).resolve()
x=np.frombuffer(src.read_bytes()[44:],dtype='<i2').astype(float)
rng=np.random.default_rng(123)
def case(name,signals,expected):
    with tempfile.TemporaryDirectory() as d:
        p=pathlib.Path(d)
        shutil.copy(src,p/'sweep.wav')
        for i,y in enumerate(signals,1):
            with wave.open(str(p/f'take-{i:02}.wav'),'wb') as f:
                f.setparams((1,2,48000,0,'NONE','NONE'))
                f.writeframes(np.clip(np.rint(y),-32768,32767).astype('<i2').tobytes())
        result=int(subprocess.check_output([exe,d]))
        q=list(csv.DictReader(open(p/'quality.csv')))
        print(name,result,[r['status'] for r in q])
        assert result==expected,q
        if expected<3:
            assert not (p/'response.csv').exists()
            return
        rows=list(csv.DictReader(open(p/'response.csv')))
        assert len(rows)==121 and float(rows[0]['frequency_hz'])==20 and float(rows[-1]['frequency_hz'])==20000
        return rows,q
def delay(y,i):return np.pad(y,(13428+i*121,24000))
clean=[delay(x*.4,i) for i in range(5)]
rows,q=case('gain',clean,5)
assert max(abs(float(r['transfer_db'])-20*np.log10(.4)) for r in rows)<.02
fir=np.convolve(x,[.37,.18])
rows,q=case('known FIR + noise',[delay(fir,i)+rng.normal(0,1,len(delay(fir,i))) for i in range(5)],5)
def expected_hz(hz):
    f=np.linspace(max(20,hz*2**(-1/6)),min(20000,hz*2**(1/6)),3000,endpoint=False)
    return 10*np.log10(np.mean(abs(.37+.18*np.exp(2j*np.pi*f/48000))**2))
err=[abs(expected_hz(float(r['frequency_hz']))-float(r['transfer_db'])) for r in rows if r['status']=='ok']
print('FIR tested bands',len(err),'median/max abs dB',np.median(err),max(err))
assert len(err)>=118 and max(err)<.35
def drift(rate):
    a=np.fft.rfft(x);u=np.fft.irfft(a,len(x)*6)*6
    t=np.arange(round(len(x)*rate))*6/rate
    return delay(np.interp(t,np.arange(len(u)),u)*.25,1)
rows,q=case('drift + clipping + silence',[drift(1.00025),drift(.99975),clean[0],clean[0]*30,clean[0]*0],3)
print('estimated ppm',q[0]['drift_ppm'],q[1]['drift_ppm'])
assert abs(float(q[0]['drift_ppm'])-250)<3 and abs(float(q[1]['drift_ppm'])+250)<3
assert max(abs(float(r['relative_db'])) for r in rows)<.3
case('level outlier',clean[:4]+[clean[4]*.25],4)
case('missing + noise + truncated',clean[:2]+[rng.normal(0,200,len(clean[0])),clean[0][:98000]],2)
case('drift limit',[drift(1.002)]+clean[:4],4)
noise=[v+rng.normal(0,1700,len(v)) for v in clean]
case('high ambient noise',noise,0)
rows,q=case('RMS average',[clean[0]*k for k in (.7,.85,1,1.15,1.3)],5)
expected=20*np.log10(.4)+10*np.log10(np.mean(np.square([.7,.85,1,1.15,1.3])))
assert max(abs(float(r['transfer_db'])-expected) for r in rows)<.01
echo=np.pad(x,(0,960))*.3+np.pad(x,(960,0))*.09
rows,q=case('20ms echo',[delay(echo,i) for i in range(5)],5)
assert abs(float(rows[80]['transfer_db'])-10*np.log10(.3**2+.09**2))<.2
partial=[v+rng.normal(0,270,len(v)) for v in clean]
rows,q=case('noisy high bands',partial,5)
assert rows[-1]['status']=='insufficient' and rows[-1]['relative_db']==''
print('PASS')
