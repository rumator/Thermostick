# Interactive browser check. Connecting may synchronize the clock. Permission belongs to this temporary browser session.
from pathlib import Path
import sys
from playwright.sync_api import sync_playwright
with sync_playwright() as pw:
 b=pw.chromium.launch(executable_path=sys.argv[1],headless=False)
 p=b.new_page()
 p.on('pageerror',lambda e: print('Page error',str(e),flush=True))
 p.goto(Path(sys.argv[2]).resolve().as_uri())
 p.locator('nav button').nth(3).click()
 p.click('#connect')
 p.wait_for_selector('#reading:not(:empty)',timeout=3000)
 for i in range(180):
  p.wait_for_timeout(1000)
  if p.is_visible('#reading') and ' mV' in p.inner_text('#reading'):break
 else:raise RuntimeError('No WebHID reply')
 before=p.inner_text('#liveInfo')
 print(p.inner_text('#reading'),before,flush=True)
 p.wait_for_timeout(3600)
 after=p.inner_text('#liveInfo')
 print(after,flush=True)
 assert before!=after and ' mV' in p.inner_text('#reading')
 p.reload()
 p.wait_for_selector('#signal',timeout=8000)
 print('PASS physical WebHID polling and reconnect',p.get_attribute('#lcd','aria-label'),flush=True)
 b.close()
