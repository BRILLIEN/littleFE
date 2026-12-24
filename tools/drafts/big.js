const {chromium}=require('playwright');(async()=>{const b=await chromium.launch();const S=process.argv[2];const p=await b.newPage();await p.goto('file:///home/user/littlefe/web/index.html');await p.waitForTimeout(800);
let src=require('fs').readFileSync('/home/user/littlefe/web/house.js','utf8');const rep=(a,c)=>{if(!src.includes(a))throw a;src=src.replace(a,c)};
rep('CS = 84, OX = 42, OY = 66, U = .17','CS = 210, OX = 105, OY = 160, U = .46');rep('EW = wow ? 8 : 7, EH = wow ? 10 : 9','EW = wow ? 8 : 7, EH = wow ? 10 : 9');
const o=await p.evaluate(src=>{const cs=new Function(src+';return catSprite')();const look=JSON.parse(document.getElementById('code').value),r={};
const f=(n,act,step,mood,t=1.2)=>{const c=document.createElement('canvas');c.width=c.height=210;const s=cs({x:0,y:0,z:0,dir:1,act,t,step,rot:-.2,stam:1,row:0},{look,mood,gaze:[.4,0],pat:look[8]},t);c.getContext('2d').putImageData(new ImageData(s.data,210,210),0,0);r[n]=c.toDataURL()};
f('bsit','sit',0,'neutral');f('bwalk','walk',1,'neutral');f('bloaf','loaf',0,'happy');
const g=(n,act,mood,rot)=>{const c=document.createElement('canvas');c.width=c.height=84;const s=catSprite({x:0,y:0,z:0,dir:1,act,t:1.2,step:0,rot,stam:1,row:0},{look,mood,gaze:[.4,0],pat:look[8]},1.2);c.getContext('2d').putImageData(new ImageData(s.data,84,84),0,0);r[n]=c.toDataURL()};
g('leap','leap','happy',-.25);g('loaf','loaf','happy',0);return r},src);
for(const k in o)require('fs').writeFileSync(S+'/fm/'+k+'.png',Buffer.from(o[k].split(',')[1],'base64'));await b.close()})()
