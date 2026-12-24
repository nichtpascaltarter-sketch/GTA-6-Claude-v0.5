import hashlib,urllib.parse,subprocess,sys,time,re
w=sys.argv[1]
for t in sys.argv[2:]:
    n=t.replace(' ','_'); h=hashlib.md5(n.encode()).hexdigest(); q=urllib.parse.quote(n)
    u=f'https://upload.wikimedia.org/wikipedia/commons/thumb/{h[0]}/{h[:2]}/{q}/{w}px-{q}'; o=re.sub(r'[^A-Za-z0-9]+','_',t)[:60]+'.jpg'
    for k in range(3):
        r=subprocess.run(['curl','-sS','-m','90','--max-filesize','15000000','-A','map-data-check/1.0 (generic script)','-o',o,'-w','%{http_code}',u],capture_output=True,text=True); print(o,r.stdout,flush=True)
        if r.stdout.strip()=='200': break
        time.sleep(30)
    time.sleep(15)
