from pathlib import Path
from playwright.sync_api import sync_playwright,expect
import re,sys
root=Path(__file__).resolve().parents[1]
with sync_playwright() as pw:
 b=pw.chromium.launch(**({'executable_path':sys.argv[1]} if len(sys.argv)>1 else {}))
 p=b.new_page(offline=True,has_touch=True)
 errs=[]
 p.on('pageerror',lambda e:errs.append(str(e)))
 p.set_default_timeout(3000)
 p.goto((root/'USB/START.HTM').as_uri())
 for sep in (';',',','\t'):
  data=sep.join(('unix_utc_s','temp__C','utc_time_yyyy_mm_dd'))+'\n'+sep.join(('R001000001','+0024.1',' '*19))
  assert p.evaluate('s=>readData(s).samples[0]',data)==241
  events=sep.join(('unix_utc_s','event___','temp_C','utc_time_yyyy_mm_dd'))+'\n'+sep.join(('1700000000','HIGH    ','+024.1','2023-11-14 22:13:20'))
  assert p.evaluate('s=>readEvents(s)[0][1]',events)=='HIGH'
 for width in [360,1280]:
  p.set_viewport_size(dict(width=width,height=850))
  chart=p.locator('#chart')
  tip=p.locator('#tip')
  box=chart.bounding_box()
  for i,text in [(0,'06:00 · 3,7 °C'),(9,'08:15 · 6,5 °C'),(24,'12:00 · 4,8 °C')]:
   p.mouse.move(box['x']+max(1,box['width']*590/600*i/24),box['y']+25)
   expect(tip).to_have_text(text)
   expect(tip).to_be_visible()
   bounds=tip.bounding_box()
   assert bounds['x']>=box['x']-1 and bounds['x']+bounds['width']<=box['x']+box['width']+1
  p.mouse.move(1,1)
  expect(tip).to_be_hidden()
  chart.focus()
  chart.press('Home')
  chart.press('ArrowRight')
  expect(tip).to_have_text('06:15 · 4,1 °C')
  chart.press('Escape')
  expect(tip).to_be_hidden()
  p.touchscreen.tap(box['x']+box['width']*295/600,box['y']+20)
  expect(tip).to_be_visible()
  expect(tip).to_have_text('09:00 · 5,0 °C')
  p.click('#in')
  expect(p.locator('#firstTime')).to_have_text('07:30')
  expect(p.locator('#lastTime')).to_have_text('10:30')
  expect(p.locator('#stat0')).to_have_text('3,9 °C')
  box=chart.bounding_box()
  def point(q):return (box['x']+box['width']*590/600*q,box['y']+30)
  p.mouse.move(*point(.25))
  expect(tip).to_have_text('08:15 · 6,5 °C')
  p.mouse.down()
  p.mouse.move(*point(.75),steps=6)
  p.mouse.up()
  expect(p.locator('#firstTime')).to_have_text('06:00')
  expect(p.locator('#earlier')).to_be_disabled()
  expect(tip).to_have_text('08:15 · 6,5 °C')
  p.mouse.wheel(0,-100)
  expect(p.locator('#scale')).to_have_text('4×')
  p.click('#in')
  expect(p.locator('#scale')).to_have_text('12×')
  expect(p.locator('#in')).to_be_disabled()
  p.click('#later')
  p.mouse.move(*point(.98))
  p.mouse.down()
  p.mouse.move(*point(0))
  p.mouse.up()
  p.click('#out')
  expect(p.locator('#scale')).to_have_text('4×')
  for _ in range(10):
   if p.is_disabled('#later'):break
   p.click('#later')
  expect(p.locator('#lastTime')).to_have_text('12:00')
  expect(p.locator('#later')).to_be_disabled()
  p.click('#en')
  expect(p.locator('#scale')).to_have_text('4×')
  p.click('#all')
  expect(p.locator('#firstTime')).to_have_text('06:00')
  expect(p.locator('#lastTime')).to_have_text('12:00')
  p.click('#cs')
 data=root/'artifacts/simulation/DATA.CSV'
 if data.exists():
  p.set_input_files('#dataFile',data)
  expect(p.locator('#period')).to_contain_text('96 vzorků')
  expect(p.locator('#stat0')).to_have_text('-1,0 °C')
  expect(p.locator('#stat2')).to_have_text('3,8 °C')
  p.locator('#chart').focus()
  p.locator('#chart').press('Home')
  expect(p.locator('#tip')).to_contain_text('2024-02-29 12:34:56 UTC')
  p.click('#in')
  p.set_input_files('#dataFile',dict(name='DATA.CSV',mimeType='text/csv',buffer=b'bad'))
  expect(p.locator('#dataError')).to_contain_text('CSV')
  p.set_input_files('#dataFile',dict(name='DATA.CSV',mimeType='text/csv',buffer=b'unix_utc_s;temp__C\n1709210096;-0001,0\n'))
  expect(p.locator('#stat2')).to_have_text('-1,0 °C')
  assert p.is_disabled('#in')
  p.get_by_text('Zpět na ukázku').click()
 p.click('#en')
 chart.focus()
 chart.press('End')
 expect(tip).to_have_text('12:00 · 4.8 °C')
 p.click('#cs')
 p.click('#go')
 assert p.locator('#fields label').count()==24
 assert p.evaluate("parse(config()).NAME")=='ThermoStick_01'
 assert p.evaluate("config()")==(root/'USB/PROFILE.CFG').read_bytes().decode()
 def visible(k):return p.locator('#'+k).is_visible()
 def select(k,v):p.select_option('#'+k,v)
 assert not visible('DISPLAY_TIMEOUT') and visible('DISPLAY_INTERVAL')
 select('DISPLAY','BUTTON')
 p.fill('#DISPLAY_TIMEOUT','0')
 assert p.is_disabled('#save')
 select('DISPLAY','OFF')
 assert not any(visible(k) for k in ['DISPLAY_TIMEOUT','DISPLAY_INTERVAL','DISPLAY_ROTATE'])
 assert p.is_enabled('#save') and p.evaluate('parse(config()).DISPLAY_TIMEOUT')=='15'
 select('DISPLAY','BUTTON')
 assert p.input_value('#DISPLAY_TIMEOUT')=='0'
 p.fill('#DISPLAY_TIMEOUT','33')
 select('DISPLAY','ALWAYS')
 assert not visible('DISPLAY_TIMEOUT') and visible('DISPLAY_ROTATE')
 select('DISPLAY','BUTTON')
 assert p.input_value('#DISPLAY_TIMEOUT')=='33'
 assert p.input_value('#MODE')=='THERMOMETER'
 select('MODE','LOGGER')
 p.fill('#ALARM_LOW','10')
 select('ALARM','NO')
 assert p.is_enabled('#save') and not any(visible(k) for k in ['ALARM_LOW','ALARM_HIGH','HYSTERESIS','ALARM_DELAY','ALARM_LATCH'])
 select('ALARM','YES')
 assert p.is_disabled('#save')
 p.fill('#ALARM_LOW','2')
 select('ALARM','NO')
 select('MEMORY_MODE','STOP')
 for lng in ['en','cs']:
  p.click('#'+lng)
  descriptions=set()
  for mode in ['THERMOMETER','MONITOR','BLACKBOX','LOGGER']:
   select('MODE',mode)
   descriptions.add(p.inner_text('#modeHelp'))
   assert visible('MEMORY_MODE')==(mode=='LOGGER')
   assert visible('ALARM')==(mode=='LOGGER')
   assert visible('ALARM_LOW')==(mode in ['MONITOR','BLACKBOX'])
   assert visible('EVENT_LOG')==(mode!='THERMOMETER')
   assert visible('CSV_SEPARATOR')==(mode!='THERMOMETER')
   assert p.evaluate('parse(config()).MODE')==mode
   if mode=='BLACKBOX':assert p.evaluate('parse(config()).MEMORY_MODE')=='CIRCULAR'
   if mode=='MONITOR':
    select('EVENT_LOG','NO')
    assert not visible('DECIMAL_SEPARATOR') and not visible('CSV_SEPARATOR')
    select('EVENT_LOG','YES')
  assert len(descriptions)==4 and p.input_value('#MEMORY_MODE')=='STOP'
 p.click('#reset')
 p.fill('#NAME','Test_01')
 p.fill('#OFFSET','0,3')
 p.click('#en')
 assert p.input_value('#NAME')=='Test_01' and p.input_value('#OFFSET')=='0.3'
 assert p.input_value('#MODE')=='THERMOMETER'
 select('MODE','LOGGER')
 p.fill('#ALARM_LOW','10')
 assert p.is_disabled('#save')
 p.fill('#ALARM_LOW','2')
 p.select_option('#CSV_SEPARATOR','COMMA')
 assert p.is_disabled('#save')
 p.select_option('#CSV_SEPARATOR','TAB')
 en=p.evaluate('config()').encode()
 assert b'NAME=Test_01' in en
 assert not p.locator('#file').count()
 p.click('#cs')
 cz=p.evaluate('config()').encode()
 def keys(data):return [l for l in data.splitlines() if l and not l.startswith(b'#')]
 assert keys(cz)==keys(en) and cz!=en
 p.click('#night')
 assert p.evaluate("document.documentElement.classList.contains('dark')")
 p.reload()
 assert p.evaluate("document.documentElement.classList.contains('dark')")
 p.click('#night')
 assert p.locator('.axis text').count()==3
 assert p.locator('#wizard').count()==1
 for w in [360,768,1280]:
  p.set_viewport_size(dict(width=w,height=850))
  for i in [0,1,2,3]:
   p.locator('nav button').nth(i).click()
   assert p.evaluate('document.documentElement.scrollWidth<=innerWidth'),(w,i)
 p.locator('nav button').nth(0).click()
 def events(data):
  p.set_input_files('#eventsFile',dict(name='EVENTS.CSV',mimeType='text/csv',buffer=data))
 events(b'unix_utc_s;event___;temp_C\r\n1797512185;HIGH    ;+024,2\r\n1797512222;RECOVERY;+007,3\r\n')
 expect(p.locator('.eventRow')).to_have_count(2)
 expect(p.locator('.eventRow').first).to_contain_text('7,3')
 p.click('#en')
 expect(p.locator('.eventRow').first).to_contain_text('Recovery')
 expect(p.locator('.eventRow').last).to_contain_text('24.2')
 events(b'not a file')
 expect(p.locator('#dataError')).to_contain_text('Invalid')
 expect(p.locator('.eventRow')).to_have_count(2)
 assert not errs,errs
 b.close()
 print('PASS: offline, 24 fields, CZ/EN, validation, HID draft, 3 widths')
