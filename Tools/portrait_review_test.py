"""Offline playback, responsive layout and all ten reference frames. No GPU."""
from pathlib import Path
from playwright.sync_api import sync_playwright

gallery=Path(__file__).resolve().parents[1]/'Captures/Market-Performances.html'
with sync_playwright() as pw:
    browser=pw.chromium.launch(channel='chrome',headless=True,
        args=['--disable-gpu','--disable-accelerated-video-decode','--disable-background-networking'])
    for size in [(390,844),(1440,960)]:
        page=browser.new_page(viewport=dict(zip(['width','height'],size)))
        errors=[]
        page.on('pageerror',lambda e:errors.append(str(e)))
        page.goto(gallery.as_uri())
        page.wait_for_function('document.querySelector("video").readyState>=1')
        assert page.evaluate('document.documentElement.scrollWidth<=innerWidth')
        for i,t in enumerate([117,201,306,476,555]):
            page.locator('nav button').nth(i).click()
            page.wait_for_function('Array.from(document.images).every(e=>e.complete&&e.naturalWidth>0)')
            assert page.evaluate('Array.from(document.images,e=>e.naturalWidth)')==[1280,1920]
            page.locator('#jump').click()
            page.wait_for_function('t=>{const v=document.querySelector("video");return !v.paused && v.readyState>=2 && !v.seeking && v.currentTime>=t && v.currentTime<t+1}',arg=t/24)
            page.locator('video').evaluate('v=>v.pause()')
            assert page.evaluate('document.documentElement.scrollWidth<=innerWidth')
        assert not errors,errors
        page.close()
        print(size,'Playback, five paired views and five jumps passed.')
    browser.close()
