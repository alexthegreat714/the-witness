"""Exercise the real streaming controls without opening a live stream or save."""
from pathlib import Path
from playwright.sync_api import sync_playwright

ROOT = Path(__file__).resolve().parents[2]/'portal/frontend/witness'
ORIGIN='https://witness.invalid/'
CODES = {'ArrowLeft':37, 'ArrowUp':38, 'ArrowRight':39, 'ArrowDown':40, 'Backspace':8}


def assets(route):
    path = route.request.url.split('?')[0].split('/')[-1] or 'index.html'
    if path not in ('index.html', 'game.css', 'play.js', 'galilee.png'):
        return route.abort()
    route.fulfill(path=ROOT/path)


def accessible(page,width,height):
    errors=page.evaluate("""() => {
        const list=[];
        for(const b of document.querySelectorAll('#controls button,#bar button,#move')){
            if(!b.getClientRects().length)continue;
            const r=b.getBoundingClientRect();
            if(r.x<0||r.y<0||r.right>innerWidth+.1||r.bottom>innerHeight+.1||
               !b.contains(document.elementFromPoint(r.x+r.width/2,r.y+r.height/2)))list.push(b.textContent);
        }
        return list
    }""")
    assert not errors,(width,height,'blocked button',errors)


def walk(page,width,height):
    # No need to open Keys or stop walking to change the view or take cover.
    stick=page.locator('#move').bounding_box()
    page.evaluate('sent.length=0')
    page.mouse.move(stick['x']+.5*stick['width'],stick['y']+.2*stick['height'])
    page.mouse.down()
    assert page.locator('#numbers').is_hidden()
    accessible(page,width,height)
    for k in 'VRUX':
        page.tap(f'#field [data-key="{k}"]')
        assert page.evaluate("held.has('W')")
    page.mouse.up()
    expected=[[60,87,0]]
    for k in 'VRUX':
        expected.extend([[60,ord(k),0],[61,ord(k)]])
    expected.append([61,87])
    assert page.evaluate('sent')==expected,(width,height,'movement interrupted')
    assert page.evaluate('held.size')==0
    page.evaluate('sent.length=0')
    page.mouse.move(.5*width,.42*height)
    page.mouse.down()
    page.mouse.move(.55*width,.44*height,steps=3)
    page.mouse.up()
    packets=page.evaluate("sent")
    assert packets and all(len(p)==9 and p[0]==74 for p in packets),(width,height,'look blocked')
    # Browser Control shortcuts are never remapped to crouch. If the
    # shortcut starts while walking, Unreal still needs the release.
    page.evaluate('sent.length=0')
    page.keyboard.down('w')
    page.keyboard.down('Control')
    page.keyboard.up('w')
    page.keyboard.up('Control')
    assert page.evaluate("sent")==[[60,87,0],[61,87]]
    assert page.evaluate('held.size')==0


def check(page, width, height):
    page.set_viewport_size(dict(width=width,height=height))
    page.goto(ORIGIN+'games/witness/')
    # Supply an isolated data channel. Calls into the player still go through
    # its real pointer and keyboard listeners, encoding and release handling.
    page.evaluate("""() => {
        window.sent=[];
        live={ready:true,dc:{readyState:'open',send:packet=>sent.push(Array.from(new Uint8Array(packet)))}};
        $('home').hidden=true;stage.hidden=false;stage.classList.remove('loading');
        $('controls').hidden=false;$('waiting').hidden=true;
        $('latency').textContent='178 ms';
    }""")
    page.wait_for_function("""()=>getComputedStyle(stage).getPropertyValue('--bar-bottom')!==''""")
    assert page.locator('#extra').is_hidden()
    assert page.locator('#field button').evaluate_all('(bs)=>bs.map(b=>b.dataset.key)')==list("VRUX")
    assert page.locator('#field button').evaluate_all('(bs)=>bs.every(b=>b.offsetWidth>=44&&b.offsetHeight>=44)')
    accessible(page,width,height)
    page.tap('#pad')
    assert page.locator('#numbers button').count()==9
    assert page.locator('#nums').inner_text()=='1–9'
    accessible(page,width,height)
    inputs=['P','E','ArrowRight','Backspace','P','E','P',
            'V','R','U','X','X','U','B','C','J','4','ArrowLeft','ArrowRight','ArrowDown','ArrowUp','F','V','E',
            '5','J','T','Y','Y','E','E','6','J','J','E','ArrowRight','M','M','E','1','E',
            'G','1','N','E','M','9','E','Backspace']
    for k in inputs:
        page.tap(f'#controls button[data-key="{k}"]',timeout=2800)
    for k in inputs:
        page.keyboard.press(k)
    expected=[]
    for k in inputs:
        code=CODES.get(k,ord(k[0]))
        expected += [[60,code,0],[61,code]]
    sent=page.evaluate('sent')
    assert sent==expected*2,(width,height,sent)
    assert page.evaluate('held.size')==0
    page.tap('#pad')
    page.tap('#nums')
    assert page.locator('#numbers').is_hidden()
    page.tap('#nums')
    assert page.locator('[data-key="9"]').is_visible()
    walk(page,width,height)
    print(f'PASS {width}x{height} field controls, stick, look, keyboard, row 1-9, ride and bed keys, atlas, meals and key release',flush=True)


if __name__=='__main__':
    with sync_playwright() as pw:
        browser=pw.chromium.launch(channel='chrome',headless=True,args=['--disable-gpu','--disable-accelerated-video-decode','--disable-accelerated-video-encode'])
        page=browser.new_page(has_touch=True,is_mobile=True)
        page.route('**/*',assets)
        for width,height in [(844,390),(390,844),(667,375),(360,740),(568,320),(1280,720),(320,568),
                             (740,320),(920,300),(768,1024),(1024,768),(320,500),(604,267)]:
            check(page,width,height)
        browser.close()
