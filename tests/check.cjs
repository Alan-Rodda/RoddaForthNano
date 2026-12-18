const {CPU,avrInstruction}=require('avr8js'),fs=require('fs'),assert=require('assert')
const flash=new Uint16Array(16384).fill(65535), b=new Uint8Array(flash.buffer)
function load(file){for(let l of fs.readFileSync(file,'utf8').split('\n')){
 if(l.slice(7,9)=='00') b.set(Buffer.from(l.slice(9,9+2*parseInt(l.slice(1,3),16)),'hex'),parseInt(l.slice(3,7),16))}}
load('../ISP/Nano03-ISP-ONLY.hex')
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
function run(s,boot=false){
const cpu=new CPU(flash,2048),input=Array.from(s);let out='',idle=0
cpu.pc=boot?0x3c00:0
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
