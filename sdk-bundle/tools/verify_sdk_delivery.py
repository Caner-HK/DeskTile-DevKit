"""Verify this public development kit without a private firmware checkout."""
from pathlib import Path
import argparse, copy, hashlib, importlib.util, json, re, struct, subprocess, sys, tempfile
from urllib.parse import unquote

def check_package(path):
    data=path.read_bytes();header=struct.Struct('<8sHHHHIIII');entry=struct.Struct('<HBBIII32s')
    magic,version,flags,count,reserved,table_bytes,payload_bytes,signature_bytes,reserved2=header.unpack_from(data)
    assert magic==b'DTAPP001' and version==1 and count<=512 and reserved==reserved2==0
    assert flags==signature_bytes==0 and len(data)==header.size+table_bytes+payload_bytes
    cursor=header.size;payload=cursor+table_bytes;files={}
    for _ in range(count):
        n,encoding,spare,offset,stored,original,digest=entry.unpack_from(data,cursor);cursor+=entry.size
        name=data[cursor:cursor+n].decode('utf-8');cursor+=n
        assert encoding==spare==0 and stored==original and offset+stored<=payload_bytes
        assert name not in files
        content=data[payload+offset:payload+offset+stored];assert hashlib.sha256(content).digest()==digest
        files[name]=content
    assert cursor==payload
    manifest=json.loads(files['manifest.json']);assert manifest['runtime'] in ('javascript','native-module')
    for name in manifest['entry'].values():assert name in files
    for icon in manifest['icons'].values():
        if isinstance(icon,str):assert icon in files
    if 'notification' in manifest['icons']:
        icon=manifest['icons']['notification']
        assert icon['path'] in files and icon['mode'] in ('system','custom')
    if manifest['runtime']=='native-module':
        elf=files[manifest['entry']['module']]
        assert elf[:7]==b'\x7fELF\x01\x01\x01' and struct.unpack_from('<HH',elf,16)==(3,94)
        assert 52<=len(elf)<=512*1024
    print('Package verified:',path.name,manifest['id'],manifest['version'])
    return manifest

def main():
    sys.dont_write_bytecode=True
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--compiler',help='Also independently rebuild the Native examples')
    parser.add_argument('--root',type=Path,default=Path(__file__).resolve().parents[1])
    args=parser.parse_args()
    root=args.root.resolve();manifest=json.loads((root/'delivery-manifest.json').read_text(encoding='utf-8'))
    assert manifest['sdk'] in ('1.0','1.1')
    for item in manifest['files']:
        p=(root/item['path']).resolve();assert p.is_relative_to(root)
        assert p.stat().st_size==item['bytes'] and hashlib.sha256(p.read_bytes()).hexdigest()==item['sha256'],item['path']
    if manifest['sdk']=='1.1':
        contract=json.loads((root/'sdk/contract/desktile-api.json').read_text(encoding='utf-8'))
        assert contract['abi']=={'major':1,'minor':1} and 'control-center' in contract['events']
        assert 'link' in contract['components'] and contract['toast']['actions']==1
        examples=sorted((root/'examples').glob('*/manifest.json'))
        assert {'scaffold-js','scaffold-native','toast-js','timer-js','native-todo','notes-js'} <= {p.parent.name for p in examples}
        rebuilt=0
        with tempfile.TemporaryDirectory(prefix='desktile-sdk-independent-') as directory:
            temp=Path(directory)
            for p in examples:
                app=json.loads(p.read_text(encoding='utf-8'))
                native=app['runtime']=='native-module'
                if native and not args.compiler:continue
                output=temp/(p.parent.name+'.dtapp')
                command=[sys.executable,root/'tools'/('build_native_app.py' if native else 'build_dtapp.py'),p.parent,output,'--development']
                if native:command+=['--compiler',str(Path(args.compiler).resolve())]
                subprocess.run(command,cwd=temp,check=True)
                assert check_package(output)['id']==app['id']
                rebuilt+=1
        print('PASS: SDK 1.1',len(manifest['files']),'files verified,',rebuilt,'examples rebuilt')
        return
    examples=manifest['examples']+manifest['validation_examples'];assert len(manifest['examples'])==6 and len(manifest['validation_examples'])==3
    for name in examples:check_package(root/'packages'/f'{name}.dtapp')
    rebuilt=0
    with tempfile.TemporaryDirectory(prefix='desktile-sdk-independent-') as directory:
        temp=Path(directory)
        for name in examples:
            source=root/'examples'/name
            if not source.is_dir():source=root/'developer-validation'/name
            native=json.loads((source/'manifest.json').read_text(encoding='utf-8'))['runtime']=='native-module'
            if native and not args.compiler:continue
            output=temp/f'{name}.dtapp'
            command=[sys.executable,root/'tools'/('build_native_app.py' if native else 'build_dtapp.py'),source,output,'--development']
            if native:command+=['--compiler',str(Path(args.compiler).resolve())]
            subprocess.run(command,cwd=temp,check=True)
            assert output.read_bytes()==(root/'packages'/f'{name}.dtapp').read_bytes(),name+' deterministic independent rebuild'
            rebuilt+=1
    spec=importlib.util.spec_from_file_location('delivery_builder',root/'tools/build_dtapp.py');builder=importlib.util.module_from_spec(spec);spec.loader.exec_module(builder)
    base=json.loads((root/'examples/hello-js/manifest.json').read_text(encoding='utf-8'))
    for fields in ({'manifest_version':True},{'permissions':['private-storage']},{'name':'字'*22},{'sdk':{'minimum':'1.1','target':'1.0'}},{'entry':{'document':'src//index.html','script':'src/main.js'}}):
        invalid=copy.deepcopy(base);invalid.update(fields)
        try:builder.validate_manifest(root/'examples/hello-js',invalid)
        except SystemExit:pass
        else:raise AssertionError('Invalid manifest accepted: '+str(fields))
    contract=json.loads((root/'sdk/contract/desktile-api.json').read_text(encoding='utf-8'))
    properties=json.loads((root/'sdk/contract/property-ids.json').read_text(encoding='utf-8'))
    assert len(properties)==len(contract['properties'])==len({p['id'] for p in properties})
    enums=json.loads((root/'sdk/contract/enums.json').read_text(encoding='utf-8'));assert len(enums)>=22
    assert {name.removeprefix('DT_COMPONENT_').lower().replace('_','-') for name in enums['dt_component_kind']}==set(contract['components'])
    assert {'DT_PROPERTY_'+p['name']:p['id'] for p in properties}==enums['dt_property']
    assert {p['name'].lower().replace('_','-') for p in properties}=={p['id'] for p in contract['properties']}
    assert enums['dt_sdk_capability']['DT_CAPABILITY_NATIVE_MODULES']==32
    assert enums['dt_sdk_capability']['DT_CAPABILITY_ANIMATED_PROGRESS']==256
    assert enums['dt_sdk_capability']['DT_CAPABILITY_APPLICATION_ACTION_ICONS']==512
    assert enums['dt_progress_style']=={'DT_PROGRESS_DETERMINATE':0,'DT_PROGRESS_TRAVELLING_SQUARES':1,'DT_PROGRESS_PULSING_BARS':2}
    bindings=json.loads((root/'sdk/contract/javascript-bindings.json').read_text(encoding='utf-8'))
    declared=set(re.findall(r'function (\w+)\(', (root/'sdk/javascript/desktile.d.ts').read_text(encoding='utf-8')))
    assert {b['name'] for b in bindings}<=declared and len({b['name'] for b in bindings})==len(bindings)
    for p in (root/'resources/icons/dti').glob('*.dti'):
        raw=p.read_bytes();magic,w,h,kind=struct.unpack_from('<4sHHB',raw)
        assert magic==b'DTI1' and kind==3 and len(raw)==12+w*h,p.name
    catalog=json.loads((root/'components/catalog/catalog.json').read_text(encoding='utf-8'))
    catalog_names={p['name'] for p in catalog}
    assert len(catalog)==len(catalog_names) and catalog_names==set(contract['components']), 'Component catalog differs from public contract: '+str(catalog_names.symmetric_difference(contract['components']))
    for entry in catalog:
        for theme in ('light','dark'):assert (root/'components/catalog'/entry[theme]).read_bytes().startswith(b'\x89PNG\r\n\x1a\n')
    patterns=json.loads((root/'components/catalog/patterns.json').read_text(encoding='utf-8'));assert len(patterns)>=9
    for entry in patterns:
        for theme in ('light','dark'):assert (root/'components/catalog'/entry[theme]).read_bytes().startswith(b'\x89PNG\r\n\x1a\n')
    states=json.loads((root/'components/states/states.json').read_text(encoding='utf-8'))['states']
    expected_states={'button':{'normal','pressed','disabled','destructive'},'toggle':{'off','on','disabled'},'checkbox':{'unchecked','checked','indeterminate','disabled','pressed'},'slider':{'minimum','middle','maximum','disabled','pressed'},'list-row':{'normal','selected','pressed','disabled'},'text-field':{'empty','filled','long','disabled'},'progress':{'minimum','middle','maximum'},'choice-stepper':{'minimum','middle','maximum','disabled'},'date-time-picker':{'date-time','disabled'}}
    assert len(states)==sum(map(len,expected_states.values()))*3
    for component,variants in expected_states.items():
        for locale in ('zh-CN','zh-HK','en-US'):
            matching=[item for item in states if item['component']==component and item['locale']==locale]
            assert len(matching)==len(variants) and {item['state'] for item in matching}==variants
    for item in states:
        for theme in ('light','dark'):
            raw=(root/'components/states'/item[theme]).read_bytes();assert raw[:8]==b'\x89PNG\r\n\x1a\n' and raw[16:24]==b'\x00\x00\x03\x20\x00\x00\x01\xe0'
    animations=json.loads((root/'components/loading/render-identity.json').read_text(encoding='utf-8'))
    for item in animations['animations']:
        raw=(root/'components/loading'/(item['name']+'.gif')).read_bytes()
        assert raw.startswith(b'GIF89a') and hashlib.sha256(raw).hexdigest()==item['sha256']
    documentation=list((root/'docs').glob('*.md'))
    assert len(documentation)>=16
    for source in documentation:
        assert source.with_suffix('.html').is_file(),source.name+' missing HTML documentation'
    for p in root.rglob('*.html'):
        if 'examples' in p.parts or 'snippets' in p.parts:continue
        for target in re.findall(r'(?:href|src)="([^"#]+)"',p.read_text(encoding='utf-8')):
            if re.match(r'[a-z][a-z0-9+.-]*:',target):continue
            resolved=unquote(target.split('#')[0].split('?')[0])
            if resolved.startswith('/'):
                base=root/'docs/site' if (root/'docs/site') in p.parents else root
                destination=base/resolved.lstrip('/')
            else:destination=p.parent/resolved
            assert destination.exists(),str(p)+' -> '+target
    for p in root.rglob('*.md'):
        for target in re.findall(r'\]\(([^)]+)\)',p.read_text(encoding='utf-8')):
            if not re.match(r'[a-z][a-z0-9+.-]*:',target) and not target.startswith('#'):
                resolved=unquote(target.split('#')[0])
                if resolved.startswith('/') and (root/'documentation-site/source') in p.parents:
                    base=root/'documentation-site/source';destination=base/resolved.lstrip('/')
                    if resolved.startswith('/previews/'):destination=base/'.vuepress/public'/resolved.lstrip('/')
                    elif destination.suffix=='.html':destination=destination.with_suffix('.md')
                    elif destination.is_dir():destination=destination/'README.md'
                else:destination=p.parent/resolved
                assert destination.exists(),str(p)+' -> '+target
    assert (root/'docs/site/index.html').is_file() and (root/'documentation-site/package-lock.json').is_file()
    assert len(list((root/'components/scaffold').glob('*.png')))==72
    print('PASS:',len(manifest['files']),'file hashes;',rebuilt,'independent deterministic rebuilds;',len(documentation),'HTML documentation pages;',len(catalog),'production components;',len(patterns),'compound patterns;',len(states),'localized control states;',len(bindings),'JS bindings;',len(animations['animations']),'loading animations; VuePress, links, types, enums, properties and package contracts')

if __name__=='__main__':main()
