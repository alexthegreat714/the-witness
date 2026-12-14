"""Offline smoke test of the tour. Uses a temporary headless browser profile."""
from pathlib import Path
from playwright.sync_api import sync_playwright
with sync_playwright() as pw:
    browser=pw.chromium.launch(channel='chrome',headless=True,args=['--disable-gpu'])
    try:
        page=browser.new_page()
        errors=[]
        page.on("pageerror",lambda e:errors.append(str(e)))
        page.goto((Path(__file__).resolve().parents[1]/'Captures/Western-Galilee.html').as_uri())
        page.wait_for_function('video.readyState>=1',timeout=15000)
        assert abs(page.locator("video").evaluate("v=>v.duration")-88.125)<.2
        for width in [1366,375]:
            page.set_viewport_size(dict(width=width,height=768))
            assert page.evaluate("document.documentElement.scrollWidth <= innerWidth"),width
            for i in [0,1,2,6]:
                b=page.locator("button").nth(i)
                b.click()
                page.wait_for_function('([t])=>video.currentTime>=t && video.currentTime<t+2 && video.readyState>=2 && !video.seeking && !video.paused',arg=[float(b.get_attribute("data-start"))],timeout=8000)
                page.evaluate("video.pause()")
            assert not errors,errors
            print(width,'px, navigation, playback and seeking passed.')
    finally:
        browser.close()
