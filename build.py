from pathlib import Path
import subprocess,sys
root=Path(__file__).resolve().parent
subprocess.run([sys.executable,root/'generate.py'],check=True)
src=root/'src'
usb=root/'USB'
usb.mkdir(exist_ok=True)
schema=(src/'schema.js').read_text(encoding='utf8')
app=schema+'\n'+(src/'more.js').read_text(encoding='utf8')+'\n'+(src/'panel.js').read_text(encoding='utf8')+'\n'+(src/'app.js').read_text(encoding='utf8')
page=(src/'index.html').read_text(encoding='utf8').replace('/*APP*/',app)
(usb/'START.HTM').write_bytes(page.encode())
config=subprocess.check_output(['node','-'],input=(schema+'\nprocess.stdout.write(config())').encode())
assert len(config)<=8192
(usb/'CONFIG.TXT').write_bytes(config)
print(len(page.encode()),len(config))
