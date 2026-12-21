from pathlib import Path
from playwright.sync_api import sync_playwright
root=Path(__file__).resolve().parents[1]
with sync_playwright() as p:
    browser=p.chromium.launch(executable_path='/Applications/Google Chrome.app/Contents/MacOS/Google Chrome',headless=True)
    page=browser.new_page()
    errors=[]
    page.on('pageerror',lambda err:errors.append(str(err)))
    page.on('console',lambda msg:errors.append(msg.text) if msg.type=='error' else None)
    page.goto((root/'Compare.html').as_uri())
    page.wait_for_function("document.querySelector('#message').textContent===''")
    for w in (320,768,1024,1440):
        page.set_viewport_size({'width':w,'height':900})
        assert page.evaluate('document.documentElement.scrollWidth<=innerWidth')
        print('width',w,'fits')
    page.locator('#pair').focus()
    for name in ['camera','mode','wipe']:
        page.keyboard.press('Tab')
        assert page.evaluate('document.activeElement.id')==name
    page.keyboard.press('ArrowRight')
    assert page.locator('#wipe').input_value()=='51'
    page.locator('#reset').click()
    assert page.locator('#wipe').input_value()=='50'
    page.screenshot(path='/tmp/Ocean-A2-gallery.png',full_page=True)
    n=0
    for i in range(page.locator('#pair option').count()):
        page.select_option('#pair',str(i))
        for k in page.locator('#camera option').evaluate_all('a=>a.map(x=>x.value)'):
            page.select_option('#camera',k)
            for m in page.locator('#mode option').evaluate_all('a=>a.map(x=>x.value)'):
                page.select_option('#mode',m)
                page.wait_for_function("document.querySelector('#message').textContent===''",timeout=8000)
                assert page.evaluate('Array.from(document.images).every(i=>i.complete&&i.naturalWidth===1280&&i.naturalHeight===720)')
                n+=1
    print('OK',n,'pairs','console errors',errors)
    assert not errors
    browser.close()
