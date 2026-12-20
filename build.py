from pathlib import Path
import subprocess,sys
root=Path(__file__).resolve().parent
subprocess.run([sys.executable,root/'generate.py'],check=True)
src=root/'src'
usb=root/'USB'
usb.mkdir(exist_ok=True)
schema=(src/'schema.js').read_text(encoding='utf8')
app=(src/'update.js').read_text(encoding='utf8').split('function recovery()')[0]+'\n'+schema+'\n'+(src/'more.js').read_text(encoding='utf8')+'\n'+(src/'panel.js').read_text(encoding='utf8')+'\n'+(src/'guide.js').read_text(encoding='utf8')+'\n'+(src/'app.js').read_text(encoding='utf8')
# Keep the standalone demo within the portable FAT16 file budget.
app=subprocess.check_output(['node','-e',"require('terser').minify(require('fs').readFileSync(0,'utf8'),{compress:{passes:2},mangle:{toplevel:true,reserved:['readData','readEvents','parse','config']}}).then(r=>process.stdout.write(r.code))"],input=app.encode()).decode()
page=(src/'index.html').read_text(encoding='utf8').replace('/*APP*/',app)
assert len(page.encode())<=144*512, 'Standalone page exceeds 72 KiB'
(usb/'START.HTM').write_bytes(page.encode())
config=subprocess.check_output(['node','-'],input=(schema+'\nprocess.stdout.write(config())').encode())
assert len(config)<=8192
(usb/'PROFILE.CFG').write_bytes(config)
print(len(page.encode()),len(config))
