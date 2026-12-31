import zlib,base64,struct,sys,subprocess
def d(b): c=zlib.compressobj(9,zlib.DEFLATED,-15); return base64.b64encode(c.compress(b)+c.flush()).decode()
import array
lv=array.array('h',open(sys.argv[1],'rb').read()); lv=array.array('h',[max(-32768,min(32767,round(x/16)*16)) for x in lv])
o='window.ENGINE_DATA={\n'
for k,b in [('wasm',open('build/engine.wasm','rb').read()),('words',open('data/words.txt','rb').read()),('fam',open('data/fam.bin','rb').read()),('leaves',lv.tobytes()),('win',open(sys.argv[2],'rb').read())]:
    s=d(b); print(k,len(b),len(s)); o+=f'{k}:"{s}",\n'
open('web/engine-data.js','w').write(o+'};\n')
