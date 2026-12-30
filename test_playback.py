"""Simulate delayed dialogs without sending input to the compositor."""
from pathlib import Path
import runpy
from unittest.mock import Mock, patch

play = runpy.run_path(str(Path(__file__).with_name('awt')))['play']
main = dict(app='discord', address='0x1', offsets=[10,20], key='mouse:272')
dialog = dict(main, app='hyprland-share-picker', address='0x2')
desktop = [{'class':'discord','address':'0x1'}, {'class':dialog['app'],'address':'0x2'}]
opened = desktop + [{'class':dialog['app'],'address':'0x3'}]

for mixed in (False,True):
    for timed in (False,True):
        clock=Mock()
        clock.now=0
        clock.monotonic=lambda:clock.now
        clock.sleep=lambda seconds:setattr(clock,'now',clock.now+seconds)
        calls=[]
        def dispatch(_,addr,*args):
            calls.append((addr,clock.now))
            return 'ok'
        def clients():
            return opened if clock.now>=1.15 else desktop
        steps=[dict(w,hold_ms=80,gap_ms=gap) for w,gap in [(main,0),(dialog,1000),(main,500)]]
        events=[dict(w,kind=kind,mask=0,delay=delay) for w in steps
                for kind,delay in [('down',w['gap_ms']),('up',w['hold_ms'])]]
        with patch.dict(play.__globals__,clients=clients,time=clock,ctl=dispatch,plugin_version=lambda:'1'):
            play(dict(timed=timed,timeline=events) if mixed else dict(timed=timed,steps=steps))
        count=2 if mixed or timed else 1
        assert [addr for addr,_ in calls]==[x for x in ('0x1','0x3','0x1') for _ in range(count)]
        if timed:
            assert abs(calls[3][1]-calls[2][1]-.08)<.001
            assert abs(calls[4][1]-calls[3][1]-.50)<.001
print('PASS: delayed dialogs, changed addresses, timing and return to parent')

# A picker can submit and close before the recorded button release.
calls=[]
def submit(_,addr,*args):
    calls.append((addr,args[3]))
    return 'ok'
with patch.dict(play.__globals__,clients=lambda:opened[-1:] if not calls else desktop,
                ctl=submit,plugin_version=lambda:'1'):
    play(dict(timed=False,timeline=[dict(dialog,address='0x3',kind=k,mask=0) for k in ('down','up')]))
assert calls==[('0x3','down')]
print('PASS: closed picker receives no release')
