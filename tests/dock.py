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

state=dict(detected=1,outputs=[],seconds=60,target=0,custom=0,profile=0,message='',preparing=0)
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
    if args.shots:
        render(seconds=5)
        page.locator('main').screenshot(path=args.shots/'offline.png')
        render(seconds=60)
    page.locator('#video summary').click()
    assert loc('profile').count()==0
    render(detected=1,detectedLabel='1920x1080 at 60 fps H.264')
    assert '1920x1080' in loc('auto').text_content()
    render(detected=0,detectedLabel='',detectIssue='AV1 is unsupported.')
    assert loc('choose').is_disabled() and 'AV1' in loc('formatHelp').inner_text()
    for number,label in [(16,'1664x936'),(18,'1536x864'),(101,'Enhanced up to 1080p60'),(102,'Enhanced up to 1440p60 HEVC')]:
        render(detected=number,detectedLabel=label,detectIssue='')
        assert label in loc('auto').text_content()
        loc('choose').click()
        page.wait_for_timeout(380)
        assert visits[-1]=='/prepare/0/0/0/0/0'
    check('automatic')
    loc('audio').check()
    loc('volume').fill('40')
    assert loc('percent').inner_text()=='40%'
    loc('corner').select_option('4')
    loc('color').select_option('2')
    loc('choose').click()
    page.wait_for_timeout(380)
    assert '/prepare/0/40/4/2/60' in visits
    check('import')
    render(preparing=1,canCancel=1,message='Preparing file 1 of 8. Keep OBS open.')
    assert loc('cancel').is_visible() and not loc('choose').is_visible()
    loc('cancel').click()
    page.wait_for_timeout(380)
    assert '/cancel' in visits
    render(preparing=0,canCancel=0,custom=1,sound=1,duration=62000,profile=102,
           clip='clip & <video> ' + 'a'*80 + '.mp4',message='Your video is ready.')
    assert page.locator('#clipName video').count()==0
    assert 'Ready' in loc('fileInfo').inner_text()
    check('ready')
    loc('preview').click()
    page.wait_for_timeout(380)
    assert '/preview' in visits
    loc('reset').click()
    loc('discard').click()
    page.wait_for_timeout(380)
    assert '/reset' in visits
    loc('test').click()
    page.wait_for_timeout(380)
    assert '/test/60' in visits
    render(demo=1,demoState='Adding delay',demoTime=1,demoLeft=59,demoSeconds=60)
    assert loc('tag').inner_text()=='Offline test' and '00:59' in loc('offline').inner_text()
    loc('test').click()
    page.wait_for_timeout(380)
    assert visits[-1]=='/end'
    render(demo=0)
    track=dict(name='Twitch',format='1920x1080-60',status='Live',warning=0,ms=0,mb=0,left=0,multi=1,index=0,codec='H.264')
    render(outputs=[track],message='',custom=0,profile=0)
    assert loc('apply').is_enabled() and not loc('choose').is_visible()
    render(custom=1,outputs=[dict(track,fallback=1)],adapting=1,converting='1280x720 at 60 fps H.264')
    assert '1280x720' in loc('reason').inner_text() and loc('apply').is_enabled()
    assert loc('tag').inner_text()=='Live' and loc('cancel').is_visible()
    render(adapting=0,target=60,missing='1280x720 at 60 fps H.264')
    assert 'after this delay' in loc('reason').inner_text() and 'countdown' in loc('reason').inner_text()
    render(target=0,missing='',adaptIssue='Automatic preparation paused.')
    loc('retryVideo').click()
    page.wait_for_timeout(380)
    assert visits[-1]=='/retry-video'
    render(overlay=30,outputs=[track],adaptIssue='')
    assert '00:30' in loc('reason').inner_text() and not loc('retryVideo').is_visible()
    render(overlay=0,outputs=[track],custom=0)
    assert not loc('fallback').is_visible()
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
    render(target=15,outputs=[dict(track,status='Adding delay',ms=38016,left=0,drain=0)])
    assert loc('tag').inner_text()=='Buffering'
    render(target=30,outputs=[dict(track,status='Changing delay',ms=120000,left=0,drain=1)])
    assert loc('tag').inner_text()=='Changing'
    render(seconds=30,target=30,outputs=[dict(track,status='Delayed',ms=30000,fallback=1,drain=1)])
    assert loc('tag').inner_text()=='Delayed' and loc('fallback').is_visible()
    loc('seconds').fill('15')
    page.wait_for_timeout(500)
    assert '/save/15' not in visits
    loc('apply').click()
    assert loc('confirmBox').is_visible()
    loc('keep').click()
    assert loc('seconds').input_value()=='30' and '/reduce/30/15' not in visits
    loc('seconds').fill('15')
    loc('apply').click()
    page.keyboard.press('Escape')
    assert loc('seconds').input_value()=='30'
    loc('seconds').fill('15')
    loc('apply').click()
    loc('discard').click()
    page.wait_for_timeout(380)
    assert visits[-1]=='/reduce/30/15'
    render(seconds=15,target=15,outputs=[dict(track,status='Recovering delay',ms=14167,drain=1)])
    assert 'play through' in loc('warning').inner_text()
    loc('emergency').click()
    loc('keep').click()
    assert '/emergency/confirm' not in visits
    loc('emergency').click()
    loc('discard').click()
    page.wait_for_timeout(380)
    assert visits[-1]=='/emergency/confirm'
    render(finishing=1,separate=1,outputs=[dict(track,status='Waiting for peers'),dict(track,warning=1,status='Stale primary audio')])
    assert loc('separate').is_visible()
    loc('separate').click()
    render(separate=0)
    assert not loc('confirmBox').is_visible()
    render(separate=1)
    loc('separate').click()
    loc('discard').click()
    page.wait_for_timeout(380)
    assert visits[-1]=='/finish-ready/confirm'
    render(target=0,finishing=0,separate=0,held=1,canRelease=0,outputs=[track,dict(track,held=1,warning=1,status='Stale audio track 2')])
    assert not loc('releaseHeld').is_visible()
    render(canRelease=1,outputs=[track,dict(track,held=1,status='Held on standby')])
    assert loc('tag').inner_text()=='Live + standby'
    loc('releaseHeld').click()
    loc('discard').click()
    page.wait_for_timeout(380)
    assert visits[-1]=='/release-held/confirm'
    render(held=0,canRelease=0,target=5,outputs=[track,dict(track,unprotected=1,warning=1,status='Missing 1600x900-60 AVC')])
    assert 'may be live' in loc('warning').inner_text() and 'May be live' in loc('tracks').inner_text()
    print('PASS canceled and confirmed reductions, recovery, separate finish, held return and live output warning')
    render(target=0,outputs=[track,dict(track,index=1,warning=1,status='Stale A/V',format='852x480-30')])
    assert loc('apply').is_disabled() and loc('tag').inner_text()=='Check outputs'
    check('warning')
    render(outputs=[track],late=1)
    assert 'late' in loc('notice').inner_text()
    render(outputs=[],target=0,late=0,message='',custom=0,seconds=60)
    page.locator('#prefs summary').click()
    page.get_by_label('Preset 1').fill('95')
    page.get_by_text('Save presets',exact=True).click()
    assert page.locator('[data-sec="95"]').count()==1
    calls=[]
    def release(req):
        calls.append(req.request.headers)
        req.fulfill(json=[{'tag_name':'v0.8.0','draft':False}],headers={'Access-Control-Allow-Origin':'*'})
    page.route('https://api.github.com/**',release)
    assert not calls
    loc('updates').check()
    loc('newVersion').wait_for(state='visible')
    assert 'v0.8.0' in loc('newVersion').inner_text() and 'x-delayshift' not in calls[0]
    assert 'referer' not in calls[0]
    check('preferences')
    page.reload()
    loc('newVersion').wait_for(state='visible')
    assert len(calls)==1 and page.locator('[data-sec="95"]').count()==1
    page.goto((root/'dock.html').as_uri())
    assert loc('apply').is_disabled() and loc('choose').is_disabled()
    assert not errors,errors
    b.close()
print('PASS preview, volume, overlay, presets, emergency cancel, updates, offline test, dock at 245 to 455 px, import, reset, cancellation, range limits, countdown, stale outputs, late attachment and disconnection')
