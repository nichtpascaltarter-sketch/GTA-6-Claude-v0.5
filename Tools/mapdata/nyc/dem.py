import rasterio, numpy as np, os, time
from rasterio.windows import from_bounds
from rasterio.env import Env
os.environ.update(GDAL_DISABLE_READDIR_ON_OPEN='EMPTY_DIR',CPL_VSIL_CURL_ALLOWED_EXTENSIONS='.tif,.vrt',GDAL_HTTP_MULTIRANGE='YES',CURL_CA_BUNDLE='/root/.ccr/ca-bundle.crt',CPL_CURL_VERBOSE='NO')
base='/vsicurl/https://noaa-nos-coastal-lidar-pds.s3.us-east-1.amazonaws.com/dem/NYC_topobathy_BE_DEM_2017_9307/'
t0=time.time()
with rasterio.open(base+'NYC_topobathy_BE_DEM_2017_m9307_EPSG-6539.vrt') as r:
    print(r.crs.to_epsg(), r.res, r.shape, r.bounds, r.nodata, r.dtypes, r.block_shapes, r.compression)
    b=(981890,195578,985362,199044)
    w=from_bounds(*b,transform=r.transform).round_offsets().round_lengths(); print(w)
    a=r.read(1,window=w); tr=r.window_transform(w); prof=r.profile
print(a.shape,a.dtype,time.time()-t0)
m=np.ma.masked_equal(a,prof['nodata']) if prof['nodata'] is not None else a
m=np.ma.masked_where(~np.isfinite(m)|(m<-1000),m)
print('min',m.min(),'max',m.max(),'median',np.ma.median(m),'masked',m.mask.mean())
prof.update(driver='GTiff',height=a.shape[0],width=a.shape[1],transform=tr,compress='deflate',predictor=3,tiled=True,blockxsize=256,blockysize=256,BIGTIFF='NO')
prof.pop('blockxsize',None) if False else None
out='<map data>/nyc/raw/dem/nyc2017_bare_earth_1ft_epsg2263.tif'
with rasterio.open(out,'w',**prof) as o: o.write(a,1)
print(os.path.getsize(out))
