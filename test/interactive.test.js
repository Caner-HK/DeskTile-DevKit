'use strict';
const test=require('node:test'),assert=require('node:assert/strict'),fs=require('node:fs'),path=require('node:path'),os=require('node:os'),{spawnSync}=require('node:child_process');
const kit=path.resolve(__dirname,'..'),exe=path.join(kit,'renderer/interactive.exe');
const available=process.platform==='win32'&&fs.existsSync(exe);
const {buildNativePreview}=require('../lib/native-preview'),core=require('../lib/core');
function sandbox(sample){const fixtures=path.join(kit,'build/interactive-fixtures');fs.mkdirSync(fixtures,{recursive:true});const root=fs.mkdtempSync(path.join(fixtures,'app-'));fs.cpSync(path.join(kit,'sdk-bundle/examples',sample),root,{recursive:true,filter:p=>!p.includes(path.sep+'.desktile')&&!p.includes(path.sep+'dist')});return root;}
function run(root,steps,locale='en-US',theme='light',env=process.env){const f=path.join(root,'scenario.json');fs.writeFileSync(f,JSON.stringify(steps));const r=spawnSync(exe,[root,path.join(kit,'renderer/ui-fonts.pack'),locale,theme,f],{encoding:'utf8',env,timeout:60000,windowsHide:true});assert.equal(r.status,0,r.stdout+'\n'+r.stderr);}
function snapshot(root,name){return {action:'save',path:path.join(root,name)};}
function rows(root,name){return JSON.parse(fs.readFileSync(path.join(root,name+'.json'),'utf8'));}
function point(row){assert.ok(row,'Expected component in actual layout');return {action:'tap',x:row.x+Math.floor(row.width/2),y:row.y+Math.floor(row.height/2)};}

test('bundled JavaScript and Native samples share the desktop and dispatch a cold Control Center action',{skip:!available},async()=>{
 const js=sandbox('samples-js'),native=sandbox('samples-native');
 const tap=(x,y)=>({action:'tap',x,y});
 const drag=(x,y,toX,toY)=>[
  {action:'down',x,y},{action:'move',x:toX,y:toY},{action:'up',x:toX,y:toY},
  {action:'wait',ms:320}
 ];
 const allow={action:'permission',allow:1};
 const back={action:'back'};
 const rise=drag(400,440,400,180);
 const pull=drag(400,4,400,440);
 const count=Buffer.from('count').toString('hex');
 function saved(root,id){return fs.readFileSync(path.join(root,'.desktile/preview-data',id,'private',count));}
 try {
  await buildNativePreview(native,core.sdkRoot(),core.run);
  run(js,[
   tap(155,327),allow,{action:'wait',ms:300},...pull,tap(240,264),{action:'wait',ms:250},
   tap(160,402),allow,back,
   tap(277,155),tap(225,142),...rise,...rise,tap(216,370),...rise,...rise,tap(760,382),
   back,back,back,...pull,...drag(140,70,7,70),tap(85,86),{action:'wait',ms:250},back,
   tap(75,345),tap(160,225),back
  ],'en-US','light',{
   ...process.env,DESKTILE_PREVIEW_PROJECTS_JSON:JSON.stringify([native]),
   DESKTILE_PREVIEW_CONFIG_DIR:path.join(js,'preferences')
  });
  assert.equal(saved(js,'com.example.desktile.samplesjs').toString(),'1');
  assert.equal(saved(native,'com.example.desktile.samplesnative').readUInt32LE(),1);
 } finally {
  fs.rmSync(js,{recursive:true,force:true});
  fs.rmSync(native,{recursive:true,force:true});
 }
});

test('Control Center preserves both endpoint frames, including release and return to page one',{skip:!available},()=>{
 const root=sandbox('timer-js');
 const tap=(x,y)=>({action:'tap',x,y});
 const wait=(ms=320)=>({action:'wait',ms});
 const pointer=(action,x,y)=>({action,x,y,ms:1});
 const save=name=>snapshot(root,name);
 const rise=[pointer('down',400,440),pointer('move',400,180),pointer('up',400,180),wait()];
 const pull=[pointer('down',400,4),pointer('move',400,440),pointer('up',400,440),wait()];
 const tiles=name=>fs.readFileSync(path.join(root,name+'.rgb565')).subarray(48*1600,140*1600);
 try {
  run(root,[
   {action:'back'},tap(747,67),wait(390),tap(227,128),tap(225,142),...rise,...rise,
   tap(216,370),...rise,...rise,tap(760,192),
   {action:'back'},{action:'back'},{action:'back'},...pull,save('first'),
   pointer('down',760,78),pointer('move',420,78),save('mid-forward'),
   pointer('move',-40,78),save('end-forward'),pointer('up',-40,78),save('released-forward'),wait(),save('second'),
   pointer('down',48,78),pointer('move',108,78),save('short-drag'),
   pointer('up',108,78),wait(),save('short-return'),
   pointer('down',48,78),pointer('move',848,78),save('end-back'),
   pointer('up',848,78),save('released-back'),wait(),save('returned-first'),
  ],'en-US','light',{...process.env,DESKTILE_PREVIEW_PROJECTS_JSON:'[]',
     DESKTILE_PREVIEW_CONFIG_DIR:path.join(root,'prefs')});
  assert.notDeepEqual(tiles('first'),tiles('second'),'The preview must have both control pages');
  assert.ok(!tiles('mid-forward').equals(tiles('first')));
  assert.ok(!tiles('mid-forward').equals(tiles('second')));
  assert.ok(tiles('end-forward').equals(tiles('second')),'Endpoint 800 must already show page two');
  assert.ok(tiles('released-forward').equals(tiles('second')),'Release must not repaint page one');
  assert.ok(!tiles('short-drag').equals(tiles('second')));
  assert.ok(tiles('short-return').equals(tiles('second')));
  assert.ok(tiles('end-back').equals(tiles('first')),'Endpoint 0 must already show page one');
  assert.ok(tiles('released-back').equals(tiles('first')),'Release must not repaint page two');
  assert.ok(tiles('returned-first').equals(tiles('first')));
 } finally {fs.rmSync(root,{recursive:true,force:true});}
});

test('status bar survives app exit, desktop navigation and control center dismissal',{skip:!available},()=>{
 const root=sandbox('timer-js');
 const save=name=>({action:'save',path:path.join(root,name)});
 const tap=(x,y)=>({action:'tap',x,y});
 const drag=(start,end)=>['down','move','up'].map((action,index)=>({action,x:350,y:index===0?start:end}));
 const wait={action:'wait',ms:300};
 try {
  for(const theme of ['light','dark']){
   run(root,[
    {action:'back'},wait,save('desktop'),tap(748,68),save('desktop-slide'),
    {action:'wait',ms:400},save('apps'),
    ...drag(4,440),wait,save('center'),...drag(463,20),wait,save('dismissed'),
   ],'en-US',theme);
   function frame(name){return fs.readFileSync(path.join(root,name+'.rgb565'));}
   for(const name of ['desktop','apps','center','dismissed']){
    const pixels=frame(name);
    const background=pixels.readUInt16LE(2*550);
    for(const [left,right] of [[14,100],[659,790]]){
     let foreground=0;
     for(let y=0;y<32;y++)for(let x=left;x<right;x++)
      if(pixels.readUInt16LE(2*(800*y+x))!==background)foreground++;
     assert.ok(foreground>100,`${theme}/${name}: missing clock or connectivity indicators`);
    }
   }
   const body=name=>frame(name).subarray(32*1600);
   assert.notDeepEqual(body('desktop-slide'),body('desktop'));
   assert.notDeepEqual(body('desktop-slide'),body('apps'));
   assert.deepEqual(frame('apps').subarray(2*660,800*64),frame('dismissed').subarray(2*660,800*64));
  }
 } finally {fs.rmSync(root,{recursive:true,force:true});}
});

test('All apps index and both screenshot routes use firmware presentation',{skip:!available},()=>{
 const root=sandbox('timer-js');
 const tap=(x,y)=>({action:'tap',x,y});
 const wait=(ms=360)=>({action:'wait',ms});
 const save=name=>snapshot(root,name);
 const pull=y=>[
  {action:'down',x:380,y:4},{action:'move',x:380,y},{action:'up',x:380,y},wait()
 ];
 try {
  run(root,[
   {action:'back'},tap(748,66),wait(400),save('list'),
   tap(120,64),wait(),save('index'),
   {action:'back'},save('list-again'),
   ...pull(440),tap(705,85),wait(),save('full-after-shot'),
   {action:'back'},wait(),...pull(180),tap(705,85),wait(600),save('compact-after-shot'),
  ],'en-US','dark',{
   ...process.env,DESKTILE_PREVIEW_PROJECTS_JSON:'[]',DESKTILE_PREVIEW_CONFIG_DIR:path.join(root,'prefs')
  });
  const body=name=>fs.readFileSync(path.join(root,name+'.rgb565')).subarray(32*1600);
  assert.ok(!body('index').equals(body('list')),'The letter index must change the All apps surface');
  assert.ok(body('list-again').equals(body('list')),'Closing the index must restore the list');
  assert.ok(body('compact-after-shot').equals(body('list')),'Compact capture must close the panel before saving');
  const dir=path.join(root,'.desktile/preview-data/system/desktile/user/Pictures/Screenshots');
  const captures=fs.readdirSync(dir);
  assert.equal(captures.length,2);
  for(const name of captures){
   const png=fs.readFileSync(path.join(dir,name));
   assert.equal(png.subarray(1,4).toString(),'PNG');
   assert.equal(png.readUInt32BE(16),800);
   assert.equal(png.readUInt32BE(20),480);
  }
  assert.ok(captures.some(name=>name.startsWith('ControlCenter-')));
  assert.ok(captures.some(name=>name.startsWith('Apps-')));
 }finally{fs.rmSync(root,{recursive:true,force:true});}
});

test('preview authorization uses the firmware permission dialog and handles its Allow button',{skip:!available},()=>{
 const root=sandbox('samples-js');
 const tap=(x,y)=>({action:'tap',x,y});
 const wait={action:'wait',ms:380};
 try {
  run(root,[
   snapshot(root,'sample'),tap(160,327),wait,snapshot(root,'permission-dialog'),
   tap(540,352),wait,snapshot(root,'posted-banner'),
   {action:'down',x:220,y:52},{action:'move',x:220,y:230},{action:'up',x:220,y:230},
   wait,snapshot(root,'full-notification')
  ],'en-US','light');
  const pixels=name=>fs.readFileSync(path.join(root,name+'.rgb565'));
  assert.ok(!pixels('sample').equals(pixels('permission-dialog')),'A visible system dialog must cover the app');
  assert.ok(!pixels('permission-dialog').equals(pixels('posted-banner')),'Allow must close the dialog');
  // The notification is present after dragging down from its banner. It
  // includes the accent tile in the first notification row.
  assert.equal(pixels('full-notification').readUInt16LE((260*800+30)*2),0xfcc0);
 }finally{fs.rmSync(root,{recursive:true,force:true});}
});

test('appearance long press routes to Personalization and desktop drag has a distinct settle frame',{skip:!available},()=>{
 const root=sandbox('timer-js'),save=name=>snapshot(root,name);
 const pointer=(action,x,y)=>({action,x,y});
 const wait=ms=>({action:'wait',ms});
 try {
  run(root,[
   {action:'back'},wait(240),save('desktop'),
   pointer('down',400,4),pointer('move',400,180),pointer('up',400,180),wait(390),
   pointer('down',360,85),wait(540),pointer('up',360,85),wait(310),save('appearance'),
   {action:'back'},{action:'back'},save('returned'),
   pointer('down',96,152),wait(560),save('edit'),
   pointer('move',180,260),wait(40),pointer('up',180,260),save('settling'),wait(250),save('settled'),
   {action:'back'},wait(250),save('finished')
  ],'en-US','light',{...process.env,DESKTILE_PREVIEW_PROJECTS_JSON:'[]',
    DESKTILE_PREVIEW_CONFIG_DIR:path.join(root,'prefs')});
  const body=name=>fs.readFileSync(path.join(root,name+'.rgb565')).subarray(32*1600);
  assert.ok(!body('appearance').equals(body('desktop')));
  assert.equal(body('appearance').readUInt16LE((115-32)*1600+200*2),0xffff);
  assert.ok(body('returned').equals(body('desktop')));
  assert.ok(!body('edit').equals(body('desktop')));
  assert.ok(!body('settling').equals(body('settled')));
  assert.ok(!body('finished').equals(body('settled')));
 }finally{fs.rmSync(root,{recursive:true,force:true});}
});

test('JS and Native templates switch system languages live and animate Large text',{skip:!available},async()=>{
 for(const kind of ['javascript','native']){
  const parent=fs.mkdtempSync(path.join(kit,'build/language-test-')),root=path.join(parent,'app');
  try{
   await core.create(root,{kind,id:'com.example.languages',name:'Reading',author:'DeskTile'});
   if(kind==='native')await buildNativePreview(root,core.sdkRoot(),core.run);
   run(root,[snapshot(root,'english'),{action:'language',value:'zh-CN'},snapshot(root,'simplified'),{action:'language',value:'zh-HK'},snapshot(root,'traditional'),{action:'language',value:'en-US'},snapshot(root,'english-again'),{action:'tap',x:44,y:66},{action:'wait',ms:400},snapshot(root,'nav')]);
   for(const [name,slogan] of [['english','Small Tile. Big Style.'],['simplified','小小桌面，大有可能。'],['traditional','諗得到，玩得到。'],['english-again','Small Tile. Big Style.']])assert.ok(rows(root,name).some(r=>r.text===slogan),kind+' '+name);
   const settings=rows(root,'nav').find(r=>r.text==='Settings');
   const visit=[{action:'tap',x:44,y:66},{action:'wait',ms:400},point(settings),{action:'wait',ms:220}];
   run(root,[...visit,snapshot(root,'off'),{action:'tap',x:720,y:142,ms:1},snapshot(root,'starting'),{action:'wait',ms:180},snapshot(root,'on'),{action:'language',value:'zh-HK'},snapshot(root,'translated-setting')]);
   const region=name=>{const data=fs.readFileSync(path.join(root,name+'.rgb565'));return Buffer.concat(Array.from({length:56},(_,y)=>data.subarray((114+y)*1600+664*2,(114+y)*1600+776*2)));};
   assert.notDeepEqual(region('off'),region('on'),'Toggle must visibly reflect the persisted setting');
   assert.notDeepEqual(region('starting'),region('on'),'Toggle must advance after its first presented frame');
   assert.ok(rows(root,'translated-setting').some(r=>r.text==='大字體'));
   run(root,[snapshot(root,'reopened'),...visit,{action:'tap',x:720,y:142},{action:'wait',ms:180},snapshot(root,'off-again')]);
   const article=r=>r.find(x=>x.text?.startsWith('Keep your favourite'));
   assert.ok(article(rows(root,'reopened')).height>article(rows(root,'english')).height);
   assert.deepEqual(region('off'),region('off-again'));
   const out=path.join(kit,'build/interactive-evidence');fs.mkdirSync(out,{recursive:true});for(const n of ['english','simplified','traditional','off','on'])fs.copyFileSync(path.join(root,n+'.rgb565'),path.join(out,'language-'+kind+'-'+n+'.rgb565'));
  }finally{fs.rmSync(parent,{recursive:true,force:true});}
 }
});

test('Native C++ template receives pointer events, switches pages and persists settings',{skip:!available},async()=>{
 const parent=fs.mkdtempSync(path.join(kit,'build/native-test-')),root=path.join(parent,'Application with spaces');
 try{
  await core.create(root,{kind:'native',id:'com.example.nativepreview',name:'Native preview',author:'DeskTile'});
  const source=fs.readFileSync(path.join(root,'src/main.cpp'));
  await buildNativePreview(root,core.sdkRoot(),core.run);
  assert.deepEqual(fs.readFileSync(path.join(root,'src/main.cpp')),source,'Desktop compilation must preserve application sources');
  run(root,[snapshot(root,'home'),{action:'tap',x:44,y:66},{action:'wait',ms:400},snapshot(root,'navigation')]);
  const settings=rows(root,'navigation').find(x=>x.text==='Settings');assert.ok(settings);
  run(root,[{action:'tap',x:44,y:66},{action:'wait',ms:400},point(settings),{action:'wait',ms:200},snapshot(root,'settings')]);
  assert.ok(rows(root,'settings').some(x=>x.text==='Large text'));
  const toggle=rows(root,'settings').find(x=>x.width===112&&x.height===56);assert.ok(toggle);
  run(root,[{action:'tap',x:44,y:66},{action:'wait',ms:400},point(settings),{action:'wait',ms:200},point(toggle)]);
  run(root,[snapshot(root,'reopened'),{action:'theme',value:'dark'},snapshot(root,'dark')]);
  const article=r=>r.find(x=>x.text?.startsWith('Keep your favourite'));
  assert.ok(article(rows(root,'reopened')).height>article(rows(root,'home')).height,'Native setting should survive process restart');
  assert.deepEqual(rows(root,'reopened'),rows(root,'dark'));
  const out=path.join(kit,'build/interactive-evidence');fs.mkdirSync(out,{recursive:true});for(const n of ['home','navigation','settings','reopened','dark'])fs.copyFileSync(path.join(root,n+'.rgb565'),path.join(out,'native-'+n+'.rgb565'));
 }finally{fs.rmSync(parent,{recursive:true,force:true});}
});

test('JS and Native Nav animate all three states and restore content',{skip:!available},async()=>{
 for(const kind of ['javascript','native']){
  const parent=fs.mkdtempSync(path.join(kit,'build/nav-test-')),root=path.join(parent,'app');
  try{
   await core.create(root,{kind,id:'com.example.navpreview',name:'Navigation',author:'DeskTile'});
   const file=path.join(root,'src',kind==='native'?'main.cpp':'main.js');let source=fs.readFileSync(file,'utf8');
   source=kind==='native'?source.replace('ScaffoldOptions options;','ScaffoldOptions options;options.navigation.dismissed=NavigationMode::Icons;'):source.replace('bottomCount:1','bottomCount:1,navigation:{dismissed:"icons"}');fs.writeFileSync(file,source);
   if(kind==='native')await buildNativePreview(root,core.sdkRoot(),core.run);
   const tap={action:'tap',x:44,y:66,ms:1};
   run(root,[snapshot(root,'hidden'),tap,{action:'wait',ms:48},snapshot(root,'opening'),{action:'wait',ms:400},snapshot(root,'labels'),tap,{action:'wait',ms:48},snapshot(root,'folding'),{action:'wait',ms:220},snapshot(root,'icons'),tap,{action:'wait',ms:220},snapshot(root,'closed')]);
   const panel=name=>rows(root,name).find(r=>r.x===0&&r.y===104&&r.height===376&&r.width>0&&r.width<=320);
   assert.ok(panel('opening').width>0&&panel('opening').width<320);assert.equal(panel('labels').width,320);assert.ok(panel('folding').width>96&&panel('folding').width<320);assert.equal(panel('icons').width,96);assert.equal(panel('closed'),undefined);
   const pixels=n=>fs.readFileSync(path.join(root,n+'.rgb565'));assert.deepEqual(pixels('closed').subarray(104*1600),pixels('hidden').subarray(104*1600));
   const settings=rows(root,'labels').find(r=>r.text==='Settings');assert.ok(settings);
   run(root,[tap,{action:'wait',ms:400},point(settings),{action:'wait',ms:220},snapshot(root,'selected')]);assert.ok(rows(root,'selected').some(r=>r.text==='Large text'));
   const cycles=[];for(let i=0;i<40;i++)cycles.push(tap,{action:'wait',ms:400},tap,{action:'wait',ms:190},tap,{action:'wait',ms:190});run(root,[snapshot(root,'stress-base'),...cycles,snapshot(root,'stress-end')]);assert.deepEqual(pixels('stress-base').subarray(104*1600),pixels('stress-end').subarray(104*1600));
   const out=path.join(kit,'build/interactive-evidence');fs.mkdirSync(out,{recursive:true});for(const name of ['hidden','opening','labels','folding','icons','closed'])for(const suffix of ['.rgb565','.json'])fs.copyFileSync(path.join(root,name+suffix),path.join(out,'nav-'+kind+'-'+name+suffix));
  }finally{fs.rmSync(parent,{recursive:true,force:true});}
 }
});

test('App Menu uses intermediate sliding frames, preserves left content and restores after closing',{skip:!available},()=>{
 const root=sandbox('timer-js');try{
  run(root,[snapshot(root,'base'),{action:'tool',id:205,ms:16},snapshot(root,'entering'),{action:'wait',ms:300},snapshot(root,'open'),{action:'tap',x:600,y:378},snapshot(root,'leaving'),{action:'wait',ms:220},snapshot(root,'closed')]);
  const pixels=n=>fs.readFileSync(path.join(root,n+'.rgb565'));const base=pixels('base'),open=pixels('open');
  assert.notDeepEqual(pixels('entering'),open);assert.notDeepEqual(pixels('leaving'),open);assert.notDeepEqual(pixels('leaving'),pixels('closed'));
  for(let y=32;y<480;y++)assert.deepEqual(open.subarray(y*1600,y*1600+440*2),base.subarray(y*1600,y*1600+440*2),'Menu must preserve content outside its panel');
  assert.deepEqual(pixels('closed').subarray(32*1600),base.subarray(32*1600));
  const out=path.join(kit,'build/interactive-evidence');fs.mkdirSync(out,{recursive:true});for(const n of ['base','entering','open','leaving','closed'])fs.copyFileSync(path.join(root,n+'.rgb565'),path.join(out,'app-menu-'+n+'.rgb565'));
 }finally{fs.rmSync(root,{recursive:true,force:true});}
});
test('desktop animation presentation follows the selected frame rate',{skip:!available},()=>{
 const root=sandbox('timer-js');try{
  const out=path.join(kit,'build/interactive-evidence');fs.mkdirSync(out,{recursive:true});
  for(const rate of [60,30,15]){
   const file=path.join(out,'menu-cadence-'+rate+'.json');
   const result=spawnSync(exe,[root,path.join(kit,'renderer/ui-fonts.pack'),'en-US','light','--frame-probe',file,String(rate)],{encoding:'utf8',timeout:15000,windowsHide:true});
   assert.equal(result.status,0,result.stdout+'\n'+result.stderr);
   const frames=JSON.parse(fs.readFileSync(file));
   const gaps=frames.slice(1).map((time,i)=>time-frames[i]).filter(gap=>gap<120).sort((a,b)=>a-b);
   assert.ok(frames.length>rate*.8,rate+' FPS needs intermediate presented frames');
   assert.ok(gaps.length>5);
   const median=gaps[gaps.length>>1],expected=1000/rate;
   assert.ok(median>expected*.7&&median<expected*1.35,rate+' FPS median '+median);
  }
 }finally{fs.rmSync(root,{recursive:true,force:true});}
});

test('flat toolbar uses system font and exports actual GDI controls with full labels',{skip:!available},()=>{
 const root=sandbox('timer-js'),out=path.join(kit,'build/interactive-evidence');fs.mkdirSync(out,{recursive:true});
 try{run(root,[{action:'chrome',path:path.join(out,'toolbar.bmp')},{action:'tool',id:202},{action:'tool',id:203},{action:'chrome',path:path.join(out,'toolbar-selected.bmp')}]);const a=fs.readFileSync(path.join(out,'toolbar.bmp')),b=fs.readFileSync(path.join(out,'toolbar-selected.bmp'));assert.equal(a.toString('ascii',0,2),'BM');assert.notDeepEqual(a,b);}finally{fs.rmSync(root,{recursive:true,force:true});}
});

test('real window toolbar remains bound to the current host after repeated app relaunches',{skip:!available},()=>{
 const root=sandbox('timer-js');
 try{
  const result=spawnSync('python',[path.join(__dirname,'preview-window-input.py'),exe,root],{
   encoding:'utf8',timeout:45000,windowsHide:true,
  });
  assert.equal(result.status,0,result.stdout+'\n'+result.stderr);
  assert.match(result.stdout,/Relaunch 8: keyboard, mouse and accessibility OK/);
  assert.match(result.stdout,/Normal window close: exit 0/);
 }finally{fs.rmSync(root,{recursive:true,force:true});}
});
test('Timer recent durations render through QuickJS and persist start-only ordering',{skip:!available},()=>{
 const root=sandbox('timer-js');
 try{
  const data=path.join(root,'.desktile/preview-data/hk.caner.desktile.timer/private');fs.mkdirSync(data,{recursive:true});
  const state=Buffer.alloc(44);state.writeUInt32LE(3);state.writeUInt32LE(90000,4);state.writeUInt32LE(90000,8);
  [359999000,59000,120000].forEach((v,i)=>state.writeUInt32LE(v,32+4*i));
  const file=path.join(data,Buffer.from('timer-v1').toString('hex'));fs.writeFileSync(file,state);
  const out=path.join(kit,'build/interactive-evidence');fs.mkdirSync(out,{recursive:true});
  for(const [locale,labels] of [['en-US',['99:59:59','59 seconds','2 minutes']],['zh-CN',['99:59:59','59 秒','2 分钟']],['zh-HK',['99:59:59','59 秒','2 分鐘']]]){
   run(root,[snapshot(root,'recent')],locale);const rendered=rows(root,'recent');
   for(const label of labels){const row=rendered.find(r=>r.text===label);assert.ok(row,label);assert.equal(row.width,176);assert.equal(row.height,52);}
   fs.copyFileSync(path.join(root,'recent.rgb565'),path.join(out,'timer-recents-'+locale+'.rgb565'));
  }
  run(root,[snapshot(root,'before-start')], 'en-US');
  run(root,[point(rows(root,'before-start').find(r=>r.text==='Start')),{action:'wait',ms:100}], 'en-US');
  const saved=fs.readFileSync(file);assert.equal(saved.readUInt32LE(0),3);assert.deepEqual([0,1,2].map(i=>saved.readUInt32LE(32+i*4)),[90000,359999000,59000]);
 }finally{fs.rmSync(root,{recursive:true,force:true});}
});

test('actual Timer JS responds to pointer input, runs time, opens picker and persists its setting',{skip:!available},()=>{
 const root=sandbox('timer-js');try{
  run(root,[snapshot(root,'home')]);const home=rows(root,'home');assert.ok(home.some(x=>x.text==='05:00'));
  const buttons=home.filter(x=>x.height===52&&x.width===176);assert.equal(buttons.length,4);
  run(root,[point(buttons[0]),snapshot(root,'one')]);assert.ok(rows(root,'one').some(x=>x.text==='01:00'));
  run(root,[snapshot(root,'reopened')]);assert.ok(rows(root,'reopened').some(x=>x.text==='01:00'),JSON.stringify(rows(root,'reopened').filter(x=>x.text)));
  run(root,[point(buttons[3]),snapshot(root,'picker')]);assert.notDeepEqual(rows(root,'picker'),home);
  const start=home.find(x=>x.text==='Start');run(root,[point(start),snapshot(root,'running'),{action:'wait',ms:1200},snapshot(root,'later')]);
  assert.notDeepEqual(fs.readFileSync(path.join(root,'running.rgb565')),fs.readFileSync(path.join(root,'later.rgb565')));
  const out=path.join(kit,'build/interactive-evidence');fs.mkdirSync(out,{recursive:true});for(const n of ['home','picker','running','later'])fs.copyFileSync(path.join(root,n+'.rgb565'),path.join(out,'timer-'+n+'.rgb565'));
 }finally{fs.rmSync(root,{recursive:true,force:true});}
});
test('actual Notes JS accepts text through SDK completion and saves it across process restarts',{skip:!available},()=>{
 const root=sandbox('notes-js');try{
  run(root,[{action:'tap',x:736,y:416},{action:'tap',x:180,y:180},{action:'text',text:'Local preview\nWritten through the real application.'},snapshot(root,'edited')]);
  const edited=rows(root,'edited');assert.ok(edited.some(x=>x.text?.includes('Written through')));
  // Return invokes the app own save/discard dialog, then use the actual Save component.
  run(root,[{action:'tap',x:736,y:416},{action:'tap',x:180,y:180},{action:'text',text:'Local preview\nWritten through the real application.'},{action:'back'},snapshot(root,'confirm')]);
  const save=rows(root,'confirm').find(x=>x.text==='Save');assert.ok(save);
  run(root,[{action:'tap',x:736,y:416},{action:'tap',x:180,y:180},{action:'text',text:'Local preview\nWritten through the real application.'},{action:'back'},point(save),snapshot(root,'saved')]);
  run(root,[snapshot(root,'reopened')]);assert.ok(rows(root,'reopened').some(x=>x.text==='Local preview'),JSON.stringify(rows(root,'reopened').filter(x=>x.text)));
  const out=path.join(kit,'build/interactive-evidence');fs.mkdirSync(out,{recursive:true});for(const n of ['edited','confirm','saved','reopened'])fs.copyFileSync(path.join(root,n+'.rgb565'),path.join(out,'notes-'+n+'.rgb565'));
 }finally{fs.rmSync(root,{recursive:true,force:true});}
});

test('theme and layout overlays update the running application without moving its components',{skip:!available},()=>{
 const root=sandbox('timer-js');try{
  run(root,[snapshot(root,'light'),{action:'theme',value:'dark'},snapshot(root,'dark'),{action:'bounds',value:1},snapshot(root,'bounds')],'zh-HK');
  assert.deepEqual(rows(root,'light'),rows(root,'dark'));
  assert.deepEqual(rows(root,'dark'),rows(root,'bounds'));
  assert.notDeepEqual(fs.readFileSync(path.join(root,'light.rgb565')),fs.readFileSync(path.join(root,'dark.rgb565')));
  assert.notDeepEqual(fs.readFileSync(path.join(root,'dark.rgb565')),fs.readFileSync(path.join(root,'bounds.rgb565')));
  const out=path.join(kit,'build/interactive-evidence');fs.mkdirSync(out,{recursive:true});for(const n of ['light','dark','bounds'])fs.copyFileSync(path.join(root,n+'.rgb565'),path.join(out,'timer-'+n+'.rgb565'));
 }finally{fs.rmSync(root,{recursive:true,force:true});}
});

test('SDK 1.1 Toast follows an application through a router transition', {skip:!available}, ()=>{
 const root=sandbox('toast-js');
 try {
  const entry=JSON.parse(fs.readFileSync(path.join(root,'manifest.json'),'utf8')).entry;
  fs.writeFileSync(path.join(root,entry.script),`
    let pending, router;
    function show(name) {
      DeskTile.setText(DeskTile.byId("bar-title"),0,name);
      DeskTile.present(DeskTile.byId("page"));
    }
    function enter(){
      router=DeskTile.createRouter({
        one:{document:${JSON.stringify(entry.document)},onEnter(){show("One");}},
        two:{document:${JSON.stringify(entry.document)},onEnter(){show("Two");},
          onRequestComplete(ctx,id){if(id===pending)throw Error("Wrong page");}}
      },{initial:"one"});
    }
    function onEvent(kind,target){
      if(kind!==0)return;
      if(target===DeskTile.byId("plain")){
        const old=DeskTile.showToast("First",{icon:"open"});
        pending=DeskTile.showToast("Removed",{label:"Undo"});
        if(old<=0||pending<=0||pending===old)throw Error("Toast replacement failed");
      }
      else if(target===DeskTile.byId("leading"))router.navigate("two");
    }
    function onRequestComplete(id,status,payload){
      if(id===pending&&status===0&&DeskTile.platformResult(payload).action){
        pending=0;
        show("Undone");
      }
    }
    function update(){}
  `);
  const tap=(x,y)=>({action:'tap',x,y,ms:400});
  run(root,[snapshot(root,'base'),tap(140,200),snapshot(root,'one'),tap(140,264),snapshot(root,'two'),
    tap(740,450),snapshot(root,'acted')]);
  const data=id=>fs.readFileSync(path.join(root,id+'.rgb565'));
  const bar=id=>data(id).subarray(32*1600,104*1600);
  const bottom=id=>data(id).subarray(424*1600);
  assert.ok(!bar('one').equals(bar('two')),'new route visible');
  assert.ok(!bottom('base').equals(bottom('one'))&&bottom('one').equals(bottom('two')),'Toast survives');
  assert.ok(!bar('acted').equals(bar('two'))&&bottom('base').equals(bottom('acted')),'application received the action');
 } finally {fs.rmSync(root,{recursive:true,force:true});}
});

test('SDK 1.1 Toast resumes plain feedback after the menu, but retires actions', {skip:!available}, async()=>{
 const root=sandbox('toast-js');
 try {
  const tap=y=>({action:'tap',x:160,y,ms:420});
  const menu=ms=>({action:'tool',id:205,ms});
  const shot=name=>snapshot(root,name);
  run(root,[shot('base'),tap(200),shot('plain'),{action:'wait',ms:930},
   menu(3450),shot('covered'),menu(800),shot('resumed'),{action:'wait',ms:1900},shot('done'),
   tap(328),shot('action'),menu(550),menu(850),shot('dismissed')],'zh-CN');
  const bottom=id=>fs.readFileSync(path.join(root,id+'.rgb565')).subarray(424*1600);
  const same=(a,b)=>bottom(a).equals(bottom(b));
  assert.ok(!same('plain','base')&&!same('plain','covered'));
  assert.ok(same('plain','resumed'),'restored identical message');
  assert.ok(same('base','done'),'remaining time only');
  assert.ok(!same('action','base')&&same('dismissed','base'),'action dismissed');
 } finally {fs.rmSync(root,{recursive:true,force:true});}
});

test('SDK 1.1 Toast example accepts actions, replaces messages and paints package icons', {skip:!available}, async()=>{
 const root=sandbox('toast-js');
 try {
  const built=await core.build(root);
  assert.equal(built.sdk,'1.1');
  const tap=(x,y)=>({action:'tap',x,y,ms:345});
  run(root,[snapshot(root,'initial'),tap(160,200),snapshot(root,'text'),tap(160,264),snapshot(root,'leading'),
   tap(160,328),snapshot(root,'label'),tap(740,452),snapshot(root,'accepted'),
   tap(160,392),snapshot(root,'symbol'),tap(740,452),
   {action:'wheel',x:230,y:310,delta:-500,ms:320},snapshot(root,'end'),
   tap(160,255),snapshot(root,'both'),tap(160,316),snapshot(root,'custom'),
   tap(160,380),snapshot(root,'wrap'),tap(160,446),snapshot(root,'overflow'),
   {action:'wait',ms:5300},snapshot(root,'expired')],'zh-CN');
  const frame=id=>fs.readFileSync(path.join(root,id+'.rgb565'));
  const band=(id,y,h)=>frame(id).subarray(y*1600,(y+h)*1600);
  for(const id of ['text','leading','label','symbol','both','custom','wrap','overflow']){
   const base=['text','leading','label','symbol'].includes(id)?'initial':'end';
   assert.notDeepEqual(band(id,424,56),band(base,424,56),id);
   assert.deepEqual(band(id,32,72),band('initial',32,72),id);
  }
  assert.deepEqual(band('accepted',424,56),band('initial',424,56));
  // Only compare the overlay footprint. The scrollbar fades independently.
  const expired=frame('expired'), end=frame('end');
  for(let y=396;y<480;++y){
   const at=2*(800*y+320);
   assert.deepEqual(expired.subarray(at,at+912),end.subarray(at,at+912));
  }
  assert.notDeepEqual(band('accepted',104,64),band('expired',104,64));
  assert.notDeepEqual(band('wrap',396,28),band('end',396,28));
  assert.notDeepEqual(band('custom',424,56),band('both',424,56));
 } finally { fs.rmSync(root,{recursive:true,force:true}); }
});
