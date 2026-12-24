import json,csv,subprocess,urllib.parse,re,html,os,shutil,math
D=json.load(open('commons.json')); P=list(D['query']['pages'].values())
loc={'Art Deco Crescent Hotel South Beach - 54695247863.jpg':'Art_Deco_Crescent_Hotel_South_Beach_54695247863_jpg.jpg','Art Deco Hotels Ocean Drive South Beach.jpg':'Art_Deco_Hotels_Ocean_Drive_South_Beach_jpg.jpg','Art Deco Ocean Plaza Hotel.jpg':'Art_Deco_Ocean_Plaza_Hotel_jpg.jpg','LummusParkMiamiBeach-Shore.JPG':'LummusParkMiamiBeach_Shore_JPG.jpg','McAlpin-Ocean Plaza.jpg':'McAlpin_Ocean_Plaza_jpg.jpg','Ocean Drive NB past 14th Street Miami Beach at night.jpeg':'Ocean_Drive_NB_past_14th_Street_Miami_Beach_at_night_jpeg.jpg','Ocean Drive NB past 14th Street Miami Beach.jpeg':'Ocean_Drive_NB_past_14th_Street_Miami_Beach_jpeg.jpg','Ocean Drive in the Miami Beach Art Deco Historic District.jpg':'Ocean_Drive_in_the_Miami_Beach_Art_Deco_Historic_District_jpg.jpg','LummusParkMiamiBeach-Seaside.JPG':'seaside_500.jpg'}
u='https://commons.wikimedia.org/w/api.php?action=query&prop=imageinfo&iiprop=extmetadata|url&iiextmetadatafilter=Artist|LicenseShortName|LicenseUrl|DateTimeOriginal&format=json&titles='+urllib.parse.quote('|'.join('File:'+t for t in loc))
r=['{}','not asked again (HTTP 429)']
A={}
try:
    for p in json.loads(r[0])['query']['pages'].values():
        m=p['imageinfo'][0]['extmetadata']; A[p['title'][5:]]={k:html.unescape(re.sub(r'<[^>]+>','',v['value'])).strip() for k,v in m.items()}
except Exception as e: print('no author data:',repr(e)[:80],r[0][:120])
os.makedirs('../photos',exist_ok=True); rows=[]; seen=set()
for p in P:
    t=p['title'][5:]; i=p['imageinfo'][0]; m=i['extmetadata']; c=(p.get('coordinates') or [{}])[0]
    dist=''
    if c.get('lat'): dist=round(math.hypot((c['lat']-25.786081)*110772,(c['lon']+80.129349)*100300))
    f=loc.get(t,''); seen.add(t)
    if f and os.path.exists('img/commons/'+f): shutil.copy('img/commons/'+f,'../photos/'+f)
    elif f: f='missing'
    a=A.get(t,{})
    rows.append([t,i['descriptionurl'],m.get('LicenseShortName',{}).get('value',''),a.get('Artist') or 'see the file page',re.sub(r'<[^>]+>','',m.get('DateTimeOriginal',{}).get('value','')).strip()[:40],i['width'],i['height'],c.get('lat',''),c.get('lon',''),dist,f])
print('named photos without a row:',set(loc)-seen)
rows.sort(key=lambda r:(r[10]=='',r[9] if r[9]!='' else 9e9))
w=csv.writer(open('../photos/PHOTOS.csv','w',newline='')); w.writerow(['title','page','licence','author','date_taken','width','height','lat','lon','distance_to_block_centre_m','local_reduced_copy']); w.writerows(rows)
import collections; print(len(rows),collections.Counter(r[2] for r in rows).most_common(20))
for r in rows[:9]: print(r)
