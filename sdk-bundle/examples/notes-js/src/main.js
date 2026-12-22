const TEXT=0,VISIBLE=4,ENABLED=5,PLACEHOLDER=56;
const handles={};
const launch=typeof DeskTile.launchInfo==='function'?DeskTile.launchInfo():null;
const exitIcon=launch?launch.exitIcon:13;
const lastText={},lastVisible={};
let localizedIndex='',dividerColor=-1;
function handle(id){return handles[id]||(handles[id]=DeskTile.byId(id));}
for(const id of ['new','back','save','body','delete','import','export','info-close','message-cancel','message-ok','error-close','discard','delete-cancel','delete-confirm'])handles[id]=DeskTile.byId(id);
const rows=Array.from({length:24},(_,i)=>DeskTile.byId('note-'+i));
let notes=[],selected=-1,pendingRequest=0,draft='',editing=false;
let storageHealthy=true,infoOpen=false,message='',messageTitle='',messageKind='',exitAfterEditor=false;
let fileKind='',exportText='',exportPath='',permissionRequest=0;
const language=DeskTile.createI18n('locales/catalog.json');
function fileText(key){return language.t(key);}
function localize(){
  const column=language.locale();if(localizedIndex===column)return;
  for(const id of ['app-title','empty-title','empty-body','about-title','about-body','about-storage','delete-title','delete-body','save-title','save-body','info-close','delete-cancel','delete-confirm','message-cancel','discard','message-ok','error-close']){
    const key={'app-title':'title','empty-title':'empty','empty-body':'emptyBody','about-title':'about','about-body':'aboutBody','about-storage':'aboutStorage','delete-title':'confirmDelete','delete-body':'deleteBody','save-title':'confirmSave','save-body':'unsaved','info-close':'close','delete-cancel':'cancel','delete-confirm':'delete','message-cancel':'cancel','discard':'discard','message-ok':'save','error-close':'close'}[id];text(id,fileText(key));
  }
  for(const pair of [['new','new'],['save','saveLabel'],['delete','deleteLabel'],['import','import'],['export','export'],['body','editLabel']]){const key='label:'+pair[0],value=fileText(pair[1]);if(lastText[key]!==value&&DeskTile.setText(handle(pair[0]),1,value)===0)lastText[key]=value;}
  const placeholder=fileText('placeholder');if(lastText.placeholder!==placeholder&&DeskTile.setText(handles.body,PLACEHOLDER,placeholder)===0)lastText.placeholder=placeholder;
  localizedIndex=column;
}
function fileMenu(){
  if(typeof DeskTile.registerMenu!=='function')return;
  const items=[];
  if(!editing&&page>0)items.push({action:103,label:fileText('previousPage'),type:0});
  if(!editing&&(page+1)*pageSize<notes.length)items.push({action:104,label:fileText('nextPage'),type:0});
  items.push({action:102,label:fileText('about'),icon:37,type:0});
  DeskTile.registerMenu(items);
}
function fileRequest(request,kind){
  if(!Number.isInteger(request)||request<=0){fileKind='';showMessage('failure',kind.startsWith('export')?'writeFailure':'readFailure');return false;}
  pendingRequest=request;fileKind=kind;render();return true;
}
function selectFile(kind){
  if(kind==='import')fileRequest(DeskTile.files.pick({mode:'open',extensions:['txt','md'],maximum_bytes:limit}),'importPick');
  else{
    const title=(exportText.slice(0,256).split('\n')[0]||'note').trim().replace(/[\\/:*?"<>|\u0000-\u001f]/g,'_').replace(/[ .]+$/,'');
    const name=Array.from(title||'note').slice(0,48).join('')+'.txt';
    fileRequest(DeskTile.files.pick({mode:'save',directory:'',name,extensions:['txt']}),'exportPick');
  }
}
function beginFile(kind){
  if(pendingRequest||permissionRequest||!storageHealthy)return;
  if(!DeskTile.features||!DeskTile.features.filePicker){showMessage('failure','upgrade');return;}
  if(kind==='export'){if(!editing||!draft.trim())return;exportText=draft;}
  const permission=kind==='import'?2:3,state=DeskTile.permission(permission);
  fileKind=kind;
  if(state===1)selectFile(kind);
  else if(state===0){const id=DeskTile.requestPermission(permission,fileText(kind==='import'?'readReason':'writeReason'));if(id>0){permissionRequest=id;render();}else{fileKind='';exportText='';showMessage('failure',kind==='import'?'readFailure':'writeFailure');}}
  else{fileKind='';exportText='';showMessage('denied','deniedBody');}
}
function onPermissionResult(request,permission,state){
  if(request!==permissionRequest)return;permissionRequest=0;const kind=fileKind;fileKind='';
  if(state===1)selectFile(kind);else{exportText='';showMessage('denied','deniedBody');}
}
function text(id,value){if(lastText[id]!==value&&DeskTile.setText(handle(id),TEXT,value)===0)lastText[id]=value;}
function visible(id,value){if(lastVisible[id]!==value&&DeskTile.setBoolean(handle(id),VISIBLE,value)===0)lastVisible[id]=value;}
function encode(value){
  if(typeof DeskTile.utf8Encode==='function')return DeskTile.utf8Encode(value).buffer;
  const bytes=new Uint8Array(value.length*3);let i=0;
  for(const c of value){
    const cp=c.codePointAt(0);
    if(cp<128)bytes[i++]=cp;
    else{
      if(cp<2048)bytes[i++]=192|(cp>>6);
      else{
        if(cp<65536)bytes[i++]=224|(cp>>12);
        else{bytes[i++]=240|(cp>>18);bytes[i++]=128|((cp>>12)&63);}
        bytes[i++]=128|((cp>>6)&63);
      }
      bytes[i++]=128|(cp&63);
    }
  }
  return bytes.buffer.slice(0,i);
}
function decode(buffer){if(typeof DeskTile._decodeUtf8==='function')return DeskTile._decodeUtf8(buffer);const bytes=new Uint8Array(buffer);let value='';for(let i=0;i<bytes.length;){const first=bytes[i++];let cp=first,count=0,minimum=0;if(first>=240&&first<=244){cp&=7;count=3;minimum=65536;}else if(first>=224&&first<240){cp&=15;count=2;minimum=2048;}else if(first>=194&&first<224){cp&=31;count=1;minimum=128;}else if(first>=128)throw Error('Invalid text');while(count--){if(i>=bytes.length||(bytes[i]&192)!==128)throw Error('Invalid text');cp=(cp<<6)|(bytes[i++]&63);}if(cp<minimum||cp>1114111||(cp>=55296&&cp<=57343))throw Error('Invalid text');value+=String.fromCodePoint(cp);}return value;}
function dirty(){return editing&&draft!==original;}
function showMessage(title,body,kind='error'){messageTitle=title;message=body;messageKind=kind;render();}
const limit=8192,capacity=128,pageSize=rows.length;
let original='',page=0;
function readKey(key){
  if(typeof DeskTile.storageReadResult!=='function'){
    const data=DeskTile.storageRead(key);
    return data===null?{result:-8}:{result:0,data};
  }
  return DeskTile.storageReadResult(key);
}
function readBody(id){
  const data=readKey('body-'+id);
  if(data.result!==0||!data.data||data.data.byteLength>limit)throw Error();
  const value=decode(data.data);if(typeof value!=='string'||value.includes('\0'))throw Error();
  return value;
}
function writeBody(id,value,bytes=encode(value)){
  if(bytes.byteLength>limit||DeskTile.storageWrite('body-'+id,bytes)!==0||readBody(id)!==value)throw Error();
  const sample=Array.from(value.slice(0,240).replace(/[\uD800-\uDBFF]$/,'').replace(/[\x00-\x09\x0b-\x1f]/g,' ')).join('');
  const parts=sample.split('\n'),line=Array.from(parts[0]);
  const tail=Array.from((parts.length>1?parts.slice(1).join(' '):line.slice(21).join('')).replace(/\s+/g,' '));
  return {id,title:line.slice(0,21).join('')+(line.length>21?'…':''),preview:tail.slice(0,35).join('')+(tail.length>35?'…':'')};
}
function commit(next){
  const json=JSON.stringify({version:2,notes:next});
  if(DeskTile.storageWrite('notes-v2',encode(json))!==0)throw Error();
  const check=readKey('notes-v2');
  if(check.result!==0||decode(check.data)!==json){storageHealthy=false;throw Error();}
  notes=next;
  page=Math.min(page,Math.max(0,Math.ceil(notes.length/pageSize)-1));
}
function persist(next){
  const previous=notes[selected];
  try{commit(next);}catch(_){showMessage('saveFailure','keepEditor');return false;}
  if(previous&&typeof DeskTile.storageRemove==='function')DeskTile.storageRemove('body-'+previous.id);
  return true;
}
function render(){
  if(dividerColor<0){const colors=DeskTile.colorScheme();if(colors){dividerColor=colors.border;DeskTile.setColor(handle('action-divider'),11,dividerColor);}}
  localize();if(message){text('message-title',fileText(messageTitle));text('message-body',messageKind==='export'?message:fileText(message));}
  fileMenu();text('info-files',fileText('hint'));
  DeskTile.setNumber(handle('navigation-icon'),3,editing?11:exitIcon);
  DeskTile.setText(handles.back,1,fileText(editing||exitIcon!==13?'back':'home'));
  visible('home',!editing);visible('detail',editing);visible('empty',!notes.length);visible('notes-scroll',!!notes.length);visible('new-overlay',!editing);visible('editor-actions',editing);visible('import',!editing);visible('save',editing);visible('delete',editing&&selected>=0);
  DeskTile.setBoolean(handles.new,ENABLED,storageHealthy&&notes.length<capacity&&!pendingRequest);
  DeskTile.setBoolean(handles.save,ENABLED,storageHealthy&&dirty()&&!pendingRequest);
  DeskTile.setBoolean(handles.delete,ENABLED,storageHealthy&&!pendingRequest);
  for(let i=0;i<pageSize;i++){
    const note=notes[page*pageSize+i];visible('note-'+i,!!note);
    if(note){text('title-'+i,note.title||fileText('title'));text('preview-'+i,note.preview);}
  }
  const keyboardPending=!!pendingRequest&&!fileKind;
  visible('appbar',!keyboardPending);
  if(editing&&typeof DeskTile.documentEditor==='function'){if(!keyboardPending)text('body',draft);const layout=DeskTile.documentLayout(draft,752,true);DeskTile.setNumber(handles.body,16,keyboardPending?148:Math.max(376,48+layout.height));const edges=new Int16Array(keyboardPending?[0,24,8,24]:[24,24,24,24]);DeskTile.setBytes(handles.body,21,edges.buffer);}
  visible('info-dialog',infoOpen);visible('delete-dialog',!!message&&messageKind==='delete');visible('save-confirm-dialog',!!message&&messageKind==='leave');visible('message-dialog',!!message&&messageKind!=='delete'&&messageKind!=='leave');
}
function enter(){
  try{
    const index=readKey('notes-v2');
    if(index.result===0){
      const data=JSON.parse(decode(index.data)),ids=new Set();
      if(data.version!==2||!Array.isArray(data.notes)||data.notes.length>capacity)throw Error();
      for(const n of data.notes){
        if(!Number.isInteger(n.id)||n.id<1||n.id>capacity+1||ids.has(n.id)||typeof n.title!=='string'||typeof n.preview!=='string')throw Error();
        ids.add(n.id);
      }
      notes=data.notes;
    }else if(index.result===-8){
      const legacy=readKey('notes-v1');
      if(legacy.result===0){
        const data=JSON.parse(decode(legacy.data));
        if(data.version!==1||!Array.isArray(data.notes)||data.notes.length>24||data.notes.some(n=>typeof n!=='string'||n.includes('\0')||encode(n).byteLength>512))throw Error();
        // The legacy key stays intact. Publish the index only after every body round-trips.
        commit(data.notes.map((value,i)=>writeBody(i+1,value)));
      }else if(legacy.result!==-8||typeof DeskTile.storageReadResult!=='function')throw Error();
    }else throw Error();
  }catch(_){storageHealthy=false;showMessage('readError','readLater');return;}
  render();
}
function open(index,initial=''){
  if(typeof DeskTile.documentEditor!=='function'){showMessage('editUnavailable','upgrade');return;}
  try{original=index>=0?readBody(notes[index].id):'';}catch(_){showMessage('readError','readLater');return;}
  selected=index;draft=index>=0?original:initial;editing=true;render();
}
function save(){
  if(!storageHealthy||!editing)return false;
  if(!draft.trim()){showMessage('blank','writeFirst');return false;}
  const encoded=encode(draft);
  if(encoded.byteLength>limit){showMessage('tooLong','overLimit');return false;}
  const next=notes.slice(),at=selected<0?next.length:selected;
  if(at>=capacity)return false;
  let id=1;while(next.some(n=>n.id===id))++id;
  try{next[at]=writeBody(id,draft,encoded);}catch(_){showMessage('saveFailure','keepEditor');return false;}
  if(!persist(next))return false;
  selected=at;page=Math.floor(at/pageSize);original=draft;render();return true;
}
function closeEditor(){original='';text('body','');editing=false;selected=-1;draft='';message='';messageKind='';render();if(exitAfterEditor){exitAfterEditor=false;DeskTile.exit();}}
function onExit(){if(pendingRequest||permissionRequest)return;if(dirty()){exitAfterEditor=true;infoOpen=false;showMessage('confirmSave','unsaved','leave');}else DeskTile.exit();}
function onEvent(event,target){
  if(event===9){if(!editing&&!message&&!pendingRequest&&!permissionRequest&&((target===103&&page>0)||(target===104&&(page+1)*pageSize<notes.length))){page+=target===103?-1:1;render();return;}if(target===102&&!pendingRequest&&!permissionRequest&&!message){infoOpen=true;render();}return;}
  if(event===2&&target===handles.body){const editor=DeskTile.documentEditor(handles.body);if(editor){draft=editor.text;lastText.body=draft;}return;}
  if(event!==0||pendingRequest||permissionRequest)return;
  if(message){if(target===(messageKind==='delete'?handles['delete-cancel']:messageKind==='leave'?handles['message-cancel']:handles['error-close'])||target===handles.back){message='';messageKind='';exitAfterEditor=false;render();}else if(target===handles.discard&&messageKind==='leave')closeEditor();else if(target===(messageKind==='delete'?handles['delete-confirm']:handles['message-ok'])){const kind=messageKind;message='';messageKind='';if(kind==='delete'){if(persist(notes.filter((_,i)=>i!==selected)))closeEditor();}else if(kind==='leave'){if(save())closeEditor();}render();}return;}
  if(target===handles['info-close']||(infoOpen&&target===handles.back)){infoOpen=false;render();return;}if(infoOpen)return;
  if(target===handles.import&&storageHealthy&&!editing&&notes.length<capacity){beginFile('import');return;}
  if(target===handles.export&&editing){beginFile('export');return;}
  if(target===handles.new&&storageHealthy&&notes.length<capacity)open(-1);
  else if(target===handles.body&&editing&&storageHealthy){const editor=DeskTile.documentEditor(handles.body);pendingRequest=DeskTile.keyboard(JSON.stringify({title:fileText('title'),presentation:'embedded_document',editor_target:handles.body,initial:draft,cursor_byte:editor.cursor,placeholder:fileText('placeholder'),input_type:'multiline',maximum_length:limit}));if(!Number.isInteger(pendingRequest)||pendingRequest<=0){pendingRequest=0;showMessage('editUnavailable','retry');}render();}
  else if(target===handles.save){save();render();}
  else if(target===handles.back){if(!editing)DeskTile.exit();else if(dirty())showMessage('confirmSave','unsaved','leave');else closeEditor();}
  else if(target===handles.delete&&selected>=0)showMessage('confirmDelete','deleteBody','delete');
  else{const row=rows.indexOf(target);if(row>=0&&page*pageSize+row<notes.length)open(page*pageSize+row);}
}
function onRequestComplete(request,result,payload){
  if(!pendingRequest||request!==pendingRequest)return;pendingRequest=0;
  const kind=fileKind;fileKind='';
  if(result===-5){if(kind){exportText='';exportPath='';}render();return;}
  if(kind){completeFile(kind,result,payload);return;}
  if(result!==0){showMessage('editIncomplete','keepOriginal');return;}
  try{if(payload.byteLength>limit)throw Error('Too long');const value=decode(payload);if(typeof value!=='string')throw Error('Too long');draft=value;render();}catch(_){showMessage('textReadError','keepOriginal');}
}
function completeFile(kind,result,payload){
  if(result!==0){exportText='';exportPath='';showMessage('failure',kind.startsWith('export')?'writeFailure':'readFailure');return;}
  try{
    const value=DeskTile.platformResult(payload);
    if(kind==='importPick'||kind==='exportPick'){
      if(value.schema!==1||value.provider!=='hk.caner.desktile.files'||value.mode!==(kind==='importPick'?'open':'save')||typeof value.path!=='string'||!value.path||value.path.length>1000)throw Error('Invalid selection');
      if(kind==='importPick')fileRequest(DeskTile.files.read(value.path,{scope:'user',maximum_bytes:limit}),'importRead');
      else{exportPath=value.path;fileRequest(DeskTile.files.writeText(exportPath,exportText,{scope:'user',create_only:true}),'exportWrite');}
    }else if(kind==='importRead'){
      if(value.eof!==true||notes.length>=capacity)throw Error('Incomplete text');
      const bytes=DeskTile.files.bytes(value);if(bytes.byteLength>limit)throw Error('Too long');
      const content=decode(bytes.buffer);if(!content.trim()||content.includes('\0'))throw Error('Invalid text');
      open(-1,content);
    }else if(kind==='exportWrite'){
      if(value.bytes!==String(encode(exportText).byteLength))throw Error('Invalid write result');
      showMessage('complete',exportPath,'export');exportText='';exportPath='';
    }
  }catch(_){exportText='';exportPath='';showMessage(kind==='importRead'?'invalid':'failure',kind==='importRead'?'invalidBody':kind.startsWith('export')?'writeFailure':'readFailure');}
}
function themeChanged(){dividerColor=-1;render();}
function onLanguageChanged(){render();}
