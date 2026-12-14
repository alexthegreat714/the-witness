"""Validate local comparisons without an internet connection or active Unreal session."""
from pathlib import Path
import sys
from playwright.sync_api import sync_playwright
p=Path(__file__).resolve().parents[1]/'Captures'/'Compare.html'
with sync_playwright() as pw:
    browser=pw.chromium.launch(headless=True,channel='chrome',args=['--disable-gpu'])
    try:
        for size in [(1440,1000),(390,844)]:
            page=browser.new_page(viewport=dict(zip(('width','height'),size)),offline=True)
            page.set_default_timeout(12000)
            errors=[]
            page.on('pageerror',lambda e:errors.append(str(e)))
            page.goto(p.as_uri())
            if '--proof' in sys.argv:
                page.locator('#after').evaluate('el=>el.decode()')
                page.screenshot(path=str(p.parents[1]/'Unreal'/'Saved'/f'Viewer-{size[0]}.png'),full_page=True)
            tabs=page.locator('nav button')
            assert tabs.count()>=2
            seen=set()
            for i in range(tabs.count()):
                tabs.nth(i).click()
                assert tabs.nth(i).get_attribute('aria-pressed')=='true'
                for k in ('#before','#after'):
                    img=page.locator(k)
                    img.evaluate('el=>el.decode()')
                    assert img.evaluate('el=>el.naturalWidth===1280 && el.naturalHeight===720')
                for k in ('#full','#clip'):
                    href=page.locator(k).get_attribute('href')
                    movie=p.parent/href
                    assert movie.resolve().is_relative_to(p.parent) and movie.stat().st_size>100000
                assert page.evaluate('document.documentElement.scrollWidth<=innerWidth')
                slider=page.locator('#split')
                slider.press('End')
                assert page.locator('#right').is_hidden()
                slider.press('Home')
                assert page.locator('#left').is_hidden()
                slider.click(position={'x':size[0]//3,'y':55})
                assert 25<int(slider.input_value())<55
                if movie not in seen:
                    seen.add(movie)
                    page.locator('#watch').click()
                    assert page.locator('video').is_visible()
                    page.wait_for_function('document.querySelector("video").currentTime>0 || document.querySelector("video").error')
                    assert page.locator('video').evaluate('el=>!el.error'),page.locator('video').evaluate('el=>el.error.message')
                    page.locator('#watch').click()
                    assert page.locator('#view').is_visible()
                assert not errors,errors
            print(size,'compared',i+1,'frames, played',len(seen),'videos')
            page.close()
    finally:
        browser.close()
