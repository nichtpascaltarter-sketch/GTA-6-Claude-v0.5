import json,subprocess,sys,time,os,re
UA='map-data-check/1.0 (generic script)'; out='<map data>/miami/work/img/commons'
w=int(sys.argv[1]); titles=sys.argv[2:]
for i in range(0,len(titles),20):
    T='|'.join('File:'+t for t in titles[i:i+20])
    r=subprocess.run(['curl','-sS','-m','60','-A',UA,'-G','https://commons.wikimedia.org/w/api.php','--data-urlencode','action=query','--data-urlencode','titles='+T,'--data-urlencode','prop=imageinfo','--data-urlencode','iiprop=url|extmetadata|user','--data-urlencode',f'iiurlwidth={w}','--data-urlencode','iiextmetadatafilter=LicenseShortName|LicenseUrl|Artist|DateTimeOriginal|ImageDescription','--data-urlencode','format=json'],capture_output=True)
    d=json.loads(r.stdout)
    for p in d['query']['pages'].values():
        if 'imageinfo' not in p: print('missing',p['title']); continue
        ii=p['imageinfo'][0]; m=ii['extmetadata']; n=re.sub(r'[^A-Za-z0-9]+','_',p['title'][5:])[:70]+'.jpg'
        q=subprocess.run(['curl','-sS','-m','90','--max-filesize','20000000','-A',UA,'-o',f'{out}/{n}','-w','%{http_code} %{size_download}',ii['thumburl']],capture_output=True,text=True)
        strip=lambda s: re.sub(r'<[^>]+>','',s or '').strip()[:300]
        print(n,q.stdout,'|',m.get('LicenseShortName',{}).get('value'),'|',strip(m.get('DateTimeOriginal',{}).get('value')),'|',strip(m.get('ImageDescription',{}).get('value')),'|',ii['descriptionurl']); time.sleep(4)
