"""Check the offline reel and matched pairs in a mobile and desktop browser."""
from pathlib import Path
import sys
from playwright.sync_api import sync_playwright

gallery = Path(__file__).resolve().parents[1] / 'Captures' / ('Seven-Passes-Portable.html' if '--portable' in sys.argv else 'Seven-Passes.html')
with sync_playwright() as pw:
    browser = pw.chromium.launch(channel='chrome',headless=True,
        args=['--disable-gpu','--disable-accelerated-video-decode'])
    for size in [(390,844),(1440,960)]:
        p = browser.new_page(viewport=dict(zip(('width','height'),size)),has_touch=True)
        errors=[]
        p.on('pageerror',lambda e:errors.append(str(e)))
        p.goto(gallery.as_uri())
        assert p.evaluate('document.documentElement.scrollWidth<=innerWidth')
        assert p.locator('#scenes button').count() == 7
        for b in p.locator('#places button').all():
            b.tap()
            p.evaluate('Promise.all([...document.images].map(im=>im.decode()))')
            assert p.evaluate('[...document.images].every(im=>im.naturalWidth===1280)')
            p.locator('#slide').press('ArrowRight')
            assert p.locator('#slide').input_value() == '51'
        p.locator('#scenes button').nth(2).tap()
        p.wait_for_function('document.querySelector("video").currentTime > 6.08')
        p.locator('video').evaluate('v=>v.pause()')
        assert p.locator('video').evaluate('v=>v.duration===30 && v.videoWidth===1280')
        assert not errors, errors
        print(size, 'All five pairs, video seek and playback passed')
        p.close()
    browser.close()
