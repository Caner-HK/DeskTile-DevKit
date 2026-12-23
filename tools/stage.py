"""Stage SDK 1.1 source dependencies into the DevKit distribution."""
from pathlib import Path
import hashlib,json,shutil,re,struct,subprocess,sys,zipfile
from PIL import Image
ROOT=Path(__file__).resolve().parents[1]
REPO=ROOT.parent/'DeskTile_System'
DEST=ROOT/'sdk-bundle'

def copy(source,target):
    target.parent.mkdir(parents=True,exist_ok=True)
    if source.is_dir():shutil.copytree(source,target,dirs_exist_ok=True,ignore=shutil.ignore_patterns('__pycache__','*.pyc'))
    else:shutil.copyfile(source,target)

def stage_toast():
    target=DEST/'examples/toast-js'
    source=REPO/'samples/toast-js'
    for entry in ['src','assets','locales','manifest.json','desktile.json']:
        copy(source/entry,target/entry)
    copy(ROOT/'LICENSE',target/'LICENSE')
    copy(ROOT/'NOTICE',target/'NOTICE')
    copy(REPO/'assets/ui-icons/LICENSE',target/'licenses/icons-MIT.txt')
    copy(REPO/'assets/ui-icons/LICENSE-MATERIAL-SYMBOLS',target/'licenses/icons-Apache-2.0.txt')
    copy(REPO/'assets/ui-icons/MATERIAL-SYMBOLS.md',target/'licenses/MATERIAL-SYMBOLS.md')
    downloads=ROOT/'docs/.vuepress/public/downloads'
    downloads.mkdir(parents=True,exist_ok=True)
    with zipfile.ZipFile(downloads/'toast-js.zip','w',zipfile.ZIP_DEFLATED) as archive:
        for path in sorted(target.rglob('*')):
            if path.is_file():
                info=zipfile.ZipInfo('toast-js/'+path.relative_to(target).as_posix())
                archive.writestr(info,path.read_bytes(),compress_type=zipfile.ZIP_DEFLATED)

def stage_samples():
    downloads=ROOT/'docs/.vuepress/public/downloads'
    for runtime,template in [('js','scaffold-js'),('native','scaffold-native')]:
        name=f'samples-{runtime}'
        target=DEST/'examples'/name
        scaffold=DEST/'examples'/template
        for entry in ('assets','LICENSE','NOTICE'):
            copy(scaffold/entry,target/entry)
        if runtime=='js':
            copy(scaffold/'ui',target/'ui')
        copy(ROOT/'examples'/name,target)
        path=target/'manifest.json'
        manifest=json.loads((scaffold/'manifest.json').read_text(encoding='utf-8'))
        localized={'en':'DeskTile Samples','zh-CN':'DeskTile 示例','zh-HK':'DeskTile 範例'}
        if runtime=='native':
            localized={key:value+' (Native)' for key,value in localized.items()}
        manifest.update(id=f'com.example.desktile.samples{runtime}',name=localized,
                        permissions=['notifications','control-center'],
                        sdk={'minimum':'1.1','target':'1.1'})
        manifest['control_center']=[
            {'id':'count','name':{'en':'Count once','zh-CN':'计数一次','zh-HK':'計數一次'}},
            {'id':'show','name':{'en':'Open counter','zh-CN':'打开计数器','zh-HK':'開啟計數器'}}]
        path.write_text(json.dumps(manifest,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
        if runtime=='js':
            markup=(scaffold/'src/index.html').read_text(encoding='utf-8')
            (target/'src/index.html').write_text(markup.replace('阅读手册','DeskTile Samples'),encoding='utf-8')
        (target/'README.md').write_text(
            '# DeskTile Samples\n\nRun `desktile preview .` to try the counter, reminders and system actions. '
            'Run `desktile build .` to create the application package. Native preview requires MSVC, '
            'and Native device builds use the ESP32-S3 compiler.\n\n'
            'See the DeskTile Samples guide in the offline development documentation for multi-project preview.\n',
            encoding='utf-8')
        (target/'desktile.json').write_text(json.dumps({
            'sdk':manifest['sdk']['target'],'target':'portable' if runtime=='js' else 'esp32s3'
        })+'\n',encoding='utf-8')
        with zipfile.ZipFile(downloads/(name+'.zip'),'w',zipfile.ZIP_DEFLATED) as archive:
            for file in sorted(target.rglob('*')):
                if file.is_file():
                    info=zipfile.ZipInfo(name+'/'+file.relative_to(target).as_posix())
                    archive.writestr(info,file.read_bytes(),compress_type=zipfile.ZIP_DEFLATED)

def stage_version():
    config=json.loads((ROOT/'package.json').read_text(encoding='utf-8'))
    version=config['desktileSdk']['default']
    contract=DEST/'sdk/contract'
    abi=json.loads((contract/'desktile-api.json').read_text(encoding='utf-8'))['abi']
    supported=json.loads((contract/'manifest.schema.json').read_text(encoding='utf-8'))['properties']['sdk']['properties']['target']['enum']
    if version!=f"{abi['major']}.{abi['minor']}" or supported!=config['desktileSdk']['supported']:
        raise SystemExit('DevKit version settings and SDK contracts differ')
    for name in ('scaffold-js','scaffold-native'):
        path=DEST/'examples'/name/'manifest.json'
        data=json.loads(path.read_text(encoding='utf-8'))
        data['sdk']={'minimum':version,'target':version}
        path.write_text(json.dumps(data,ensure_ascii=False,separators=(',',':'))+'\n',encoding='utf-8')
    manifest={'product':'DeskTile SDK','sdk':version,'devkit':config['version'],'toolRevision':config['desktileSdk']['toolRevision'],'files':[]}
    for p in sorted(DEST.rglob('*')):
        if p.is_file() and p.name!='delivery-manifest.json' and '__pycache__' not in p.parts and p.suffix!='.pyc':
            manifest['files'].append({'path':p.relative_to(DEST).as_posix(),'bytes':p.stat().st_size,'sha256':hashlib.sha256(p.read_bytes()).hexdigest()})
    (DEST/'delivery-manifest.json').write_text(json.dumps(manifest,ensure_ascii=False,indent=2),encoding='utf-8')
    print('SDK',version,'staged:',len(manifest['files']),'files')

def main():
    if DEST.resolve().parent!=ROOT.resolve() or DEST.name!='sdk-bundle':raise SystemExit('Invalid staging directory')
    if DEST.exists():shutil.rmtree(DEST)
    copy(REPO/'tools/sdk-scaffold',DEST/'examples/scaffold-js')
    copy(REPO/'samples/native-scaffold',DEST/'examples/scaffold-native')
    copy(REPO/'sdk',DEST/'sdk')
    copy(ROOT/'LICENSE',DEST/'LICENSE')
    copy(ROOT/'NOTICE',DEST/'NOTICE')
    copy(ROOT/'tools/icon_asset.py',DEST/'tools/icon_asset.py')
    copy(ROOT/'tools/tile_artwork.py',DEST/'tools/tile_artwork.py')
    copy(ROOT/'tools/image_asset.py',DEST/'tools/image_asset.py')
    for name in ['build_dtapp.py','build_native_app.py','locale_catalog.py','tile_icon_resources.py','notification_icon.py','build_dti.py','verify_sdk_delivery.py']:
        copy(REPO/'tools'/name,DEST/'tools'/name)
    for p in (REPO/'sdk/javascript').glob('*.js'):
        copy(p,DEST/'examples/scaffold-js/ui'/p.name)
    copy(REPO/'assets/ui-icons/source',DEST/'resources/icons/source')
    copy(REPO/'assets/ui-icons/LICENSE',DEST/'resources/icons/LICENSE')
    copy(REPO/'assets/ui-icons/LICENSE-MATERIAL-SYMBOLS',DEST/'resources/icons/LICENSE-MATERIAL-SYMBOLS')
    copy(REPO/'assets/ui-icons/MATERIAL-SYMBOLS.md',DEST/'resources/icons/MATERIAL-SYMBOLS.md')
    icons=(REPO/'src/graphics/UiIcons.h').read_text(encoding='utf-8')
    names=[v.strip() for v in re.search(r'enum class Id : uint8_t \{ (.*?) \};',icons).group(1).split(',')]
    side=int(re.search(r'kSize = (\d+)',icons).group(1))
    dti=DEST/'resources/icons/dti';dti.mkdir(parents=True,exist_ok=True)
    for name in names:
        image=Image.open(REPO/'assets/ui-icons/generated-sharp'/f'{name.lower()}-{side}.png').convert('RGBA')
        (dti/(name+'.dti')).write_bytes(struct.pack('<4sHHB3x',b'DTI1',side,side,3)+image.getchannel('A').tobytes())
    (DEST/'resources/icons/catalog.json').write_text(json.dumps([{'id':i,'name':n} for i,n in enumerate(names)],indent=2))
    for name in ('scaffold-js','scaffold-native'):
        copy(ROOT/'LICENSE',DEST/'examples'/name/'LICENSE')
        copy(ROOT/'NOTICE',DEST/'examples'/name/'NOTICE')
        assets=DEST/'examples'/name/'assets';assets.mkdir(exist_ok=True)
        for icon in ('application','tile'):copy(dti/'DeskTile.dti',assets/(icon+'.dti'))
    # Publish the actual application sources and their complete package resources.
    sys.path.insert(0,str(REPO/'tools'))
    from build_sample_apps import stage_sample
    downloads=ROOT/'docs/.vuepress/public/downloads';downloads.mkdir(parents=True,exist_ok=True)
    for name,icon in [('notes-js','notes'),('timer-js','timer'),('native-todo','taskcomplete')]:
        target=DEST/'examples'/name
        stage_sample(REPO/'samples'/name,target,icon)
        copy(REPO/'assets/ui-icons/LICENSE',target/'licenses/icons-MIT.txt')
        copy(REPO/'assets/ui-icons/LICENSE-MATERIAL-SYMBOLS',target/'licenses/icons-Apache-2.0.txt')
        copy(REPO/'assets/ui-icons/MATERIAL-SYMBOLS.md',target/'licenses/MATERIAL-SYMBOLS.md')
        (target/'NOTICE').write_text('DeskTile '+name+' example\nCopyright 2026 Caner\n\nApplication source is licensed under Apache-2.0.\nIcon resources retain their original licenses; see licenses/.\n',encoding='utf-8')
        kind='native' if name=='native-todo' else 'javascript'
        sdk_version=json.loads((target/'manifest.json').read_text(encoding='utf-8'))['sdk']['target']
        (target/'desktile.json').write_text(json.dumps({'sdk':sdk_version,'target':'esp32s3' if kind=='native' else 'portable'}),encoding='utf-8')
        guide={'notes-js':'notes','timer-js':'timer','native-todo':'todo'}[name]
        command='desktile build .'+(' --compiler "PATH/TO/xtensa-esp32s3-elf-g++.exe"' if kind=='native' else '')
        (target/'README.md').write_text(f'# {name}\n\nDeskTile SDK {sdk_version} / {kind}\n\n```sh\n{command}\n```\n\nThe package is written to dist/. Copy it to the SD user Packages directory and install it on the device.\n\nThis is the original application package ID. Change manifest.json id before installing your own derivative alongside the original application.\n\nRun `desktile docs` and open Examples / {guide}.\n\nLicense: Apache-2.0. Icon notices: licenses/.\n',encoding='utf-8')
        with zipfile.ZipFile(downloads/(name+'.zip'),'w',zipfile.ZIP_DEFLATED) as archive:
            for p in sorted(target.rglob('*')):
                if p.is_file():archive.write(p,name+'/'+p.relative_to(target).as_posix())
    # Preserve the system mark's vector geometry; only theme foreground differs.
    public=ROOT/'docs/.vuepress/public';public.mkdir(parents=True,exist_ok=True)
    mark=(REPO/'assets/ui-icons/source/desktile.svg').read_text(encoding='utf-8')
    theme_styles=ROOT/'docs/node_modules/@vuepress/theme-default/dist/client/styles'
    for source,destination in [('vars.scss','logo.svg'),('vars-dark.scss','logo-dark.svg')]:
        theme=(theme_styles/source).read_text(encoding='utf-8')
        title_color=re.search(r'--vp-c-text:\s*([^;]+);',theme)
        if not title_color:raise SystemExit('Documentation title colour is missing: '+source)
        (public/destination).write_text(mark.replace('<svg ',f'<svg fill="{title_color.group(1)}" ',1),encoding='utf-8')
    (ROOT/'assets').mkdir(exist_ok=True)
    import cairosvg
    cairosvg.svg2png(bytestring=mark.replace('<svg ','<svg fill="#ff9900" ',1).encode(),output_width=128,output_height=128,write_to=str(ROOT/'assets/logo.png'))
    copy(ROOT/'assets/logo.png',public/'favicon.png')
    stage_toast()
    stage_samples()
    stage_version()

if __name__=='__main__':main()
