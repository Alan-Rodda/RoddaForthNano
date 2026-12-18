const {CPU,avrInstruction}=require('avr8js'),fs=require('fs'),assert=require('assert')
const flash=new Uint16Array(16384).fill(65535), b=new Uint8Array(flash.buffer)
function load(file){for(let l of fs.readFileSync(file,'utf8').split('\n')){
 if(l.slice(7,9)=='00') b.set(Buffer.from(l.slice(9,9+2*parseInt(l.slice(1,3),16)),'hex'),parseInt(l.slice(3,7),16))}}
load('../ISP/Nano05-ISP-ONLY.hex')
let buf=new Uint16Array(64).fill(65535),writes=[],fail=0
function spm(cpu){
const z=cpu.dataView.getUint16(30,true),a=z&0xff80,d=cpu.data[87]
assert(cpu.pc>=0x3c00)
if(cpu.pc<0x3f00)assert(a>=0x4800&&a<0x7800)
if(d==3)b.fill(255,a,a+128)
else if(d==1)buf[(z>>1)&63]=cpu.dataView.getUint16(0,true)
else if(d==5){flash.set(buf,a/2);buf.fill(65535);writes.push(a);if(fail&&!--fail)b[a]^=1}
else assert(d==17)
cpu.data[87]=0
}
function run(s,boot=false,setup=null){
const cpu=new CPU(flash,2048),input=Array.from(s);let out='',idle=0
cpu.pc=boot?0x3c00:0
if(setup)setup(cpu)
cpu.readHooks[192]=()=>32+(input.length?128:0)
cpu.readHooks[198]=()=>input.shift().charCodeAt(0)
cpu.writeHooks[198]=v=>{out+=String.fromCharCode(v);return true}
for(let i=0;i<16000000;i++){
 if(flash[cpu.pc]==0x95e8)spm(cpu)
 avrInstruction(cpu)
 if(!input.length&&cpu.pc===parseInt(fsMain,16)&&++idle>1)break
}
if (process.env.VERBOSE) console.log(out.trim())
assert(!input.length&&idle>0)
return out}
const fsMain=fs.readFileSync('main.map','utf8').match(/^MAIN\s+L\s+(\w+)/m)[1]
function serial(){
 const cpu=new CPU(flash,2048)
 cpu.pc=0x3c00;cpu.data[0x54]=2
 const input=[0x30,32,0x75,32],out=[],expected=[20,16,20,30,149,15,16]
 const addr=a=>{input.push(0x55,(a>>1)&255,a>>9,32);expected.push(20,16)}
 const orig=b.slice()
 b.fill(255,0,0x4800)
 for(let a=0;a<0x4800;a+=128){
   if(orig.slice(a,a+128).every(v=>v==255))continue
   addr(a);input.push(0x64,0,128,70,...orig.slice(a,a+128),32);expected.push(20,16)
   addr(a);input.push(0x74,0,128,70,32);expected.push(20,...orig.slice(a,a+128),16)
 }
 input.push(0x51,32);expected.push(20,16)
 let j=0
 cpu.readHooks[192]=()=>32+(j<input.length?128:0)
 cpu.readHooks[198]=()=>input[j++]
 cpu.writeHooks[198]=v=>{out.push(v);return true}
 for(let i=0;i<10000000&&out.length<expected.length;i++){
  if(flash[cpu.pc]==0x95e8)spm(cpu)
  avrInstruction(cpu)
 }
 console.log('STK500v1',j,input.length,out.length,expected.length,cpu.pc.toString(16))
 assert(out.length==expected.length)
 assert.deepStrictEqual(out,expected)
 assert.deepStrictEqual(b,orig)
 writes=[]
}
serial()
function expect(s,part){
 const out=run(s+'\n',true)
 if(!out.includes(part))throw Error('expected '+part)
}
expect('SAVE .','0  ok')
expect(': DOUBLE-IT 2 * ;\n: QUADRUPLE DOUBLE-IT DOUBLE-IT ;\nSAVE-CHECK .S\nSAVE .\nUNUSED .','768  ok')
assert.equal(writes.length,1)
const base=b.slice()
expect('10 QUADRUPLE .','40  ok')
expect('42 CONSTANT ANSWER\n: TEST IF ANSWER ELSE 7 THEN ;\n: SUM 0 10 0 DO I + LOOP ;\n: TEXT ." Hello World!" ;\n: BIG 1280 2046 + ;\nSAVE .','-1  ok')
expect('1 TEST . 0 TEST . SUM . TEXT BIG . 10 QUADRUPLE .','42 7 45 Hello World!3326 40')
expect(': Q 0 5 5 ?DO 1 + LOOP ;\n: PL 0 10 0 DO I + 2 +LOOP ;\n: DN BEGIN 1 - DUP 0= UNTIL ;\n: M QUADRUPLE 2 + ;\nSAVE .','-1  ok')
expect('Q . PL . 3 DN . 4 M .','0 20 0 18')
expect('VARIABLE V\nSAVE .\n22 V ! V @ .','22  ok')
expect(': BAD S" HELLO" ;\nSAVE .','0  ok')
expect(': BAD 12 ;\nERASE-FLASH .','0  ok')
expect(': FOO 2 ;\n'.repeat(48)+'UNUSED .\nSAVE-CHECK .S\nSAVE .','-1  ok')
expect('FOO . SUM .','2 45  ok')
assert.deepStrictEqual(b.slice(0x7780),base.slice(0x7780))
fail=1
expect(': BAD 45 ;\nSAVE .\nBAD .','45  ok')
expect('SUM .\nBAD',' ?  ok')
expect('ERASE-FLASH .','-1  ok')
assert(b.slice(0x4800,0x7800).every(v=>v===255))
expect('SUM',' ?  ok')
const noGate=b.slice()
b.fill(255,0x7800,0x7e00)
assert(run(': N 4 ; SAVE . N .\n').includes('0 4  ok'))
b.set(noGate)
expect(': OLD 6 ; SAVE .','-1  ok')
let saved=b.slice()
expect(': NEW 13 ;\n'.repeat(25)+'SAVE .','-1  ok')
b.set(saved.slice(0x7700,0x7780),0x7700)
expect('OLD . NEW','6  ?')
expect('ERASE-FLASH .','-1  ok')
for(let k=0;k<13;k++)expect(': ABC 7 ;\n'.repeat(48)+'SAVE .','-1  ok')
for(let k=0;k<5;k++)expect(': FULL 8 ; SAVE .','-1  ok')
const full=b.slice()
expect(': ENDTEST 321 ; SAVE . ENDTEST .','0 321  ok')
assert.deepStrictEqual(b,full)
expect('ABC . FULL .','7 8  ok')
expect('ERASE-FLASH .','-1  ok')
assert.deepStrictEqual(b,noGate)
console.log('PASS')
const {AVRIOPort,portBConfig,portCConfig,portDConfig}=require('avr8js')
function gpio(s,initial=()=>{}){
 let cpu
 const out=run(s+'\n',true,c=>{
  cpu=c
  const ports=[portBConfig,portCConfig,portDConfig].map(config=>new AVRIOPort(c,config))
  initial(c,ports)
 })
 return {out,cpu}
}
for(let n=2;n<=19;n++){
 const idx=n<8?2:n<14?0:1, bit=n<8?n:n<14?n-8:n-14
 const mask=1<<bit,ddr=[36,39,42][idx]
 for(const [cmd,dir,latch] of [['OUTPUT HIGH',1,1],['OUTPUT HIGH LOW',1,0],['OUTPUT TOGGLE',1,1],['OUTPUT TOGGLE TOGGLE',1,0],['OUTPUT HIGH INPUT',0,0],['OUTPUT PULLUP',0,1],['PULLUP OUTPUT',1,1]]){
  const {cpu,out}=gpio(cmd.split(' ').map(w=>n+' '+w).join(' ')+' .S',(c)=>{
   for(const r of [36,39,42]){c.writeData(r,255^mask);c.writeData(r+1,255^mask)}
  })
  assert(out.includes('<0>'),out)
  for(const r of [36,39,42]){
   assert.equal(cpu.data[r],r===ddr&&dir?255:255^mask)
   assert.equal(cpu.data[r+1],r===ddr&&latch?255:255^mask)
  }
 }
 for(const state of [true,false]){
  const {out}=gpio(n+' INPUT '+n+' PIN@ . .S',(c,p)=>p[idx].setPin(bit,state))
  assert(out.includes((state?'-1':'0')+' <0>'),out)
 }
}
for(const n of [0,1,-1,20,21,269]){
 const {out,cpu}=gpio('42 '+n+' PIN! .S')
 assert(out.includes('invalid pin')&&out.includes('<2> 42 '+n),out)
 assert(cpu.data.slice(35,44).every(v=>!v))
}
for(const w of ['HIGH','LOW','OUTPUT','INPUT','PULLUP','TOGGLE','PIN@','13 PIN!']){
 const {out}=gpio(w+' .S')
 assert(out.includes('stack underflow')&&out.includes(w==='13 PIN!'?'<1> 13':'<0>'),out)
}
const pins=gpio('13 OUTPUT 256 13 PIN! 13 PIN@ . 0 13 PIN! 13 PIN@ . .S')
assert(pins.out.includes('-1 0 <0>'),pins.out)
expect('13 CONSTANT LED 2 CONSTANT BUTTON\n: CHECK BUTTON PIN@ 0= LED PIN! ;\n: SETUP LED OUTPUT BUTTON PULLUP ;\nSAVE .','-1  ok')
for(const state of [true,false]){
 const {out,cpu}=gpio('SETUP CHECK LED PIN@ . .S R.S',(c,p)=>p[2].setPin(2,state))
 assert(out.includes((state?'0':'-1')+' <0>')&&out.includes('[ ]'),out)
}
console.log('GPIO PASS')
// Migration fixture generated with the v0.4 application and erased Flash.
expect('ERASE-FLASH .','-1  ok')
b.set(Buffer.from(fs.readFileSync('v04-page.txt','utf8').trim(),'hex'),0x7780)
assert(gpio('FLASH10 LED .').out.includes('13  ok'))
expect(': AUTOSTART FLASH10 ." READY" CR ; SAVE .','-1  ok')
const high=(c,p)=>p[2].setPin(2,true)
const low=(c,p)=>p[2].setPin(2,false)
const ready=gpio('21 DOUBLE . .S R.S',high)
assert(ready.out.includes('READY\r\n21 DOUBLE')&&ready.out.includes('42 <0>')&&ready.out.includes('[ ]'),ready.out)
assert.equal(ready.cpu.data[43]&4,0)
const skipped=gpio('LED .',low)
assert(skipped.out.includes('AUTOSTART bypassed')&&!skipped.out.includes('READY')&&skipped.out.includes('13  ok'),skipped.out)
assert.equal(skipped.cpu.data[43]&4,0)
assert(gpio(': AUTOSTART LED OUTPUT BEGIN LED TOGGLE 1 MS AGAIN ; SAVE .',high).out.includes('-1  ok'))
const before=b.slice()
{
 const cpu=new CPU(flash,2048)
 cpu.pc=0x3c00
 const pb=new AVRIOPort(cpu,portBConfig),pd=new AVRIOPort(cpu,portDConfig)
 pd.setPin(2,true)
 let changes=0
 pb.addListener((v,old)=>{if((v^old)&32)changes++})
 cpu.readHooks[192]=()=>32
 for(let i=0;i<4000000&&changes<10;i++){
   assert(cpu.pc!==parseInt(fsMain,16))
   avrInstruction(cpu)
 }
 assert.equal(changes,10)
}
assert(gpio('LED .',low).out.includes('13  ok'))
assert.deepStrictEqual(b,before)
assert(gpio(': AUTOSTART ; SAVE .',low).out.includes('-1  ok'))
assert(gpio('LED .',high).out.includes('13  ok'))
assert(gpio('9 CONSTANT AUTOSTART SAVE .',high).out.includes('-1  ok'))
assert(gpio('.S',high).out.includes('<0>'))
console.log('AUTOSTART PASS')
