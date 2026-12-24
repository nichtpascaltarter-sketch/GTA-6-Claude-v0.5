import subprocess,json,sys
# 0.30 m export of the USGS NAIP Plus service in UTM 17N metres, two halves, JPEG plus world file
X0,X1=586875,587487; Y=[2850886,2851720,2852554]; px=0.3
for name,(y0,y1) in {'south':(Y[0],Y[1]),'north':(Y[1],Y[2])}.items():
    w=round((X1-X0)/px); h=round((y1-y0)/px)
    u=f"https://imagery.nationalmap.gov/arcgis/rest/services/USGSNAIPPlus/ImageServer/exportImage?bbox={X0},{y0},{X1},{y1}&bboxSR=26917&imageSR=26917&size={w},{h}&format=jpg&compressionQuality=92&bandIds=0,1,2&interpolation=RSP_BilinearInterpolation&f=image"
    out=f'../raw/usgs_naip_20230111_030m_{name}.jpg'
    r=subprocess.run(['curl','-sS','-f','-m','170','--max-filesize','60000000','-A','map-data-check/1.0','-o',out,'-w','%{http_code} %{size_download} %{content_type}',u],capture_output=True,text=True); print(name,w,h,r.stdout,r.stderr[:200]); print(u)
    open(out[:-4]+'.jgw','w').write(f"{px}\n0.0\n0.0\n-{px}\n{X0+px/2}\n{y1-px/2}\n")
