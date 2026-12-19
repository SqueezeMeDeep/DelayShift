"""Exercise real dock markup and requests with simulated output status."""
from pathlib import Path
from playwright.sync_api import sync_playwright
import argparse, json, os

parser=argparse.ArgumentParser()
parser.add_argument('browser',nargs='?',default=os.getenv('CHROMIUM'))
parser.add_argument('--shots',type=Path)
args=parser.parse_args()
root=Path(__file__).resolve().parents[1]
doc=(root/'dock.html').read_text()
key='1'*32
visits=[]
def route(req):
    r=req.request
    if r.url.endswith('/'):
        req.fulfill(body=doc,content_type='text/html')
    elif r.url.endswith('favicon.ico'):
        req.abort()
    else:
        assert r.headers['x-delayshift']==key
        if r.method=='POST':
            visits.append(r.url.split('17843')[1])
            req.fulfill(json={'accepted':True})
        else:req.fulfill(json=state)

state=dict(outputs=[],seconds=60,target=0,custom=0,profile=0,message='',preparing=0)
with sync_playwright() as p:
    b=p.chromium.launch(executable_path=args.browser,headless=True)
    page=b.new_page(viewport={'width':370,'height':720})
    page.set_default_timeout(4500)
    errors=[]
    page.on('pageerror',lambda e:errors.append(str(e)))
    page.route('http://127.0.0.1:17843/**',route)
    page.goto('http://127.0.0.1:17843/#'+key)
    def loc(name):return page.locator('#'+name)
    def render(**changes):
        state.update(changes)
        page.evaluate('s=>render(s)',state)
    def check(label):
        for w in (245,320,370,455):
            page.set_viewport_size({'width':w,'height':730})
            assert page.evaluate('document.documentElement.scrollWidth<=innerWidth'),(label,w)
        if args.shots:
            page.set_viewport_size({'width':370,'height':700})
            page.screenshot(path=args.shots/(label+'.png'),full_page=True)
    page.wait_for_function("document.querySelector('#tag').textContent==='Offline'")
    assert loc('apply').is_disabled()
    page.locator('#video summary').click()
    assert loc('profile').input_value()=='1'
    for number,label in [(16,'936p60'),(17,'936p30'),(18,'864p60'),(19,'864p30')]:
        loc('profile').select_option(str(number))
        assert loc('profile').locator('option:checked').inner_text().startswith(label)
        loc('choose').click()
        page.wait_for_timeout(380)
        assert '/choose/mute/'+str(number) in visits
    loc('profile').select_option('102')
    loc('audio').check()
    loc('choose').click()
    page.wait_for_timeout(380)
    assert '/choose/audio/102' in visits
    check('import')
    render(preparing=1,canCancel=1,message='Preparing file 1 of 8. Keep OBS open.')
    assert loc('cancel').is_visible() and not loc('choose').is_visible()
    loc('cancel').click()
    page.wait_for_timeout(380)
    assert '/cancel' in visits
    render(preparing=0,canCancel=0,custom=1,sound=1,duration=62000,profile=102,
           clip='clip & <video> ' + 'a'*80 + '.mp4',message='Your video is ready.')
    assert page.locator('#clipName video').count()==0
    check('ready')
    page.on('dialog',lambda d:d.accept())
    loc('reset').click()
    page.wait_for_timeout(380)
    assert '/reset' in visits
    track=dict(name='Twitch',format='1920x1080-60',status='Live',warning=0,ms=0,mb=0,left=0,multi=1,index=0,codec='H.264')
    render(outputs=[track],message='',custom=0,profile=0)
    assert loc('apply').is_enabled() and not loc('choose').is_visible()
    page.locator('#video summary').click()
    loc('seconds').fill('601')
    assert loc('apply').is_disabled()
    loc('seconds').fill('200')
    loc('apply').click()
    page.wait_for_timeout(380)
    assert '/delay/200' in visits
    render(seconds=200,target=200,outputs=[dict(track,ms=192000,left=8,mb=123,status='Adding delay')])
    assert loc('left').inner_text()=='00:08 left' and loc('tag').inner_text()=='Buffering'
    assert loc('apply').is_disabled() and loc('end').is_enabled()
    check('buffer')
    loc('end').click()
    page.wait_for_timeout(380)
    assert '/end' in visits
    render(target=0,outputs=[track,dict(track,index=1,warning=1,status='Stale A/V',format='852x480-30')])
    assert loc('apply').is_disabled() and loc('tag').inner_text()=='Check outputs'
    check('warning')
    render(outputs=[track],late=1)
    assert 'late' in loc('notice').inner_text()
    page.goto((root/'dock.html').as_uri())
    assert loc('apply').is_disabled() and loc('choose').is_disabled()
    assert not errors,errors
    b.close()
print('PASS dock at 245 to 455 px, import, reset, cancellation, range limits, countdown, stale outputs, late attachment and disconnection')
