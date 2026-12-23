'use strict';
const vscode=require('vscode'),fs=require('node:fs'),path=require('node:path');
const core=require('./core');
const {DocumentationServer}=require('./docs-server');
const {t,configure,getLanguage}=require('./i18n');
function activate(context){
 configure(vscode.workspace.getConfiguration('desktile').get('language','auto'),vscode.env.language);
 const output=vscode.window.createOutputChannel('DeskTile DevKit'),diagnostics=vscode.languages.createDiagnosticCollection('desktile');
 const jobs=new Set(),docsChanges=new vscode.EventEmitter();
 const docs=new DocumentationServer({root:core.ROOT,log:s=>output.append(s),onChange:()=>docsChanges.fire()});
 context.subscriptions.push(output,diagnostics,docsChanges,docs,{dispose(){for(const c of jobs)c.abort();}});
 const options=()=>{const c=vscode.workspace.getConfiguration('desktile'),kind=vscode.window.activeColorTheme?.kind;return {sdk:c.get('sdkPath')||undefined,python:c.get('pythonPath'),compiler:c.get('compilerPath')||undefined,uiLanguage:getLanguage(),uiTheme:kind===1||kind===4?'light':'dark',log:s=>output.append(s)};};
 async function folder(){const folders=vscode.workspace.workspaceFolders||[];if(folders.length===1)return folders[0].uri.fsPath;const selected=await vscode.window.showWorkspaceFolderPick();if(!selected)throw new core.DevKitError('CANCELLED',t("No project selected."));return selected.uri.fsPath;}
 const register=(id,fn)=>context.subscriptions.push(vscode.commands.registerCommand('desktile.'+id,async(...args)=>{if(!vscode.workspace.isTrusted){vscode.window.showWarningMessage(t("Trust this workspace to use DeskTile build tools."));return;}try{return await fn(...args);}catch(e){if(core.isCancellation(e)){output.appendLine(t('Operation cancelled.'));return;}output.appendLine(e.stack||e.message);output.show(true);vscode.window.showErrorMessage(e.message);}}));
 async function withJob(title,action,signal){return vscode.window.withProgress({location:vscode.ProgressLocation.Notification,title,cancellable:true},async(_,token)=>{const c=new AbortController();jobs.add(c);const abort=()=>c.abort();const d=token.onCancellationRequested(abort);signal?.addEventListener('abort',abort,{once:true});if(signal?.aborted||token.isCancellationRequested)c.abort();try{return await action({...options(),signal:c.signal});}finally{d.dispose();signal?.removeEventListener('abort',abort);jobs.delete(c);}});}
 context.subscriptions.push(vscode.workspace.onDidChangeConfiguration(event=>{if(event.affectsConfiguration('desktile.language')){configure(vscode.workspace.getConfiguration('desktile').get('language','auto'),vscode.env.language);docsChanges.fire();}}));
 register('language',async value=>{const selected=['auto','zh-cn','en'].includes(value)?{value}:await vscode.window.showQuickPick([{label:t('Follow VS Code'),value:'auto'},{label:'简体中文',value:'zh-cn'},{label:'English',value:'en'}],{title:t('Interface language')});if(!selected)return;await vscode.workspace.getConfiguration('desktile').update('language',selected.value,vscode.ConfigurationTarget.Global);configure(selected.value,vscode.env.language);const reload=t('Reload Window');if(await vscode.window.showInformationMessage(t('Reload the window to apply the interface language to all open panels.'),reload)===reload)await vscode.commands.executeCommand('workbench.action.reloadWindow');});
 register('settings',()=>require('./settings-panel').open(vscode,context,options));
 register('sdk',async()=>{const p=await vscode.window.showOpenDialog({canSelectFolders:true,canSelectFiles:false,openLabel:t("Select DeskTile SDK")});if(!p)return;core.sdkRoot({sdk:p[0].fsPath});await vscode.workspace.getConfiguration('desktile').update('sdkPath',p[0].fsPath,vscode.ConfigurationTarget.Global);vscode.window.showInformationMessage(t("DeskTile SDK selected."));});
 register('doctor',async()=>require('./workflow-panel').open(vscode,context,'environment',options));
 register('create',()=>require('./create-panel').open(vscode,context,options));
 register('build',async()=>{const root=await folder();const build=async(panelOptions={})=>{try{const result=await withJob(t("Building DeskTile application"),o=>core.build(root,o),panelOptions.signal);output.appendLine(JSON.stringify(result,null,2));const choice=await vscode.window.showInformationMessage(t("Application package built."),t("Show Package"));if(choice)await vscode.commands.executeCommand('revealFileInOS',vscode.Uri.file(result.package));return result;}catch(e){if(!['COMPILER_MISSING','COMPILER_INVALID'].includes(e.code))throw e;output.appendLine(e.message);require('./workflow-panel').open(vscode,context,'environment',options,{message:e.message,retry:build});}};await build();});
 register('preview',async()=>{
  const root=await folder();
  const candidates=(vscode.workspace.workspaceFolders||[]).filter(entry=>
   entry.uri.fsPath!==root&&fs.existsSync(path.join(entry.uri.fsPath,'manifest.json')));
  let withProjects=[];
  if(candidates.length){
   const chosen=await vscode.window.showQuickPick(
    candidates.map(entry=>({label:entry.name,description:entry.uri.fsPath,root:entry.uri.fsPath})),
    {title:t("Additional DeskTile preview projects"),canPickMany:true}
   );
   if(!chosen)return;
   withProjects=chosen.map(entry=>entry.root);
  }
  await withJob(t("DeskTile local preview is running"),o=>core.interactivePreview(root,{...o,withProjects}));
 });
 register('screenshot',async()=>{const root=await folder();const active=vscode.window.activeTextEditor?.document;const page=active&&active.languageId==='html'?active.fileName:undefined;const result=await withJob(t("Rendering static markup"),o=>core.preview(root,{...o,page}));for(const file of [result.light,result.dark])await vscode.commands.executeCommand('vscode.open',vscode.Uri.file(file),vscode.ViewColumn.Beside);});
 async function choosePort(){const list=await require('./device').devices(options());if(!list.length)throw new core.DevKitError('PORT',t("No serial ports found."));const selected=await vscode.window.showQuickPick(list.map(p=>({label:p.port,description:p.description})),{title:t("DeskTile serial port")});return selected?.label;}
 register('monitor',async()=>{const port=await choosePort();if(!port)return;output.show();const root=await folder();await withJob(t('Monitoring {0} (cancel to release)',port),o=>require('./device').monitor({...o,port,logFile:path.join(root,'.desktile/serial.log')}));});
 register('run',async()=>{const port=await choosePort();if(!port)return;const root=await folder();output.show();await withJob(t("Sending application launch command"),o=>require('./device').launch(root,{...o,port}));vscode.window.showInformationMessage(t("Launch command sent. USB debug input must be enabled on the device."));});
 const choosePackage=()=>vscode.window.showOpenDialog({canSelectMany:false,filters:{[t("DeskTile applications")]:['dtapp']}});
 register('install',async()=>require('./workflow-panel').open(vscode,context,'install',options));
 register('profile',async()=>{const port=await choosePort();if(port)require('./device-panel').open(vscode,context,port,options);});
 register('check',async()=>require('./workflow-panel').open(vscode,context,'package',options));
 register('deploy',async()=>{const p=await choosePackage();if(!p)return;const sd=await vscode.window.showOpenDialog({canSelectFiles:false,canSelectFolders:true,openLabel:t("Select SD root")});if(!sd)return;let result;try{result=await core.deploy(p[0].fsPath,sd[0].fsPath);}catch(e){if(e.code!=='EXISTS')throw e;const answer=await vscode.window.showWarningMessage(t("Replace the existing application installer on this SD card?"),{modal:true},t("Replace"));if(!answer)return;result=await core.deploy(p[0].fsPath,sd[0].fsPath,{replace:true});}vscode.window.showInformationMessage(result.next);});
 register('docs',async()=>{
  if(!fs.existsSync(path.join(core.ROOT,'site/index.html')))throw new core.DevKitError('DOCS_MISSING',t("This installation has no documentation bundle."));
  const url=await docs.start();
  await vscode.env.openExternal(vscode.Uri.parse(url+(getLanguage()==='en'?'en/':'')));
 });
 register('docsStop',async()=>{if(await docs.stop())output.appendLine(t('Documentation server stopped.'));});
 register('assets',async()=>require('./asset-panel').open(vscode,context,await folder(),options));
 register('interfaceIcons',async()=>require('./interface-icon-panel').open(vscode,context,await folder(),options));
 register('updates',()=>require('./settings-panel').open(vscode,context,options,{tab:'updates',checkUpdates:true}));
 const items=[['$(add) Create application','create'],['$(symbol-color) Application icons and tiles','assets'],['$(file-media) Import resources','interfaceIcons'],['$(package) Build application','build'],['$(preview) Local interactive preview','preview'],['$(inspect) Inspect package','check'],['$(plug) Install on device','install'],['$(graph) Device performance','profile'],['$(device-desktop) Copy installer to SD','deploy'],['$(play) Launch installed application','run'],['$(terminal) Serial monitor','monitor'],['$(book) Documentation','docs'],['$(settings-gear) Settings','settings']];
 const tools={onDidChangeTreeData:docsChanges.event,getTreeItem:x=>x,getChildren:()=>items.flatMap(item=>item[1]==='docs'&&docs.running?[item,['$(debug-stop) Stop documentation server','docsStop']]:[item]).map(([label,id])=>{const item=new vscode.TreeItem(t(label.replace(/^\$\([^)]*\) /,'')));item.command={command:'desktile.'+id,title:item.label};item.iconPath=new vscode.ThemeIcon(label.match(/^\$\(([^)]*)\)/)[1]);return item;})};
 for(const view of ['desktile.project','desktile.explorer'])context.subscriptions.push(vscode.window.registerTreeDataProvider(view,tools));
 context.subscriptions.push(vscode.tasks.registerTaskProvider('desktile',{provideTasks:()=> (vscode.workspace.workspaceFolders||[]).filter(f=>fs.existsSync(path.join(f.uri.fsPath,'manifest.json'))).map(f=>{const o=options();const args=[path.join(core.ROOT,'bin/desktile.js'),'build',f.uri.fsPath];if(o.sdk)args.push('--sdk',o.sdk);if(o.python)args.push('--python',o.python);if(o.compiler)args.push('--compiler',o.compiler);return new vscode.Task({type:'desktile',project:f.uri.fsPath},f,t('Build'),'DeskTile DevKit',new vscode.ProcessExecution(process.execPath,args,{env:{ELECTRON_RUN_AS_NODE:'1'}}));}),resolveTask:()=>undefined}));
 function validate(document){if(path.basename(document.fileName)!=='manifest.json')return;const ds=[];try{const m=JSON.parse(document.getText());const issue=core.manifestIssue(m);if(issue)ds.push(new vscode.Diagnostic(new vscode.Range(0,0,0,1),t(issue),vscode.DiagnosticSeverity.Error));if(!['javascript','native-module'].includes(m.runtime))ds.push(new vscode.Diagnostic(new vscode.Range(0,0,0,1),t("Select javascript or native-module runtime."),vscode.DiagnosticSeverity.Error));}catch(e){ds.push(new vscode.Diagnostic(new vscode.Range(0,0,0,1),e.message,vscode.DiagnosticSeverity.Error));}diagnostics.set(document.uri,ds);}
 context.subscriptions.push(vscode.workspace.onDidOpenTextDocument(validate),vscode.workspace.onDidChangeTextDocument(e=>validate(e.document)),vscode.workspace.onDidCloseTextDocument(d=>diagnostics.delete(d.uri)));
 vscode.workspace.textDocuments.forEach(validate);
 require('./language-support').register(vscode,context,options);
}
module.exports={activate};
