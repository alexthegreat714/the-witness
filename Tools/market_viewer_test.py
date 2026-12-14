"""Check the local video, including all nine chapter jumps, without a network."""
from pathlib import Path
from playwright.sync_api import sync_playwright
with sync_playwright() as pw:
    browser=pw.chromium.launch(channel="chrome",headless=True,args=['--disable-gpu'])
    try:
        page=browser.new_page(offline=True)
        errors=[]
        page.on("pageerror",lambda error:errors.append(str(error)))
        page.goto((Path(__file__).resolve().parents[1]/'Captures/Market.html').as_uri())
        page.wait_for_function('video.readyState>=1',timeout=15000)
        assert abs(page.locator('video').evaluate("v=>v.duration")-2313/24)<.1
        for width in [1366,375]:
            page.set_viewport_size(dict(width=width,height=768))
            assert page.evaluate("document.documentElement.scrollWidth <= innerWidth"),width
            assert page.locator('button').count()==9
            for button in page.locator('button').all():
                button.click()
                page.wait_for_function('t=>video.currentTime>=t && video.currentTime<t+2 && video.readyState>=2 && !video.seeking && !video.paused',arg=float(button.get_attribute("data-start")),timeout=8000)
                page.evaluate("video.pause()")
                assert button.get_attribute('aria-current')=='true'
            assert not errors,errors
            print(width,'px playback and nine chapter jumps passed.')
    finally:
        browser.close()
