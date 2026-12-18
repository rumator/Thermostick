from pathlib import Path
import json
import sys
from playwright.sync_api import sync_playwright
with sync_playwright() as pw:
 b=pw.chromium.launch(executable_path=sys.argv[1])
 p=b.new_page(offline=True)
 errs=[]
 p.on('pageerror',lambda e:errs.append(str(e)))
 p.set_default_timeout(4000)
 p.goto(Path(sys.argv[2]).resolve().as_uri())
 p.wait_for_selector('#analysis')
 print('Browser WebHID availability',p.evaluate('!!navigator.hid'))
 p.click('#en')
 p.click('#analysis summary')
 p.wait_for_selector('#hist div')
 assert 'MKT' in p.inner_text('#mkt')
 p.click('#night')
 p.click('#local')
 p.set_input_files('#second',dict(name='test.csv',mimeType='text/csv',buffer=b'unix_utc_s;temp__C\r\n1700000000;+0025,1\r\n1700000001;+0024,4\r\n'))
 p.wait_for_selector('#secondLine[d]',state='attached')
 p.click('#compare')
 with p.expect_download() as save:p.click('#rangeCsv')
 assert save.value.suggested_filename=='RANGE.CSV'
 p.evaluate("""()=>{
 window.sent=[];
 const dev={opened:false,async open(){this.opened=true},async sendReport(id,p){
 sent.push(p[2]);if(p[2]===4)window.saved=p[12];let r=p.slice();r[2]=0;let v=new DataView(r.buffer);
 [1700000000,245,2915,100,0,1,0,0,0,60,55,2,1,5,2077607535].forEach((q,i)=>v.setUint32(4+i*4,q,true));
 this.oninputreport({data:v})
 }};
 Object.defineProperty(navigator,'hid',{value:{requestDevice:async()=>[dev]}})
 }""")
 p.locator('nav button').nth(3).click()
 p.click('#connect')
 p.wait_for_function("document.getElementById('reading').textContent.includes('24.5')")
 p.check('#dst')
 for q in ['#op1','#op2','#op3','#savePlan']:p.click(q)
 assert p.evaluate('window.saved')==4
 with p.expect_download() as save:p.click('#reportUSB')
 report=json.loads(save.value.path().read_bytes())
 assert report['id']==2077607535 and report['live']['temp_C']==24.5 and report['live']['mv']==2915
 p.once('dialog',lambda dialog:dialog.dismiss())
 p.click('#restart')
 assert 11 not in p.evaluate('sent')
 p.once('dialog',lambda dialog:dialog.accept())
 p.click('#restart')
 assert 11 in p.evaluate('sent')
 p.locator('nav button').nth(1).click()
 p.click('#applyNow')
 p.wait_for_function('sent.includes(6)')
 assert set(range(7))<=set(p.evaluate('sent'))
 for width in [360,1280]:
  p.set_viewport_size(dict(width=width,height=820))
  for i in range(4):
   p.locator('nav button').nth(i).click()
   assert p.evaluate('document.documentElement.scrollWidth<=innerWidth'),(width,i)
 assert not errs,errs
 print('PASS range export, comparison, histogram, daily stats, mock WebHID and responsive UI')
 b.close()
