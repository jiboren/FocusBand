import json,sys
with open(sys.argv[1],encoding='utf8') as f:
 empty,pulse,report,wave,*stream,stale=map(json.loads,f)
assert empty['demo'] is False and empty['goal']==20000 and empty['restTargetSec']==10 and empty['totalTargetSec']==60
assert empty['ecgEnabled'] is False and empty['environmentEnabled'] is False
assert empty['ppgOnline'] is False and empty['ppgSamples']==0 and empty['ppgErrors']==0
assert all(empty[k] is None for k in ['ecg','hrv','moving','heartRate','pulseRate','spo2','environment'])
assert pulse['pulseRate']==73 and pulse['heartRate'] is None and pulse['spo2'] is None
assert len(stream)==20
seq=0
for i,d in enumerate(stream):
 assert not d['lost'] and not d['demo'] and len(d['samples'])==188-i%2
 for sample in d['samples']:
  seq+=1
  assert sample[0]==seq and sample[2]==2048 and sample[3]==0
 assert d['after']==seq
assert seq==3750
print("PASS: 20 simulated 750 ms requests, 3750 samples, pulse and ECG flags")
assert report['task']=='Math "Q"' and report['memo']=='Step 8' and not report['demo']
assert report['ms']==28000 and report['restMs']==10000 and report['rests']==report['skips']==1
assert wave['lost'] and len(wave['samples'])==256 and wave['samples'][0][3]==1
assert all(stale[k] is None for k in ['ecg','hrv','moving','heartRate','pulseRate','spo2','environment'])
print("PASS: report, JSON escaping, ECG overflow, stale values")
