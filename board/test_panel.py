from pathlib import Path
from playwright.sync_api import sync_playwright
import sys
with sync_playwright() as pw:
 b=pw.chromium.launch(executable_path=sys.argv[1])
 p=b.new_page(offline=True,viewport=dict(width=1160,height=850))
 errs=[]
 p.on('pageerror',lambda e:errs.append(str(e)))
 p.set_default_timeout(5500)
 p.add_init_script('''{
 const events=new EventTarget();
 window.ops=[];window.flags=0;window.power=1;
 const device={vendorId:0xcafe,productId:0x4075,collections:[{usagePage:0xff31}],
 async open(){this.opened=true},async sendReport(_,cmd){
 ops.push(cmd[2]);let r=cmd.slice();r[2]=0;
 let v=new DataView(r.buffer);
 if(cmd[2]===13){
  window.args=[v.getUint32(4,true),v.getUint32(8,true),v.getUint32(12,true)];
  if(window.rejectPower)r[2]=3;else window.power=args[1]+1
 }
 [window.clock??1700000000,-54,3000,150,flags,1,0,0,power<<8,31,20,1,0,5,window.tag??2077607535].forEach((q,i)=>v.setUint32(4+i*4,q,true));
 this.oninputreport({data:v})
 }};
 window.plug=()=>events.dispatchEvent(new Event("connect"));
 window.unplug=()=>events.dispatchEvent(Object.assign(new Event('disconnect'),{device}));
 events.getDevices=async()=>[device];Object.defineProperty(navigator,'hid',{value:events})
 }''')
 p.goto(Path(sys.argv[2]).resolve().as_uri())
 p.wait_for_selector('#signal')
 assert p.evaluate('ops.filter(x=>x===3).length')==1
 assert p.get_attribute('#pNORMAL','aria-pressed')=='true'
 p.click('#pECO')
 assert p.evaluate('args.slice(1)')==[1,2077607535]
 assert p.input_value('#POWER_MODE')=='ECO' and '30 s' in p.inner_text('#cadence')
 p.evaluate('window.rejectPower=true')
 p.click('#pPERFORMANCE')
 assert p.get_attribute('#pECO','aria-pressed')=='true' and '3' in p.inner_text('#powerMsg')
 p.evaluate('window.rejectPower=false')
 p.click('#pPERFORMANCE')
 assert p.input_value('#POWER_MODE')=='PERFORMANCE'
 p.click('#pNORMAL')
 assert p.evaluate('ops.filter(x=>x===13).length===4&&!ops.includes(6)')
 for flags,delta,want in [(0,2,0),(0,10,1),(2,0,1),(4,30,0),(16,30,0)]:
  p.evaluate('([f,d])=>{unplug();ops=[];window.flags=f;window.clock=Math.floor(Date.now()/1000)-d;plug()}',[flags,delta])
  p.wait_for_selector('#signal')
  assert p.evaluate('ops.filter(x=>x===3).length')==want
 p.evaluate('window.flags=0')
 assert p.get_attribute('#lcd','aria-label')=='-5.4 °C'
 if len(sys.argv)>3:p.screenshot(path=sys.argv[3])
 for lang,title in [('cs','Žluté tlačítko'),('en','Yellow button')]:
  p.click('#'+lang)
  p.locator('nav button').nth(2).click()
  assert all(x in p.text_content('#guide') for x in ['PROFILE','LoG','tHr','ALr','bLAC','6×','rtc (rtr)','PAUS','FULL','UPd','bAt','AvG','UTC_OFFSET',*map(str,range(9901,9907))])
  assert p.locator('#guide article').count()==6
  assert 'HID' not in p.text_content('main')
  search=p.locator('#findGuide')
  search.fill('9905')
  assert p.locator('#guide article:visible').count()==1
  assert '9905' in p.inner_text('#guide')
  search.fill('zzzzxyz')
  assert p.locator('#guide [role=status]').is_visible()
  search.fill('zlute tlacitko' if lang=='cs' else 'yellow button')
  assert '5×' in p.inner_text('#guide')
  search.fill('')
  assert not p.locator('#guide details[open]').count()
  p.get_by_text(title,exact=True).click()
  assert '5×' in p.inner_text('#guide') and 'CLEAR.TXT' not in p.text_content('#guide')
 p.click('#cs')
 p.locator('nav button').first.click()
 p.click('#fullscreen')
 p.wait_for_function('!!document.fullscreenElement')
 p.click('#fullscreen')
 p.wait_for_function('!document.fullscreenElement')
 p.click('#wizard')
 assert p.is_visible('#NAME') and not p.is_visible('#OFFSET')
 p.click('#nextStep')
 assert p.is_visible('#MODE') and not p.is_visible('#NAME')
 p.click('#nextStep')
 assert p.is_visible('#ALARM')
 p.click('#nextStep')
 p.click('#simple')
 assert p.is_visible('#OFFSET')
 p.click('#en')
 p.locator('nav button').first.click()
 p.locator('#notes input').first.fill('Run <b>1</b>')
 p.reload()
 p.wait_for_selector('#signal')
 assert p.locator('#notes input').first.input_value()=='Run <b>1</b>'
 p.evaluate('flags=1024')
 p.wait_for_selector('#lcd[aria-label^="ERR"]')
 p.locator('nav button').nth(3).click()
 p.once('dialog',lambda dialog:dialog.accept())
 p.click('#rollback')
 p.wait_for_timeout(150)
 assert p.evaluate('ops.includes(7)')
 p.evaluate('unplug()')
 assert p.is_hidden('#signal') and p.inner_text('#reading')=='—'
 p.evaluate('tag=12345;ops=[];plug()')
 p.wait_for_timeout(250)
 assert p.is_hidden('#signal') and p.evaluate('ops')==[0]
 p.click('#op1')
 assert p.evaluate('ops')==[0]
 assert not errs,errs
 print('PASS auto HID mock, signed LCD, full screen, setup, notes, sensor failure, rollback, disconnect and mismatched device refusal')
 b.close()
