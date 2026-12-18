from pathlib import Path
from playwright.sync_api import sync_playwright
import sys
with sync_playwright() as pw:
 b=pw.chromium.launch(executable_path=sys.argv[1])
 p=b.new_page(offline=True)
 errs=[]
 p.on('pageerror',lambda e:errs.append(str(e)))
 p.goto(Path(sys.argv[2]).resolve().as_uri())
 p.wait_for_timeout(650)
 print(errs,p.locator('body').inner_text()[:250].encode('ascii','replace'))
 assert p.locator('#report').count() and not errs
 print(p.locator('#period').inner_text().encode('ascii','replace'))
 p.locator('#go').click()
 p.select_option('#ALARM','YES')
 p.locator('nav button').first.click()
 assert p.locator('#outside').get_attribute('d')
 print(p.locator('#limits').inner_text().encode('ascii','replace'))
 p.locator('#en').click()
 assert 'Estimate' in p.locator('#limits').inner_text()
 assert not errs
 print('PASS offline snapshot, alarm overlay, CZ/EN')
