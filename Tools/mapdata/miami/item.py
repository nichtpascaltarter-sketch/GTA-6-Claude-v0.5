import sys,json,subprocess,re,html,time
for i in sys.argv[1:]:
    r=subprocess.run(['curl','-sS','-m','60',f'https://www.arcgis.com/sharing/rest/content/items/{i}?f=json'],capture_output=True)
    d=json.loads(r.stdout)
    cl=lambda s: re.sub(r'\s+',' ',html.unescape(re.sub(r'<[^>]+>',' ',s or ''))).strip()
    print('ITEM',i,'|',d.get('title'),'|',d.get('type'),'| owner',d.get('owner'),'| org',d.get('orgId'),'| access',d.get('access'))
    print('  created',time.strftime('%Y-%m-%d',time.gmtime(d.get('created',0)/1000)),'modified',time.strftime('%Y-%m-%d',time.gmtime(d.get('modified',0)/1000)))
    print('  url',d.get('url'))
    print('  accessInformation:',cl(d.get('accessInformation')))
    print('  licenseInfo:',cl(d.get('licenseInfo'))[:3000])
    print('  description:',cl(d.get('description'))[:1500])
    print('  tags:',d.get('tags'))
