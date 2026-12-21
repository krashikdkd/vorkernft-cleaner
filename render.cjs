const sharp = require('sharp'), fs=require('fs');
const S=2,W=1000,H=660;
const ink='#201c19',orange='#fa501b';
const svg=(w,h,content)=>Buffer.from(`<svg xmlns="http://www.w3.org/2000/svg" width="${w*S}" height="${h*S}" viewBox="0 0 ${w} ${h}">${content}</svg>`);
const text=(x,y,size,weight,content,fill=ink,space=0,family='Inter')=>`<text x="${x}" y="${y}" font-family="${family}" font-size="${size}" font-weight="${weight}" fill="${fill}" letter-spacing="${space}">${content}</text>`;
const logo=`<path d="M1 4h10l10 23L32 4h10L26 38H16z" fill="${orange}"/><path d="M15 4h12l-6 14z" fill="${ink}"/>`;
const mark=`<g transform="translate(49 35) scale(.93)">${logo}</g>${text(96,63,29,700,'vorkernft',ink,-1.45)}<path d="M241 44v20" stroke="#ada198"/>${text(258,59,13,700,'CLEANER','#6c625b',1.8)}`;
const hero=text(47,199,66,700,'Проверка',ink,-3.3)+text(47,267,66,700,'компьютера',ink,-3.3)+
text(51,318,19,400,'Поиск и устранение угроз с помощью','#605751',-.45)+text(51,345,19,400,'Microsoft Defender.','#605751',-.45);
const paths=[
 '<path d="M8 3H5a2 2 0 0 0-2 2v3m13-5h3a2 2 0 0 1 2 2v3M3 16v3a2 2 0 0 0 2 2h3m8 0h3a2 2 0 0 0 2-2v-3M2 12h20"/>',
 '<path d="M13.5 2 4 14h7L10 22 20 9h-8z"/>',
 '<path d="M20 5v5h-5m-11 9v-5h5M4.6 9a7.9 7.9 0 0 1 13-2.7L20 10M4 14l2.4 3.7A7.9 7.9 0 0 0 19.4 15"/>',
 '<path d="M12 2 3.8 5v6c0 5.2 3.6 8.6 8.2 11 4.6-2.4 8.2-5.8 8.2-11V5zM8.8 11.6l2.3 2.3 4.5-4.6"/>',
 '<path d="m13 11 7.7-8m-11 6 5.5 5.5-5.6 6.1c-3.1-.1-6-2.5-7.5-5.4 3.9.4 4.6-4 7.6-6.2Zm-3.6 8.9 2.2-2.4M15 21h7m-5-4h3"/>'
];
const icon=(i,x,y,s,c,sw=1.9)=>`<g transform="translate(${x} ${y}) scale(${s/24})" fill="none" stroke="${c}" stroke-width="${sw}" stroke-linejoin="round" stroke-linecap="round">${paths[i]}</g>`;
const labels=['Полная проверка','Быстрая','Обновить базы','Журнал защиты','Очистка диска'];
const hints=['Базы антивируса','Угрозы и действия','Временные файлы'];
const buttons=[[51,389,226,60],[289,389,163,60],[35,523,302,105],[349,523,302,105],[663,523,302,105]];
function button(i,st) {
 const [x,y,w,h]=buttons[i], hot=st===1,down=st===2;
 let body;
 if(i<2){
   const fg=i===0?'#fff':ink;
   const bg=i===0?(down?'#b32c03':hot?'#ff6026':'#ed430c'):(down?'#f7d8c6':hot?'#fff9f3':'#fffaf6');
   body=`<rect x="1" y="1" width="${w-2}" height="${h-2}" rx="29" fill="${bg}" stroke="${i===0?bg:hot?orange:'#cdbbb0'}" stroke-width="1.25"/>`+
     icon(i,22,18,24,fg)+text(57,36,17,700,labels[i],fg,-.55);
 }else{
   body=`<rect x="1" y="1" width="300" height="103" rx="22" fill="${down?'#ffecdf':'#fffcf9'}" fill-opacity="${hot?1:.92}" stroke="${hot||down?orange:'#e7d9cf'}" stroke-width="1.3"/>`+
   icon(i,21,35,34,orange,1.8)+text(69,47,19,700,labels[i],ink,-.7)+text(69,70,14.5,400,hints[i-2],'#6c625c',-.25)+
   `<path d="M264 36h12v12m-12 0 12-12" fill="none" stroke="${hot?orange:ink}" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"/>`;
 }
 return `<g transform="translate(${x} ${y-380+st*260})">${body}</g>`;
}
async function run(){
 const bg=await sharp('shield.png').resize(1820,1214).png().toBuffer();
 const plate=svg(W,H,`<defs><linearGradient id="wash"><stop stop-color="#faf0e9"/><stop offset=".18" stop-color="#faf0e9"/><stop offset=".48" stop-color="#faf0e9" stop-opacity="0"/></linearGradient><linearGradient id="edge" x2="0" y2="1"><stop offset=".72" stop-color="#f8ece4" stop-opacity="0"/><stop offset=".916" stop-color="#f8ece4"/></linearGradient></defs><rect width="1000" height="660" fill="url(#wash)"/><rect width="1000" height="660" fill="url(#edge)"/>${mark}`);
 await sharp({create:{width:W*S,height:H*S,channels:3,background:'#f8ece4'}}).composite([{input:bg,left:180,top:0},{input:plate,left:0,top:0}]).removeAlpha().png().toFile('base.png');
 await sharp(svg(500,245,`<g transform="translate(0 -116)">${hero}</g>`)).png().toFile('intro.png');
 let out='';
 for(let s=0;s<3;s++)for(let i=0;i<5;i++)out+=button(i,s);
 await sharp(svg(1000,780,out)).png().toFile('buttons.png');
 const b=await sharp('buttons.png').extract({top:0,left:0,width:2000,height:520}).png().toBuffer();
 const view=await sharp('base.png').composite([{input:'intro.png',left:0,top:232},{input:b,left:0,top:760}]).png().toBuffer();
 await sharp(view).resize(1200).png().toFile('preview.png');
 const appLogo=`<rect width="128" height="128" rx="32" fill="#221d1a"/><g transform="translate(15 16) scale(2.32)">${logo.replace(ink,'#fff8f1')}</g>`;
 await sharp(svg(128,128,appLogo)).png().toFile('appicon.png');
}
run().catch(e=>{console.error(e);process.exit(1)});
