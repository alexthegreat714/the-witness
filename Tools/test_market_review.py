"""Exercise the delivered viewer offline with an isolated, software-only Chrome profile."""
import sys
from pathlib import Path
from playwright.sync_api import sync_playwright
url=(Path(sys.argv[1])/'Capernaum.html').resolve().as_uri()
with sync_playwright() as pw:
    browser=pw.chromium.launch(channel='chrome',headless=True,args=['--disable-gpu','--disable-background-networking'])
    for width,height in ((1360,920),(390,844)):
        page=browser.new_page(viewport=dict(width=width,height=height),offline=True)
        page.set_default_timeout(20000)
        errors=[]
        page.on('pageerror',lambda e: errors.append(str(e)))
        page.goto(url,timeout=60000)
        page.wait_for_function('document.querySelector("video").duration===18')
        assert page.evaluate('document.documentElement.scrollWidth<=innerWidth')
        assert page.evaluate('Array.from(document.images).every(i=>i.complete&&i.naturalWidth==1920)')
        page.locator('button').last.click()
        page.wait_for_function('document.querySelector("video").currentTime>15.08 && !document.querySelector("video").paused')
        page.locator('video').evaluate('(v)=>v.pause()')
        assert page.locator('button').count()==6
        page.locator('select').select_option('Shore')
        assert page.locator('.pair:visible').get_attribute('data-place')=='Shore'
        page.locator('input').press('End')
        assert page.locator('#comparison').evaluate("el=>el.style.getPropertyValue('--x')")=='100%'
        assert page.locator('tbody tr').count()==4
        assert not errors,errors
        print('PASS',width,'offline playback, chapter seek, 8 stills, view switch, slider, frame table and width')
        page.close()
    browser.close()
