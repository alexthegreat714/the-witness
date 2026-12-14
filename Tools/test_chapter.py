from pathlib import Path
from playwright.sync_api import sync_playwright
base=Path(__file__).resolve().parents[1]
import sys
url=(base/('Play Chapter One.html' if '--bundle' in sys.argv else 'ChapterOne/index.html')).as_uri()
with sync_playwright() as pw:
    browser=pw.chromium.launch(headless=True,args=['--disable-gpu'])
    for i,side in enumerate(['By the teachers','With the families','In the lane','The steps']):
        w,h=[(1440,810),(390,844),(1280,720),(844,390)][i]
        page=browser.new_page(viewport=dict(width=w,height=h))
        page.set_default_timeout(10000)
        errors=[]
        page.on('pageerror',lambda e: errors.append(str(e)))
        page.goto(url)
        def tap(name):
            try: page.get_by_role('button',name=name,exact=True).click()
            except Exception:
                print('Failed',name,w,page.locator('main').inner_text(),flush=True)
                raise
        def check():
            page.locator('img').evaluate('el => el.decode()')
            assert not errors,errors
        check()
        if not i: page.screenshot(path=str(base/'Opening.png'))
        for name in ['Begin chapter  →','Answer Mother','Walk down to the water','Torn net','Continue','Uncle','Continue','Torn net','Upper diamond','Lower triangle','Upper diamond','Lower diamond','Upper circle','Lower circle','Upper triangle','Lower triangle','Upper star','Lower star','Continue']:
            tap(name)
        if i==0:tap('Fishermen');tap('Continue')
        tap('The catch');tap('Continue');tap('Village ↑');check()
        page.reload();tap('Resume chapter  →');tap('Hannah')
        for _ in range(3):tap('Continue')
        if i==3:tap('Water jar');tap('Continue')
        tap('Bread');tap('Continue');tap('Gate ↑');check()
        assert page.get_by_text('The steps',exact=True).count()==int(i==3)
        tap(side);tap('Stay with the crowd');tap('Take the bread home')
        tap('Say I saw the healing');tap('Choose my words again')
        tap('Tell her what I saw' if i%2 else 'Pass on what I heard')
        assert page.get_by_text('Chapter I complete',exact=True).is_visible()
        tap('Read journal');tap('Close ×');check()
        print('PASS',w,h,side,flush=True)
        page.close()
    browser.close()
