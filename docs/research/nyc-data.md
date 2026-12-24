# Open map data for Lower Manhattan, and the best corner for milestone 1

State of 2026-12-24. The area lies between the Brooklyn Bridge and the South Street waterfront: latitude 40.7035 to 40.7130, longitude -74.0085 to -73.9960. I sent every request in this file from the Linux machine on that day, without an account and without a key, unless the text says otherwise.

**Source marks.** Every fact carries a mark that is also its link.

- `doc`: read on the current page or file of the body that owns the data or the rule. That is the City of New York, New York State, NOAA, USGS, the MTA, the US Copyright Office, the OpenStreetMap Foundation, or Epic (Unreal Engine 5.9).
- `web`: read on another page, for example a mirror of a law, a news site or a photo page.
- `tested`: I sent the request, or I computed the value from the downloaded data.
- memory: my own knowledge, not confirmed.

I ran every shell and Python block of this file as printed, on the Linux machine, and all of them worked. Nothing was run inside Unreal.

## 1. The short answer

1. **Build the corner of Water Street and Dover Street.** The centre of the 60 × 60 m play square is **40.708710, -74.000917**. The zero point of all local files is 40.708782, -74.000775. The Brooklyn Bridge and a low ramp close half of the horizon, the street is Belgian block beside asphalt, the ground really slopes, and most façades date from about 1793 to 1896. Section 8 has everything needed to build it.
2. **City data gives the exact things:** building outlines with height and ground height, kerbs, roadbeds, sidewalks, street centre lines, trees, hydrants, drains, and even every street sign with its text. All of it is free and needs no key.
3. **Take the ground from the 2017 lidar terrain model with a 1 ft grid,** not from the city's elevation points.
4. **Street lamps and paving material exist only in OpenStreetMap.** I found no official public data set for either of them, and none for a full list of traffic signals.
5. **The city's 3-D building model is from 2014 and very plain** (half of the buildings have 19 faces or fewer). Use it for far buildings, never for façades.
6. **Licences are friendly.** The city sets "no restrictions on the use of Open Data" ([doc][faq]). Only OpenStreetMap demands a credit and share-alike for databases, so its data must stay in separate files. Section 7 has the credit text.
7. **Use the older `/resource/` addresses.** The new version 3 address of the same server refuses every query without a key (HTTP 403). Without a query it sends the whole city ([tested][v3]).
8. **Copy only façades built before 1931.** Two buildings at the corner date from 2008 and 2010, and they need our own designs. Shop names, agencies, badges, toll signs and taxis must be invented.
9. **The files are already here,** in `<map data>/nyc/raw/`: 78 files, 98 MB. Three small files hold only the corner, in metres, ready to use: `corner_dover_water_local_m.json` (city data), `corner_dover_water_ground_1m.json` (ground) and `corner_dover_water_osm_local_m.json` (OpenStreetMap, own licence).

## 2. Coordinates: from the city's feet to Unreal's centimetres

| Data | Coordinate system | Unit | Known from |
|---|---|---|---|
| City data at the source | EPSG:2263, NAD83 / New York Long Island | US survey foot | [doc][mdbf] |
| City data as GeoJSON from Socrata | WGS84 longitude, latitude (EPSG:4326) | degree | [tested][rbf] |
| Heights in city data | NAVD88 | foot | [doc][mdbf] |
| NOAA terrain grid 2017 | EPSG:6539 (the 2011 version of EPSG:2263), NAVD88 | US survey foot | [tested][noaadem] |
| NOAA lidar points 2017 (`.copc.laz`) | **EPSG:6347, UTM zone 18 north**, NAVD88 | metre | [tested][copc] |
| New York State terrain grid 2017 | any system you ask for, heights in NAVD88 | **metre** | [tested][nysdem] |
| OpenStreetMap | WGS84 | degree; heights in metres | [doc][osmapi] |

At this corner the axes of EPSG:2263 are true east and true north: the grid turns by only 0.0005 degrees, and the scale is 0.999998 ([tested][epsg]). So a simple shift and a change of unit is enough.

```python
# pip install pyproj
import pyproj
FT = 1200 / 3937                      # one US survey foot in metres
T = pyproj.Transformer.from_crs(4326, 2263, always_xy=True)
CX, CY = T.transform(-74.000775, 40.708782)   # 984035.14, 197504.89 ft: zero point of all local files

def to_local_m(lon, lat):             # x = metres east, y = metres north
    x, y = T.transform(lon, lat)
    return (x - CX) * FT, (y - CY) * FT

def to_unreal_cm(east_m, north_m, navd88_m):
    return east_m * 100.0, -north_m * 100.0, navd88_m * 100.0   # Unreal: X east, Y south, Z up
```

The first function is tested. The second one follows from two facts and has not been run in Unreal: Unreal is left-handed, and Epic's GeoReferencing plugin "inverts the Y coordinate" for that reason ([doc][uegeo]). The plugin also wants whole numbers for the origin ([doc][uegeo]). Its 5.9 page shows no Production-Ready, Beta or Experimental label. **You do not need the plugin:** convert on the Linux side, and give Unreal local metres or centimetres only.

## 3. Which data set to use for what

The number is the count inside the area. The identifier opens the data set's page as `https://data.cityofnewyork.us/d/<id>`, or `https://data.ny.gov/d/<id>` for the MTA. All counts are tested.

### 3.1 Buildings and ground

| Need | Data set | Id | Count | Fields that matter |
|---|---|---|---|---|
| Outline, height, ground height | BUILDING (Building Footprints) | `5zhs-2jue` | 439 | `bin`, `height_roof`, `ground_elevation`, `construction_year`, `feature_code`, `mappluto_bbl` |
| True date, architect, material, style of old houses | Individual Landmark and Historic District Building Database | `gpmc-yuvp` | 162 | `bin`, `date_combo`, `arch_build`, `style_prim`, `mat_prim`, `mat_sec`, `notes` |
| Storeys, land use, building class | PLUTO, version 26v3 | `64uk-42ks` | 354 | `bbl`, `numfloors`, `yearbuilt`, `yearalter1`, `bldgclass`, `landuse` |
| Lot outlines | MAPPLUTO map service | section 4.2 | 386 | same content with polygons |
| Rough solid shapes | 3-D Building Model, tile DA12 | `tnru-abg2` | 411 | `BIN`, `DOITT_ID` |
| House numbers | AddressPoint | `uf93-f8nk` | 698 | `house_number`, `full_street_name`, `bin` |
| Shops | Storefronts Reported Vacant or Not | `92iy-9c3n` | 2,585 | rows of 2019 to 2026 are mixed, filter `reporting_year` |
| Roof water tanks | Water_Tank_2022 map service | section 4.2 | 74 | `BIN`, `BASE_ELEVATION`, `HEIGHT` |
| Cooling towers | Planimetric Database: Cooling Towers | `x748-37q7` | 265 | outline and `bin` |
| Ground height | NOAA terrain model 2017, 1 ft grid | section 4.3 | 3,466 × 3,472 cells | feet, NAVD88 |
| Points on façades, ramps, trees | 2017 lidar point cloud | section 4.4 | about 29 per m² | class 2 ground, 17 bridge deck, 1 all else |

### 3.2 Streets

| Need | Data set | Id | Count | Fields that matter |
|---|---|---|---|---|
| Road surface | Planimetric: Roadbed | `i36f-5ih7` | 312 | `sub_code`: 350000 roadbed, 350010 crossing, 350020 shoulder, 350030 driveway |
| Sidewalk | Planimetric: Sidewalk | `52n9-sdep` | 120 | `sub_code`: 380000 public, 380010 inside a block |
| Kerb line, flat | Planimetric: Curbs | `5xvt-8cbk` | 722 | |
| **Kerb line with heights** | Curb_2022 map service, layer 4 | section 4.2 | 721 | third coordinate in feet; tells ramps from street level, too coarse for the kerb step |
| Dropped kerbs | Curb_Cut_2022 map service, layer 5 | section 4.2 | 542 | third coordinate in feet |
| Edge of pavement | Planimetric: Pavement Edge | `vs44-rznx` | 418 | `sub_code`: 226000 road, 227000 alley |
| Medians | Planimetric: Median | `ees7-4ufv` | 45 | |
| Plazas | Planimetric: Public Plazas | `ue2e-9jm2` | 33 | |
| Parking lots | Planimetric: Parking Lot | `7cgt-uhhz` | 26 | |
| River | Planimetric: Hydrography | `pjs3-c3z5` | 1 | |
| Piers and river walls | Planimetric: Hydrography Structures | `6hbv-tek4` | 18 | |
| Spot heights | Planimetric: Elevation Points | `9uxf-ng6q` | 1,317 | `sub_code`: 300000 street (791), 300020 bridge or ramp (124), 302000 roof (402) |
| Bridges and ramps from above | Planimetric: Transportation Structures | `r9cu-9r7b` | 9 | |
| Centre lines, width, lanes, direction | Centerline (CSCL) | `inkn-q76z` | 507 | `physicalid`, `streetwidth`, `number_travel_lanes`, `number_park_lanes`, `trafdir`, `rw_type`, `truck_route_type` |
| Address ranges, node numbers | LION map service | section 4.2 | 1,322 | |
| Speed limit | VZV Speed Limits | `5mad-ntua` | 563 | `postvz_sl` (0 seems to mean no value) |
| Truck routes | New York City Truck Routes | `jjja-shxy` | 61 | `routetype` |
| Bicycle routes | New York City Bike Routes | `mzxg-pwib` | 294 | |
| Paving material | OpenStreetMap tag `surface` | section 4.6 | | `sett` is Belgian block |

`trafdir` means: `FT` traffic runs with the direction of the line, `TF` against it, `TW` both ways, `NV` no vehicles ([doc][mdcscl]).

### 3.3 Things on the street

| Need | Data set | Id | Count | Remark |
|---|---|---|---|---|
| Trees today | Forestry Tree Points | `hn5i-inap` | 1,696 | only 1,267 still stand, see section 6 |
| Trees with sidewalk details | 2015 Street Tree Census | `uvpi-gqnh` | 518 | 490 alive in 2015 |
| **Street lamps** | none; OpenStreetMap `highway=street_lamp` | | 652 | no official data set found |
| Lamp poles with radio gear | Mobile Telecommunications Franchise Pole Reservations | `tbgj-tdd6` | 101 | a hint only |
| **All street signs with text** | Street Sign Work Orders | `qt6m-xctn` | 2,304 current | 100 STOP signs, 280 street name signs |
| Parking signs | Parking Regulation Locations and Signs | `nfid-uabd` | 1,168 current | |
| Traffic signals | no full list; signals with early walk phase | `xc4v-ntf4` | 17 | OpenStreetMap has 53 |
| Talking signals | Accessible Pedestrian Signals | `de3m-c5p4` | 17 | |
| Hydrants | Hydrants | `5bgh-vtsn` | 263 | |
| Drains | NYCDEP Citywide Catch Basins | `2w2g-fk3i` | 349 | needed for the flow of rain |
| Bus stops | MTA bus stops, `in_effect='true'` | `2ucp-7wg5` | 44 stops | on data.ny.gov |
| Bus shelters | Bus Stop Shelters | `t4f2-8md7` | 14 | |
| Subway entrances | MTA Subway Entrances and Exits: 2024 | `i9wp-a4ja` | 25 | on data.ny.gov |
| Litter baskets | DSNY Litter Basket Inventory | `8znf-7b2c` | 85 | |
| Bicycle racks | Bicycle Parking | `592z-n7dk` | 145 | |
| Benches | City Bench Locations (Historical) | `kuxa-tauh` | 11 | OpenStreetMap has 741 |
| Parking meters | Parking Meters Locations and Status | `693u-uax6` | 95 | |
| Newsstands | Newsstands | `w9zq-xm8b` | 6 | |
| Phone kiosks | LinkNYC Kiosk Locations | `s4kf-3yrf` | 3 | branded; invent our own |
| Fire alarm boxes | In-Service Alarm Box Locations | `v57i-gtxb` | 32 | |
| Mailboxes, planters, old booths | STREET_FURNITURE 2016 map services | section 4.2 | 138 points, 62 outlines | state of 2016 |

### 3.4 Protected areas

| Need | Data set | Id | Count |
|---|---|---|---|
| Historic districts | Historic Districts | `skyk-mpzq` | 3 |
| Single landmarks | Individual Landmark Sites | `buis-pvji` | 47 |
| All designated or proposed buildings | Designated and Calendared Buildings and Sites | `ncre-qhxs` | 198 |

The three districts are the South Street Seaport Historic District (LP-00948, 1977), its Extension (LP-01646, 1989) and the African Burial Ground and The Commons (LP-01901, 1993) ([tested][rhd]). The Brooklyn Bridge is landmark LP-00098 of 1967 ([doc][lp98]). The city's reports describe every old house in words and are free PDF files: [LP-00948][lp948] (22 MB) and [LP-01646][lp1646] (10 MB). Use them as the building plan for façades.

## 4. Exact requests that worked

### 4.1 Socrata: `data.cityofnewyork.us` and `data.ny.gov`

One request per layer. Add `.geojson` for shapes or `.json` for plain rows.

```bash
BOX="POLYGON((-74.0085 40.7035,-73.996 40.7035,-73.996 40.713,-74.0085 40.713,-74.0085 40.7035))"

# layers whose shape column is the_geom (section 5 names the exceptions)
curl -sS --fail -G "https://data.cityofnewyork.us/resource/5zhs-2jue.geojson" \
  --data-urlencode "\$where=intersects(the_geom,'$BOX')" \
  --data-urlencode '$limit=50000' --data-urlencode '$order=:id' -o building_footprints.geojson

# tables that have only latitude and longitude, for example PLUTO
curl -sS --fail -G "https://data.cityofnewyork.us/resource/64uk-42ks.json" \
  --data-urlencode '$where=latitude between 40.7035 and 40.713 and longitude between -74.0085 and -73.996' \
  --data-urlencode '$limit=50000' -o pluto_lots.json

# tall buildings within 3 km, for the skyline
curl -sS --fail -G "https://data.cityofnewyork.us/resource/5zhs-2jue.geojson" \
  --data-urlencode '$where=within_circle(the_geom,40.7088,-74.0008,3000) and height_roof > 120' \
  --data-urlencode '$limit=50000' --data-urlencode '$order=:id' -o building_footprints_tall_3km.geojson

# street signs: here the coordinates are text, so the numbers need quotes
curl -sS --fail -G "https://data.cityofnewyork.us/resource/qt6m-xctn.json" \
  --data-urlencode "\$where=sign_x_coord between '981893' and '985359' and sign_y_coord between '195580' and '199042' and record_type='Current'" \
  --data-urlencode '$limit=50000' --data-urlencode '$order=:id' -o street_signs_current.json

# MTA bus stops and subway entrances
curl -sS --fail -G "https://data.ny.gov/resource/2ucp-7wg5.json" \
  --data-urlencode "\$where=in_effect='true' and latitude between 40.7035 and 40.7130 and longitude between -74.0085 and -73.9960" \
  --data-urlencode '$limit=50000' -o mta_bus_stops.json
curl -sS --fail -G "https://data.ny.gov/resource/i9wp-a4ja.json" \
  --data-urlencode '$where=entrance_latitude between 40.7035 and 40.7130 and entrance_longitude between -74.0085 and -73.9960' \
  --data-urlencode '$limit=50000' -o mta_subway_entrances.json
```

- Without `$limit` the server returns only 1,000 rows. Addresses of version 2.0 allow 50,000 rows at most, versions 2.1 and 3.0 have no maximum ([doc][soclimit]).
- A request without a key works, but all such requests from one internet address share one limit, and the answer to too many is HTTP 429 ([doc][soctoken]). I sent about 60 such requests without a key and was never blocked.
- **Stay away from the new address** `https://data.cityofnewyork.us/api/v3/views/<id>/query.geojson`. With a query, as GET or as POST, it answered HTTP 403: "This request must be authenticated or have an application token". Without a query it needs no key, but it streams the complete data set and ignores a `Range` header ([tested][v3]). My own link check ran into this: 73.5 MB came in before the time limit stopped it. Nothing was stored.
- Socrata's guide now names only the new address ([doc][socend]). So the old one may end some day. If it does, the project needs a free key, and only the owner of an account can make one.
- The header `X-SODA2-Truth-Last-Modified` gives the date of the data ([tested][rbf]). Store it with the file, because the city may ask users to name the version (section 7).

### 4.2 ArcGIS map services of the city

```bash
OTI=https://services6.arcgis.com/yG5s3afENB5iO9fj/arcgis/rest/services     # Office of Technology and Innovation
DCP=https://services5.arcgis.com/GfwWNkhOj9bNBqoJ/arcgis/rest/services     # Department of City Planning

# kerb lines with heights: feet, EPSG:2263, NAVD88
curl -sS --fail -G "$OTI/Curb_2022/FeatureServer/4/query" \
  --data-urlencode 'where=1=1' --data-urlencode 'geometry=-74.0085,40.7035,-73.9960,40.7130' \
  --data-urlencode 'geometryType=esriGeometryEnvelope' --data-urlencode 'inSR=4326' \
  --data-urlencode 'spatialRel=esriSpatialRelIntersects' --data-urlencode 'outFields=*' \
  --data-urlencode 'outSR=2263' --data-urlencode 'returnZ=true' \
  --data-urlencode 'resultOffset=0' --data-urlencode 'resultRecordCount=1000' --data-urlencode 'f=json'
```

The same request works for these layers ([tested][curbz]):

| Service and layer | Count | Note |
|---|---|---|
| `$OTI/Curb_2022/FeatureServer/4` | 721 | heights with `returnZ=true` and `f=json` |
| `$OTI/Curb_Cut_2022/FeatureServer/5` | 542 | same |
| `$OTI/Water_Tank_2022/FeatureServer/27` | 74 | |
| `$OTI/STREET_FURNITURE_POINT_2016/FeatureServer/0` | 138 | 383010 bench, 383020 phone booth, 383030 meter, 383040 ticket machine, 383050 mailbox, 383060 street seat |
| `$OTI/STREET_FURNITURE_POLY_2016/FeatureServer/0` | 62 | 382010 bus shelter, 382020 newsstand, 382030 toilet, 382060 planter, 382070 kiosk |
| `$OTI/NYC_2017_LiDAR_TopoBathymetric_LAS_Tile_Grid_Index/FeatureServer/0` | 6 | names of the lidar tiles |
| `$DCP/MAPPLUTO/FeatureServer/0` | 386 | use `f=geojson` and `outSR=4326` |
| `$DCP/LION/FeatureServer/0` | 1,322 | needs two pages |

One answer holds at most 2,000 records. Raise `resultOffset` until `exceededTransferLimit` is missing ([tested][curbz]).

### 4.3 Ground height

**Best source: the NOAA terrain model of 2017 with a 1 ft grid.** Vegetation and structures are removed. Its accuracy is 0.074 m at 95 % confidence on open ground ([doc][noaa]). The whole set has 20 GB, but a window can be read over HTTP in 2.8 s ([tested][noaadem]).

```python
# pip install rasterio numpy
import os, rasterio
from rasterio.windows import from_bounds
os.environ.update(GDAL_DISABLE_READDIR_ON_OPEN='EMPTY_DIR', CPL_VSIL_CURL_ALLOWED_EXTENSIONS='.tif,.vrt')
URL = ('/vsicurl/https://noaa-nos-coastal-lidar-pds.s3.us-east-1.amazonaws.com/dem/'
       'NYC_topobathy_BE_DEM_2017_9307/NYC_topobathy_BE_DEM_2017_m9307_EPSG-6539.vrt')
with rasterio.open(URL) as r:
    w = from_bounds(981890, 195578, 985362, 199044, r.transform).round_offsets().round_lengths()
    z_feet = r.read(1, window=w)       # NAVD88 feet; the river is empty (12.8 % of the window)
```

**Second source, one plain web request:** New York State serves the same survey at 1 m, in metres. This needs no Python library ([tested][nysdem]).

```bash
curl -sS --fail -o ground_m.tif "https://elevation.its.ny.gov/arcgis/rest/services/NYC_TopoBathymetric_2017_1_meter/ImageServer/exportImage?bbox=981890,195578,985362,199044&bboxSR=2263&imageSR=2263&size=1157,1155&format=tiff&pixelType=F32&f=image"
```

**Third source:** the national model of the USGS. It answered "Service not found" once and worked on the next try, so a script must repeat the request ([tested][dep]).

```bash
curl -sS --fail --retry 3 -o ground_usgs_m.tif "https://elevation.nationalmap.gov/arcgis/rest/services/3DEPElevation/ImageServer/exportImage?bbox=981890,195578,985362,199044&bboxSR=2263&imageSR=2263&size=1157,1155&format=tiff&pixelType=F32&noDataInterpretation=esriNoDataMatchAny&interpolation=RSP_BilinearInterpolation&f=image"
curl -sS "https://epqs.nationalmap.gov/v1/json?x=-74.000775&y=40.708782&wkid=4326&units=Meters&includeDate=true"   # one point: 2.70 m
```

The two surveys agree at the corner: 2.70 m (USGS, data of 2014) against 2.83 m (2017) in the middle of the crossing, a few metres away.

### 4.4 Lidar points

The files of NOAA can be read in part. Reading 200 × 200 m took under two seconds per tile ([tested][copc]). The corner lies on a tile border, so two tiles are needed.

```python
# pip install laspy lazrs requests numpy pyproj     (without "requests" the web reader stops with an error)
import numpy as np, pyproj
from laspy.copc import CopcReader, Bounds
BASE = 'https://noaa-nos-coastal-lidar-pds.s3.us-east-1.amazonaws.com/laz/geoid18/9306/'
ux, uy = pyproj.Transformer.from_crs(4326, 6347, always_xy=True).transform(-74.000775, 40.708782)
for tile in ('20170504_982195.copc.laz', '20170504_982197.copc.laz'):      # 44 MB and 109 MB, read only in part
    with CopcReader.open(BASE + tile) as r:
        p = r.query(Bounds(mins=np.array([ux - 100, uy - 100]), maxs=np.array([ux + 100, uy + 100])))
```

The city offers the same survey as ordinary LAZ files in EPSG:2263, for example [982195.laz][laz1] (52 MB) and [982197.laz][laz2] (110 MB) ([tested][laz1]).

### 4.5 The 3-D Building Model

| Fact | Value | Source |
|---|---|---|
| State | one capture of 2014, not kept up to date | [doc][md3d] |
| Level of detail | mix of LOD 1 and LOD 2; about 100 famous buildings in LOD 2; no parapets or chimneys; pitched roofs and domes are not shown on the simple ones | [doc][md3d] |
| Accuracy | 95 % within 1.25 ft sideways and 1.6 ft in height | [doc][md3d] |
| Files | [GML][3dgml] 916 MB, [Multipatch][3dmp] 257 MB, [DGN][3ddgn] 762 MB, all of them zipped | [tested][3dmp] |
| Tile for this area | **DA12** covers all land in the area (tile DA19 is only river) | [tested][3dmp] |
| Size of tile DA12, packed / unpacked | GML 44.0 / 614 MB; Multipatch 12.1 / 26.7 MB; DGN 36.1 / 39.6 MB | [tested][3dmp] |
| Buildings cut out for this area | 411 with 14,662 faces; the middle value is 19 faces, the most detailed one has 521 | [tested][3dmp] |
| Match with the footprints | 366 buildings by `BIN`; middle difference in height 2.0 ft; 73 footprints have no 3-D shape | [tested][3dmp] |

The server allows range requests, so a script can take tile DA12 out of the ZIP file without loading the rest ([tested][3dmp]). GDAL reads the Multipatch file (`OpenFileGDB` driver, layer `Buildings_3D_Multipatch`) without any Esri software. The result for our area is `nyc3d_2014_box_local_m.json`: 2.4 MB, metres, zero point as in section 2.

### 4.6 OpenStreetMap

```bash
# the whole area, once: 10.4 MB, 29,310 nodes, 4,866 ways, 456 relations
curl -sS --fail -A "map-data-script/1.0" -o osm_map_api06.osm \
  "https://api.openstreetmap.org/api/0.6/map?bbox=-74.0085,40.7035,-73.9960,40.7130"

# only lamps, from an Overpass mirror
curl -sS --fail -A "map-data-script/1.0" "https://maps.mail.ru/osm/tools/overpass/api/interpreter" \
  --data-urlencode 'data=[out:json][timeout:60];node["highway"="street_lamp"](40.7035,-74.0085,40.7130,-73.9960);out;'
```

- The main server is meant for editing, "not for read-only purposes", and wants a clear client name and at most two downloads at a time ([doc][osmpol]). Download once, keep the file, and use a mirror for repeats.
- One request may cover at most 0.25 square degrees ([tested][osmcap]) and 50,000 nodes ([doc][osmapi]).

State of the Overpass mirrors on 2026-12-24 at about 18:35 UTC ([tested][opmail]):

| Mirror | Answer |
|---|---|
| `https://maps.mail.ru/osm/tools/overpass/api/interpreter` | 200 in 5.1 s, but 504 some hours earlier and again some minutes later |
| `https://overpass.openstreetmap.fr/api/interpreter` | 200 in 0.3 s (429 some hours earlier) |
| `https://overpass.private.coffee/api/interpreter` | 504, overloaded |
| `https://overpass.kumi.systems/api/interpreter` | 504, overloaded |
| `https://overpass-api.de/api/interpreter` | no connection |
| `https://overpass.osm.jp/api/interpreter` | no connection |

The answers change within minutes. A script should try the first two in turn and wait between tries.

What the extract holds: 652 lamps, 1,847 trees, 53 signals, 369 crossings, 741 benches, 194 bollards, 199 waste baskets, 501 buildings and 666 building parts. 740 objects have a building colour, 316 a building material, 417 the city's `BIN` as `nycdoitt:bin` ([tested][osmmap]).

## 5. The downloaded files

Folder: `<map data>/nyc/raw/`. Every stored file comes from an answer with HTTP 200, and I counted the records again from the finished files. "Last change" is the date of the newest change to the rows, taken from the data set's own metadata. The exact address of every Socrata request is stored in `<map data>/nyc/meta/download_log.json`, and the full metadata of each data set lies beside it as `<id>.json`.

### 5.1 Socrata layers

The shape column is `the_geom` unless the last column says otherwise. All GeoJSON is in WGS84.

| File | Data set | Id | Records | Bytes | Last change | Shape or remark |
|---|---|---|---|---|---|---|
| `building_footprints.geojson` | BUILDING | `5zhs-2jue` | 439 | 443,713 | 2026-12-21 |  |
| `building_footprints_tall_3km.geojson` | BUILDING | `5zhs-2jue` | 1,231 | 1,395,875 | 2026-12-21 | higher than 120 ft, within 3 km |
| `building_points.geojson` | BUILDING_P | `u9wf-3gbt` | 405 | 177,170 | 2026-05-17 |  |
| `building_historic.geojson` | BUILDING_HISTORIC | `ipkp-snf6` | 81 | 74,016 | 2026-12-21 |  |
| `plan_roadbed.geojson` | NYC Planimetric Database: Roadbed | `i36f-5ih7` | 312 | 1,272,618 | 2024-04-24 |  |
| `plan_sidewalk.geojson` | NYC Planimetric Database: Sidewalk | `52n9-sdep` | 120 | 1,016,889 | 2024-04-24 |  |
| `plan_curb.geojson` | NYC Planimetric Database: Curbs | `5xvt-8cbk` | 722 | 1,006,473 | 2024-04-24 |  |
| `plan_pavement_edge.geojson` | NYC Planimetric Database: Pavement Edge | `vs44-rznx` | 418 | 1,087,860 | 2024-04-26 |  |
| `plan_plaza.geojson` | NYC Planimetric Database: Public Plazas | `ue2e-9jm2` | 33 | 81,804 | 2024-04-24 |  |
| `plan_parking_lot.geojson` | NYC Planimetric Database: Parking Lot | `7cgt-uhhz` | 26 | 46,543 | 2024-04-25 |  |
| `plan_hydrography.geojson` | NYC Planimetric Database: Hydrography | `pjs3-c3z5` | 1 | 175,187 | 2024-04-24 |  |
| `plan_hydro_structure.geojson` | NYC Planimetric Database: Hydrography Structures | `6hbv-tek4` | 18 | 34,617 | 2024-04-25 |  |
| `plan_elevation_points.geojson` | NYC Planimetric Database: Elevation Points | `9uxf-ng6q` | 1,317 | 298,982 | 2024-04-24 |  |
| `plan_shoreline.geojson` | NYC Planimetric Database: Shoreline | `59xk-wagz` | 1 | 240,949 | 2024-04-24 |  |
| `plan_boardwalk.geojson` | NYC Planimetric Database: Boardwalk | `p9cw-7gsv` | 1 | 2,164 | 2024-04-24 |  |
| `plan_median.geojson` | NYC Planimetric Database: Median | `ees7-4ufv` | 45 | 165,708 | 2024-04-24 |  |
| `plan_open_space_parks.geojson` | NYC Planimetric Database: Open Space (Parks) | `y6ja-fw4f` | 31 | 80,713 | 2024-04-25 |  |
| `plan_open_space_other.geojson` | NYC Planimetric Database: Open Space (Other) | `b7j8-z8a7` | 31 | 42,078 | 2024-04-26 |  |
| `plan_railroad_line.geojson` | NYC Planimetric Database: Railroad Line | `anc7-97cy` | 0 | 134 | 2024-04-25 |  |
| `plan_railroad_structure.geojson` | NYC Planimetric Database: Railroad Structure | `dwer-xbgx` | 74 | 34,418 | 2024-04-30 |  |
| `plan_transport_structure.geojson` | NYC Planimetric Database: Transportation Structures | `r9cu-9r7b` | 9 | 109,707 | 2024-04-25 |  |
| `plan_retaining_wall.geojson` | NYC Planimetric Database: Retaining Wall | `s2pi-ccum` | 1 | 498 | 2024-04-25 |  |
| `plan_misc_structure.geojson` | NYC Planimetric Database: Miscellaneous Structures | `92m5-3pwp` | 13 | 14,759 | 2024-04-24 |  |
| `plan_cooling_tower.geojson` | NYC Planimetric Database: Cooling Towers | `x748-37q7` | 265 | 116,210 | 2025-12-04 |  |
| `centerline_cscl.geojson` | Centerline | `inkn-q76z` | 507 | 819,329 | 2026-12-20 |  |
| `hydrants.geojson` | Hydrants | `5bgh-vtsn` | 263 | 66,900 | 2025-12-18 |  |
| `catch_basins.geojson` | NYCDEP Citywide Catch Basins | `2w2g-fk3i` | 349 | 82,610 | 2025-12-18 |  |
| `truck_routes.geojson` | New York City Truck Routes | `jjja-shxy` | 61 | 37,985 | 2026-03-02 |  |
| `speed_limits.geojson` | VZV Speed Limits | `5mad-ntua` | 563 | 162,304 | 2026-12-01 |  |
| `historic_districts.geojson` | Historic Districts | `skyk-mpzq` | 3 | 24,905 | 2026-12-03 |  |
| `lpc_building_database.geojson` | Individual Landmark and Historic District Building Database | `gpmc-yuvp` | 162 | 227,734 | 2026-12-03 |  |
| `individual_landmark_sites.geojson` | Individual Landmark Sites | `buis-pvji` | 47 | 210,416 | 2026-12-03 |  |
| `lpi_signals.geojson` | VZV Leading Pedestrian Interval Signals | `xc4v-ntf4` | 17 | 5,339 | 2026-12-01 |  |
| `accessible_ped_signals.geojson` | Accessible Pedestrian Signal Locations | `de3m-c5p4` | 17 | 8,562 | 2026-12-18 |  |
| `bicycle_parking.geojson` | Bicycle Parking | `592z-n7dk` | 145 | 94,328 | 2026-12-14 |  |
| `citybench.geojson` | City Bench Locations (Historical) | `kuxa-tauh` | 11 | 7,612 | 2020-12-22 |  |
| `pavement_ratings.geojson` | Street Pavement Ratings | `6yyb-pb25` | 1,226 | 652,059 | 2026-12-01 |  |
| `newsstands.geojson` | Newsstands | `w9zq-xm8b` | 6 | 2,981 | 2026-03-02 |  |
| `address_points.geojson` | AddressPoint | `uf93-f8nk` | 698 | 548,826 | 2026-07-07 |  |
| `common_place.geojson` | CommonPlace | `t95h-5fsr` | 122 | 68,104 | 2026-12-20 |  |
| `bike_routes.geojson` | New York City Bike Routes | `mzxg-pwib` | 294 | 190,808 | 2026-07-24 |  |
| `open_streets.geojson` | Open Streets Locations | `uiay-nctu` | 1 | 976 | 2026-12-01 |  |
| `dot_plazas.geojson` | NYC DOT Pedestrian Plazas - Polygon | `k5k6-6jex` | 3 | 21,652 | 2026-12-02 |  |
| `tree_points_forestry.geojson` | Forestry Tree Points | `hn5i-inap` | 1,696 | 980,958 | 2026-12-24 | `location` |
| `tree_planting_spaces.geojson` | Forestry Planting Spaces | `82zj-84is` | 1,136 | 1,035,581 | 2026-10-22 | `location` |
| `bus_stop_shelters.geojson` | Bus Stop Shelters | `t4f2-8md7` | 14 | 7,043 | 2026-10-01 | `location1` |
| `litter_baskets.geojson` | DSNY Litter Basket Inventory | `8znf-7b2c` | 85 | 29,240 | 2026-12-22 | `point` |
| `parking_meters.geojson` | Parking Meters Locations and Status | `693u-uax6` | 95 | 51,027 | 2026-12-21 | `location` |
| `fire_alarm_boxes.geojson` | In-Service Alarm Box Locations | `v57i-gtxb` | 32 | 9,954 | 2019-10-25 | `location_point` |
| `designated_calendared.geojson` | Designated and Calendared Buildings and Sites | `ncre-qhxs` | 198 | 153,844 | 2026-12-03 | `location` |
| `storefronts.geojson` | Storefronts Reported Vacant or Not | `92iy-9c3n` | 2,585 | 2,085,269 | 2026-10-13 | `lat_long` |
| `street_trees_2015.json` | 2015 Street Tree Census - Tree Data | `uvpi-gqnh` | 518 | 475,391 | 2017-10-04 | latitude, longitude |
| `pluto_lots.json` | Primary Land Use Tax Lot Output (PLUTO) | `64uk-42ks` | 354 | 547,542 | 2026-11-23 | latitude, longitude |
| `linknyc.json` | LinkNYC Kiosk Locations | `s4kf-3yrf` | 3 | 2,290 | 2026-04-02 | latitude, longitude |
| `telecom_pole_reservations.json` | Mobile Telecommunications Franchise Pole Reservation Locations | `tbgj-tdd6` | 101 | 48,985 | 2026-12-23 | latitude, longitude as text |
| `street_signs_current.json` | Street Sign Work Orders | `qt6m-xctn` | 2,304 | 1,198,998 | 2026-12-03 | `sign_x_coord`, `sign_y_coord` in EPSG:2263 feet, as text |
| `parking_signs_current.json` | Parking Regulation Locations and Signs | `nfid-uabd` | 1,168 | 617,628 | 2026-12-24 | `sign_x_coord`, `sign_y_coord` in EPSG:2263 feet, as numbers |

### 5.2 Map services, MTA, OpenStreetMap, rasters, lidar, 3-D

| File | Content | Records | Bytes | Coordinates |
|---|---|---|---|---|
| `oti_curbs_2022_3d_epsg2263.geojson` | Curb_2022, layer 4 | 721 | 1,419,396 | EPSG:2263, height in feet |
| `oti_curb_cuts_2022_3d_epsg2263.geojson` | Curb_Cut_2022, layer 5 | 542 | 397,098 | EPSG:2263, height in feet |
| `oti_curb_cuts_2022.geojson` | the same, flat | 542 | 331,295 | WGS84 |
| `oti_water_tanks_2022.geojson` | Water_Tank_2022, layer 27 | 74 | 182,125 | WGS84 |
| `oti_street_furniture_points_2016.geojson` | STREET_FURNITURE_POINT_2016 | 138 | 40,692 | WGS84 |
| `oti_street_furniture_polys_2016.geojson` | STREET_FURNITURE_POLY_2016 | 62 | 72,348 | WGS84 |
| `oti_las_2017_tile_index.geojson` | index of the lidar tiles | 6 | 5,596 | WGS84 |
| `mappluto_lots.geojson` | MAPPLUTO | 386 | 945,592 | WGS84 |
| `lion_segments.geojson` | LION | 1,322 | 3,643,194 | WGS84 |
| `mta_subway_entrances.geojson` | data.ny.gov `i9wp-a4ja` | 25 | 11,636 | WGS84 |
| `mta_bus_stops_in_effect.geojson` | data.ny.gov `2ucp-7wg5`, 154 rows joined to stops | 44 | 8,721 | WGS84 |
| `osm_map_api06.osm` | OpenStreetMap, whole area | 29,310 nodes, 4,866 ways, 456 relations | 10,364,528 | WGS84 |
| `dem/nyc2017_bare_earth_1ft_epsg2263.tif` | NOAA terrain model 2017 | 3,466 × 3,472 cells of 1 ft | 13,562,655 | EPSG:2263, feet |
| `dem/nys_nyc2017_1m_epsg2263.tif` | New York State, same survey | 1,157 × 1,155 cells | 5,965,923 | EPSG:2263, metres |
| `dem/3dep_dynamic_epsg2263_3ft.tif` | USGS 3DEP | 1,157 × 1,155 cells | 6,555,709 | EPSG:2263, metres |
| `lidar2017_dover_water_200m_local.laz` | lidar 2017, 200 × 200 m around the corner | 1,160,653 points | 6,530,513 | local metres |
| `nyc3d_2014_box_local_m.json` | 3-D Building Model, cut to the area | 411 buildings, 14,662 faces | 2,359,368 | local metres |
| `corner_dover_water_local_m.json` | **city data within 130 m of the corner**, with kerbs and signs | 54 houses and 15 more layers | 438,246 | local metres |
| `corner_dover_water_osm_local_m.json` | **OpenStreetMap within 130 m of the corner**, ODbL | 324 points, 354 lines | 142,845 | local metres |
| `corner_dover_water_ground_1m.json` | **ground height within 130 m of the corner** | 261 × 261 points, 1 m apart | 401,975 | local metres, NAVD88 |
| `3dmodel/DA_WISE_Multipatch/DA12_3D_Buildings_Multipatch.gdb` | 3-D Building Model, whole tile DA12 | 24,041 buildings | 26,677,593 | EPSG:2263, feet |

### 5.3 Plans and scripts

| Path | Content |
|---|---|
| `<map data>/nyc/plans/corner_files_check.png` | **the best plan:** the three corner files drawn together, with the 60 × 60 m square |
| `<map data>/nyc/plans/corner_plan_dover_water.png` | first plan, also with the names of all ramps and spot heights |
| `<map data>/nyc/plans/corner_lidar_top_view.jpg` | the lidar points from above |
| `<map data>/nyc/plans/corner_lidar_panorama.png` | what stands around you at eye height, drawn from the lidar points |
| `<map data>/nyc/plans/seaport_overview.jpg` | plan of the whole Seaport |
| `<map data>/nyc/scripts/` | the Python scripts that made all this: `getsoda.py` (Socrata), `ags.py` and `ags3d.py` (map services), `dem.py`, `copcclip.py` (lidar), `cut3d.py` (3-D model), `cornerkit.py` and `osmcorner.py` (corner files) and the measuring scripts |
| `<map data>/nyc/plans/reference_drawings/` | two dimensioned drawings of the bridge arches beside the corner, with their source. Only to read the measures |
| `<map data>/nyc/plans/photos/` | nine reference photos of the place as 960-pixel previews, with authors and licences in `CREDITS.txt`. **Only to look at.** They must not go into the repository, the game or a texture |
| `<map data>/nyc/meta/` | the city's own description of each data set (one JSON file per id), the download log, the capture rules and the small licence PDFs |
| `<map data>/nyc/meta/text/` | plain text of the two landmark reports, the bridge report, the lighting and paving chapters of the street design manual, the highway specifications and the `PLUTO` read-me. The large PDFs are deleted; their links are at the end of this file (paving chapter: [link][sdmm]) |

The Python environment is deleted. This makes it again, with the versions that I used (Python 3.13.18):

```bash
V=<map data>/venv; S=<map data>/nyc/scripts
python3 -m venv $V && $V/bin/pip install laspy==2.7.0 lazrs==0.8.2 requests==2.34.2 rasterio==1.5.2 fiona==1.10.1 \
  shapely==2.2.0 pyproj==3.8.0 numpy==2.5.5 pillow==13.0.0 matplotlib==3.11.2
$V/bin/python -I $S/cornerkit.py            # city corner file and ground grid
$V/bin/python -I $S/osmcorner.py            # OpenStreetMap corner file
$V/bin/python -I $S/copcclip.py 100         # lidar around the corner; half the side length in metres
$V/bin/python -I $S/widths.py 183406 79870  # street widths; `physicalid` values of the centre lines
$V/bin/python -I $S/skyline.py -74.000775 40.708782 4.6 150  # what is in view: lon, lat, eye height above sea level, smallest distance
```

I ran these scripts again at the end, without my work folder. The files in `raw/` stayed identical byte for byte (tested).

## 6. Traps found while testing

All points in this section are tested unless a link says otherwise.

1. **All values from Socrata are text.** `height_roof` arrives as `"35.8"`. Convert before you calculate.
2. **The construction year in the footprints is weak.** For houses older than 2002 it is right only to the decade at best ([doc][mdbf]). In the Seaport it is often plainly wrong: the corner house, `BIN` 1082487, has 1920 there and 1801 in the landmark database. Use `date_combo` from `gpmc-yuvp` first.
3. **PLUTO counts storeys per lot, not per house.** The corner house shares its lot with 16 Dover Street and therefore shows 5 storeys. In truth it has 3.
4. **Zero means "unknown"** in `height_roof` and `ground_elevation` ([doc][mdbf]). `ground_elevation` is the lowest ground at the house. The field `shape_area` is computed in a distorted web projection, so measure areas yourself ([doc][mdbf]).
5. **The centre lines carry an old speed limit.** `posted_speed` says 25 mph for the streets here. The city's speed limit data set and OpenStreetMap say 20 mph. The city made Lower Manhattan a slow zone in autumn 2024 ([doc][slowzone]).
6. **The tree layer contains removed trees.** Keep only rows with `tpstructure='Full'` and without `tpcondition='Dead'`. That leaves 1,267 of 1,696. The corner file is already filtered.
7. **Kerbs, roadbeds and elevation points also exist on ramps and on the bridge.** Within 130 m of the corner, 1,193 of 2,880 kerb points lie more than 1 m above the ground. Compare each height with the terrain model before you build a street from them. In the corner file each kerb has the mark `elevated`, and each piece of road has `share_on_structure` (above 0.8 means ramp or bridge).
8. **Kerb heights are too coarse for the kerb step.** Against the lidar ground, a tenth of the points is more than 0.41 m too low, and a tenth is more than 0.31 m too high. Take the ground from the terrain model, and add a constant kerb step. Also treat the height 0.0 as missing (129 points).
9. **T-junctions are not separate crossing polygons** in the roadbed layer ([doc][plani]). Cut them yourself from the centre lines.
10. **The 3-D model knows nothing built after 2014.** 73 footprints have no shape in it.
11. **Two sign data sets, two number types.** The coordinates are numbers in `nfid-uabd` but text in `qt6m-xctn`. Without quotes the second one answers HTTP 400, "type-mismatch".
12. **The lidar files of NOAA are in UTM metres,** while everything of the city is in New York feet.
13. **PLUTO contains names of lot owners** (`ownername`). Delete that column before any extract goes into the repository.
14. **Mixed years.** The planimetric layers show 18 March 2022 ([doc][plani]), the street furniture 2016, the 3-D model 2014, the lidar 2017. OpenStreetMap and the footprints are current.
15. **Some city web sites refuse scripts** with HTTP 403, for example `opendata.cityofnewyork.us`. The data server `data.cityofnewyork.us` does not.
16. **Wikimedia Commons often answers HTTP 429.** One request per 50 to 75 seconds worked.

## 7. Licences, credits and names

### 7.1 Terms of each source

| Source | Terms | Commercial game | Duty |
|---|---|---|---|
| NYC Open Data (all layers of the city) | "There are no restrictions on the use of Open Data." ([doc][faq]) City law §23-502(d) also forbids licence requirements and limits on use, but lets the city require that a user names the source, the version and the changes ([web, mirror of the law][law]). No warranty. | yes | none today; name source, version and changes anyway |
| PLUTO and MAPPLUTO | "for informational purposes only", no warranty ([doc][pluto]) | yes | same credit |
| 3-D Building Model | part of NYC Open Data; for information only, no warranty ([doc][md3d]) | yes | same credit |
| MTA files on data.ny.gov | the terms "do not contain restrictions requiring members of the public to use attribution, to re-post the license terms …, to impose share-alike" ([doc][openny]) | yes | none; do not use MTA logos, maps or route symbols |
| NOAA lidar and terrain 2017 | access constraints "None"; the data set names the city's technology department as its author ([doc][noaa]) | yes | credit as good manners |
| USGS 3DEP | "free and in the public domain" ([doc][usgs]) | yes | credit suggested |
| OpenStreetMap | Open Database License 1.0 ([doc][osmcopy]) | yes, with duties | credit, and share-alike for databases |
| Photos on Wikimedia Commons and Flickr | each photo has its own licence | look only | do not turn them into textures without checking |

I found no licence entry in the metadata of the city's data sets, with one exception: Parking Lot says "Public Domain" ([tested][rpark]).

### 7.2 What OpenStreetMap asks for

- The credit may stand on a start screen, on the credits page or in the menu of a game ([doc][osmattr]).
- A game world made from the data is a "Produced Work". You may give it any terms you like, but on request you must hand out the database behind it, or a way to make it again ([doc][osmfaq]).
- A changed database that you publish stays under the same licence ([doc][osmfaq]). Fewer than 100 objects taken once are not seen as "substantial" ([doc][osmsub]). The corner file alone holds 324 points and 354 lines, so the duties apply.
- **So keep two separate files:** one with city data, one with OpenStreetMap data, and put the second one into the public repository with the licence note. Do not mix them into one table. The corner files are already split this way. Shops, addresses and all names except street names are removed from the second file.

### 7.3 Credit text, ready to paste

```text
Map data
Buildings, streets, sidewalks, trees, signs and landmark data: NYC Open Data, City of New York
(Office of Technology and Innovation, Department of City Planning, Department of Transportation,
Department of Parks and Recreation, Department of Environmental Protection, Landmarks Preservation
Commission), data as of December 2026. The data was cut out, converted to metres, simplified and
changed for this game. The City of New York gives no warranty and has not reviewed or endorsed it.
Ground heights: New York City topobathymetric lidar 2017, New York City Department of Information
Technology and Telecommunications, distributed by the NOAA Office for Coastal Management.
Bus stops and subway entrances: Metropolitan Transportation Authority, data.ny.gov.
Street lamps, paving and small objects: © OpenStreetMap contributors, available under the
Open Database License, openstreetmap.org/copyright
```

Rows for the asset list (name, author, licence, link):

```csv
"NYC Open Data, map layers of Lower Manhattan, December 2026","City of New York","NYC Open Data, no restrictions on use","https://www.nyc.gov/opendata/get-started/FAQs"
"NYC 3-D Building Model 2014, tile DA12","City of New York, OTI","NYC Open Data, no restrictions on use","https://data.cityofnewyork.us/d/tnru-abg2"
"NYC topobathymetric lidar 2017 and bare-earth DEM","NYC DoITT, distributed by NOAA","no use restrictions stated","https://www.fisheries.noaa.gov/inport/item/64732"
"MTA bus stops and subway entrances","Metropolitan Transportation Authority","OPEN-NY Terms of Use","https://data.ny.gov/d/i9wp-a4ja"
"OpenStreetMap extract of Lower Manhattan, 2026-12-24","OpenStreetMap contributors","ODbL 1.0","https://www.openstreetmap.org/copyright"
```

### 7.4 Names, badges and buildings

- **Agencies.** "NYC is a trademark and service mark of the City of New York" ([doc][nycterms]). The city licenses the marks of its police, fire and taxi agencies ([doc][tourism]), and a court has backed its police and fire marks ([web][bloomberg]). Invent all of these names, badges and colours.
- **Buildings.** US copyright covers architectural works created on or after 1 December 1990 ([doc][circ41]). For such buildings the law allows "pictures, paintings, photographs, or other pictorial representations" if they are visible from a public place ([web, text of the law][usc120]). It does not name 3-D models. I found no ruling on game models, and the law of other countries can differ. The safe rule: **copy façades built before 1931, and design everything newer yourself.** Works published before 1931 are free in the USA ([web][cornell]).
- **Bridges.** The Copyright Office "will refuse to register bridges" ([doc][circ41]), and this one opened in 1883.
- **Art on walls.** The painted wall by Richard Haas on the substation at Peck Slip (1978, repainted later) is a protected work ([web][haas1], [web][haas2]). By its position it is not in view from the chosen corner. Do not build it.
- **Shops.** The corner house is the former "Bridge Cafe". It has been closed since 2012, a series was filmed there in 2024 under another name, and a return under the old name was announced ([web][tribeca]). Use an invented name and sign.

## 8. The corner: Water Street and Dover Street

### 8.1 Position

| | Latitude | Longitude | Local metres (east, north) |
|---|---|---|---|
| **Centre of the 60 × 60 m play square** | **40.708710** | **-74.000917** | -12, -8 |
| Middle of the crossing | 40.708800 | -74.000858 | -7, +2 |
| Zero point of all local files | 40.708782 | -74.000775 | 0, 0 (EPSG:2263: 984,035.14 E, 197,504.89 N ft) |
| Corners of the square | 40.708440 to 40.708980 | -74.001272 to -74.000562 | -42 to +18, -38 to +22 |

The square lies 12 m west and 8 m south of the zero point on purpose. Around the zero point itself, 1,583 of 3,600 m² are covered by ramps, and only 9 houses touch the square. After the shift only 667 m² are covered and 14 houses touch it. 792 m² of road outside the ramps and 357 m² of sidewalk remain ([tested][rroad]).

### 8.2 Why this corner

I measured from the middle of each crossing what closes the view within 60 m, in degrees of a full circle ([tested][rbf]):

| Crossing | Old façades (before 1931) | 1931 to 1990 | After 1990 | Bridge or ramp | Open further than 60 m | Verdict |
|---|---|---|---|---|---|---|
| **Water × Dover** | 78 | 0 | 46 | 181 | 56 | **first choice** |
| Front × Dover | 96 | 2 | 59 | 182 | 22 | the house of 2010 and the bare back of a power substation dominate |
| Front × Beekman | 195 | 78 | 28 | 0 | 59 | second choice; many real shops, and 8 Spruce Street (built 2011, memory) stands 25 degrees high above the roofs |
| Water × Beekman | 204 | 6 | 2 | 0 | 148 | beautiful, but open to the towers |
| Water × Peck Slip | 105 | 78 | 24 | 0 | 153 | wide square, 36 to 50 m; empty lot; One World Trade Center in view |
| Front × Peck Slip | 132 | 86 | 36 | 38 | 69 | the protected Haas mural, houses of 2004 and 2017 |
| South × Fulton | 68 | 76 | 0 | 165 | 52 | Schermerhorn Row is fine, but the branded market and Pier 17 stand beside it |

The reasons for Water × Dover:

1. **It is a room.** The bridge closes the north and the east, and the narrow street closes the rest. The camera sees far in only a few narrow gaps, so little distant city must be finished.
2. **It needs few façades.** About ten old houses need final quality. The other half of the circle is steel and stone made of repeated parts.
3. **Rain works here.** Water runs down Dover Street past the corner, drips from the edge of the ramp, and mirrors lamps on stone blocks and on asphalt next to each other.
4. **It says New York at once.** Fire escapes, cast-iron shopfronts, the brown steel deck overhead and the Gothic bridge tower are in one picture.
5. **The car has a real round trip.** Water, Dover, Front and Peck Slip form a one-way loop of about 320 m with right turns only (8.3).
6. **It is legally simple.** The façades to copy date from about 1793 to 1896, and the bridge opened in 1883. Only two houses in the square and one at its edge need a new design.

Against Water × Peck Slip also speaks the empty lot at 250 Water Street: a 27-storey tower is planned there, and work is expected to begin this winter ([web][w250a], [web][w250b]).

### 8.3 Streets

Widths are measured between the city's kerb lines and house walls. They agree with the city's own width field within half a metre ([tested][rcurb]).

| Street | Direction | Kerb to kerb | Wall to wall | Sidewalks | Surface | Speed limit |
|---|---|---|---|---|---|---|
| **Water Street**, Peck Slip to Dover, 105 m | one way to the north-east (azimuth 57) | 6.52 m, one lane and one parking lane | 12.97 m | 4.0 m north-west side, 2.5 m south-east side | Belgian block; the last metres before the crossing are asphalt | 20 mph |
| **Dover Street**, Water to Front, 58 m | one way to the south-east (azimuth 147) | 5.96 m, shared with bicycles | open to the bridge | 2.7 m on the house side | asphalt | 20 mph |
| Dover Street, Pearl to Water, 106 m | one way to the south-east | 7.98 m | open to the bridge | | asphalt | 20 mph |
| Front Street, Dover to Peck Slip | one way to the south-west | 8.19 m | 14.77 m | | Belgian block | 20 mph |

- The Belgian block of Water Street is confirmed by the landmark report ("Water Street is paved with Belgian blocks", [doc][lp1646]), by OpenStreetMap (`surface=sett`, [tested][osmmap]) and by a photo ([web][ph059]).
- The one-way loop Water, Dover, Front, Peck Slip agrees in the centre lines and in OpenStreetMap ([tested][rcscl]).
- Inside the square the car has 41 m of Water Street and 73 m of Dover Street ([tested][rcscl]). **The round trip leaves the square.** Everything the camera can reach must be finished, so close both streets at the edge of the square for M1, for example with a street barrier or a parked truck. Open the loop later.
- None of these streets is a truck route. South Street and Pearl Street are ([tested][rtruck]).
- The nearest bus stops are 105 m away on Pearl Street, and the nearest subway entrance is 453 m away ([tested][rbus]).

### 8.4 Ground and flow of water

Heights are NAVD88 metres from the 1 ft terrain model ([tested][noaadem]).

| Place | Height | Distance from the crossing |
|---|---|---|
| Dover Street at Pearl Street | 6.80 m | about 106 m |
| Crossing of Water and Dover | 2.83 m | 0 |
| Dover Street at Front Street | 1.67 m | about 60 m |
| Water Street at Peck Slip | 1.98 m | about 105 m |

Dover Street falls by about 4 % towards the crossing and by 2 % after it. Water Street falls away to the south-west by less than 1 %. **So the main stream runs down the kerbs of Dover Street, splits at the crossing, and leaves towards Front Street.** One drain lies at 17.4 m west and 6.2 m north of the zero point ([tested][rdrain]).

### 8.5 Houses

Heights come from the footprints, dates and materials from the landmark database and the two reports, positions from the plan. "W" and "S" are metres from the zero point. Notes marked "photo" are what I saw in the pictures listed in 8.11.

**South-east side of Water Street, from the corner towards Peck Slip**

| `BIN` | Address | Height, storeys | Date | What it looks like | Ground |
|---|---|---|---|---|---|
| **1082487** | 279 Water / 14 Dover, the corner itself; middle at W 7, S 11 | 10.9 m, 3 | 1801; outside of 1888 | the only wooden house left in the district. Painted dark red boards, fine wooden window heads, a corbelled wooden cornice above the ground floor, a recessed corner door behind a fluted iron column, a black panelled roof cornice. Only 97 m² | 2.7 m |
| 1001386 | 277 Water | 16.6 m, 5 | 1881, Giblin & Lyons | red brick, iron shopfront with panelled square columns, moulded stone window heads, sashes of six over six panes, brick cornice with dentils, fire escape | 2.4 m |
| 1001385 | 275 Water | 31.8 m, 8 | 1896, J. M. Farnsworth | cream iron and pressed-metal front with six bays, rich panels between the floors, deep sheet-metal cornice, zigzag fire escape. The tallest house in the row | 2.4 m |
| 1001384 | 273 Water, Captain Joseph Rose House | 14.6 m, 4 | before 1793 | red brick in Flemish bond, splayed brownstone window heads, stone bands between the floors; slate roof with two dormers and arched doors (photo) | 2.1 m |
| 1078986 | 271 Water | 17.1 m, 5 | 1875, Marc Eidlitz | dark red brick, iron shopfront, brick cornice with dentils | 2.4 m |
| 1001383 | 269 Water | 4.5 m, 1 | about 1950 | plain brick garage with a roller door; good place for our own garage | 2.4 m |
| **1090880** | 267.5 Water, just at the edge of the square | 16.5 m | **2017** | narrow new house: **replace with our own design** | 2.4 m |

**Dover Street, from the corner towards Front Street**

| `BIN` | Address | Height, storeys | Date | What it looks like | Ground |
|---|---|---|---|---|---|
| 1079141 | 16 Dover | 16.3 m, 5 | by 1827 | Greek Revival, brick in Flemish bond, granite piers with Tuscan capitals, iron beam with rosettes above the shopfront | 2.4 m |
| **1088490** | 18–22 Dover / 254 Front | 28.2 m, 8 | **2010** | new house: **replace with our own design of the same size.** It fills 12 degrees of the view from the crossing | 1.5 m |

**North-west side of Water Street, from the corner towards Peck Slip**

| `BIN` | Address | Height, storeys | Date | What it looks like | Ground |
|---|---|---|---|---|---|
| none | Fishbridge Garden | | | small garden (579 m²) with trees, benches, picnic table and iron fence (photo) | 3 to 5 m |
| **1086078** | 276 Water | 22.9 m, 6 | **2008** | new house: **replace with our own design of the same size.** It fills 33 degrees of the view | 3.4 m |
| 1001358 | 274 Water | 19.1 m, 5 | 1867 | Italianate warehouse, dark red brick with light joints, grey stone window heads, cream sashes of six over six, black bracketed cornice (photo); bluestone flags and Belgian block in front | 3.4 m |
| 1001359 | 272 Water | 25.5 m, 7 | 1867 | twin of 274, painted red, with black sheet-metal window heads and sills that stand out from the wall (photo) | 3.1 m |
| 1001360 | 270 Water | 19.5 m, 5 | 1836–40 | Greek Revival, orange-red brick, grey stone window heads, black fire escape in the middle, wooden water tank on the roof (photo) | 3.1 m |
| 1001361 | 268 Water | 10.3 m, 3 | 1823–24 | small Federal house, Flemish bond | 2.7 m |
| 1001362 | 264–266 Water | 28.9 m, 7 | 1885–86 | large brown-red warehouse with green metal cornice and green tie plates (photo) | 2.7 m |

Sources: [landmark database][rlpc], [footprints][rbf], [PLUTO][rpluto] (all tested), [report LP-00948][lp948] for the south-east side and Dover Street, [report LP-01646][lp1646] for the north-west side (both doc). The report says that the original roof of number 273 burned in 1904, so the roof seen today was rebuilt later.

### 8.6 Bridge and ramp

| Part | Position and size | Source |
|---|---|---|
| Low ramp (exit 2 of the FDR Drive) | runs beside Dover Street, not over its lanes. Inside the square it covers only 54 m² at the edge of the road, and the centre line of Dover Street stays 4 to 11 m away from it. Road surface 7.2 to 8.8 m NAVD88 over ground at 2.6 to 3.3 m, so 3.9 to 6.3 m above the street. Brown painted steel side beam, grey guard rail, plain modern lamps, a ONE WAY sign on the beam | [tested][rtrans], photo [web][phramp] |
| Main deck | nearest point 19.8 m away, 27.7 to 28.4 m NAVD88, about 25 m above the street. Brown steel lattice, two trusses above the road | [tested][rtrans], photo [web][phramp] |
| What they cover | from about 1.8 m eye height at the crossing: azimuth 320 over north to 130 degrees, up to 50 degrees high | [tested][copc] |
| Granite anchorage | 27 m north of the zero point, partly hidden behind the ramp | [tested][osmmap] |
| Arch block beside it ("Arch Block A") | two arches side by side in a face 22.1 m long, between (-41, 70) and (-26, 54) in local metres, so 60 to 80 m from the crossing. Three levels, red brick infill, granite arch stones, piers and bands, bluestone sills, wooden shutters, joints of 1/4 inch | position [tested][osmmap], look [doc][lpcbridge] |
| Manhattan tower | 266 m away at azimuth 129, top at 82.9 m, about 16 degrees high. Its two pointed arches are clearly visible from the corner | [tested][osmmap], photo [web][phramp] |

The data gives the top of the ramp, not its underside. Estimate the depth of the beam from the photo, about 1.2 to 1.5 m (my judgement). The height limits in OpenStreetMap near the corner (11 ft) are for traffic on the ramps, not under them ([tested][osmmap]).

**Exact measures of the arch block.** Pages 26 to 29 of the city's repair document of 2018 are drawings with written sizes ([doc][lpcbridge]). Page 26 is the side towards Dover Street. I converted the sizes to metres:

| Part of each arch | Size |
|---|---|
| Street level: three door openings | side 1.83 m wide, middle 1.98 m wide, all 3.04 m high, granite posts of 0.81 m between them |
| Middle level: three windows | side 1.37 × 2.36 m, middle 1.52 × 2.62 m, wall of 1.27 m between them, sill 5.33 m above the first floor |
| Upper level: three windows | side 1.17 × 2.06 m, middle 1.52 × 3.10 m, wall of 1.07 m between them, sill 9.75 m above the first floor |
| Heights from floor to floor | 4.75 m and 4.66 m; the first floor is at "EL. 22.5'" (6.86 m) |
| Brick arches over doors and windows | 0.41 m and 0.30 m high; stone sills 0.19 m high |
| Arch opening, measured by me on the drawing | 9.1 m wide, crown 14.2 m above the first floor, arch centres 11.7 m apart, pier between them 2.5 m, top of the balustrade 19.3 to 20.1 m above the first floor; about ±0.2 m |

The document does not name the zero level of its heights. I compared its ground line with the terrain model at the foot of the wall: at three places they differ by 0.1 to 0.4 m, so treat the heights as NAVD88 ([tested][noaadem]). It does not show the ramp beside Dover Street.

### 8.7 Small objects

Positions are metres east (E), west (W), north (N) or south (S) of the zero point.

| Object | Position | Source |
|---|---|---|
| Lamp 1 | W 4.8, S 5.3, at the corner house | [tested][osmmap] |
| Lamp 2 | W 28.5, S 16.6, south-east side of Water Street | [tested][osmmap] |
| STOP sign, 30 × 30 inches, with ONE WAY arrow 36 × 12 inches | W 14.1, S 2.1 on Water Street | [tested][rsigns], position [tested][osmmap] |
| Street name signs "DOVER ST" and "WATER ST", 30 × 9 inches, with the line "South Street Seaport Historic District", on a lamp post | at the crossing, south-east corner | [tested][rsigns] |
| "NO STANDING ANYTIME", 18 × 12 inches | W 16, 0; E 5, S 29; W 27, S 16 | [tested][rsigns] |
| "NO PARKING", broom symbol, "TUESDAY FRIDAY 11:30AM-1PM" | W 1, S 8; E 12, S 29 | [tested][rsigns] |
| Give-way sign | E 5.8, N 7.6 | [tested][osmmap] |
| Marked crossing over Water Street | W 12.3, S 0.9 | [tested][osmmap] |
| Dropped kerbs with tactile paving | W 15.6, N 1.6 and W 9.2, S 3.1 | [tested][osmmap] |
| Hydrants | W 27.2, N 15.1 and W 13.4, S 6.2 | [tested][rhyd] |
| Drain | W 17.4, N 6.2 | [tested][rdrain] |
| Three Japanese zelkovas, trunk 6 inches | E 6.2, S 24.3; E 9.3, S 29.7; E 12.1, S 34.7 | [tested][rtree] |
| Kentucky coffeetree, trunk 3 inches | W 32.1, S 20.9 | [tested][rtree] |
| Toll gantry with cameras | E 35, S 23, outside the square; invent the design | [tested][osmmap] |

There is no traffic signal, litter basket, bicycle rack, bench or parking meter in the square ([tested][osmmap]). In December the trees have no leaves (photo [web][phdec]).

### 8.8 Paving

| Part | Measure | Source |
|---|---|---|
| Granite block | 9 to 10.5 in long, 4 to 4.5 in wide, 4 to 5 in deep (23–27 × 10–11 × 10–13 cm), grey granite | [doc][ddc1] |
| Pattern | straight rows at right angles to the street, joints offset by at least 3 in, joints up to 1/2 in wide | [doc][ddc2] |
| Roughness | dents in a stone up to 3/8 in; height differences up to 1/2 in under a 10 ft rule | [doc][ddc1], [doc][ddc2] |
| Kerb | granite, 5 or 6 in wide, pieces of 4 to 12 ft, upper front edge rounded to a radius of 1 in | [doc][ddc1] |

These are the city's rules for new work. The old street is rougher. That is good for puddles.

### 8.9 Light

| Item | Value | Source |
|---|---|---|
| Colour that the city specifies for all lamps | 3000 K, LED | [doc][sdml] |
| Average on a small street | 0.8 to 1.0 foot-candle, 8.6 to 10.8 lux | [doc][sdml] |
| Average on a crossing of two small streets | 1.5 foot-candles, 16 lux | [doc][sdml] |
| Average under elevated structures | 2.0 foot-candles, 21.5 lux | [doc][sdml] |
| Average on sidewalks | 0.6 to 0.8 foot-candle, 6.5 to 8.6 lux | [doc][sdml] |
| Evenness, average to minimum | 4 : 1 | [doc][sdml] |
| Type M pole | 27 ft 7 in high (8.4 m), lamp at about 25 ft (7.6 m), arm 10 ft (3 m), hanging "Teardrop" lamp up to 150 W | [doc][sdml] |
| Bishop's Crook pole | 26 ft 3 in high (8.0 m), black iron, "Teardrop" lamp up to 100 W | [doc][sdml] |

The photos show black poles with a long level arm, a scroll under it and a hanging bell-shaped lamp. That fits Type M (my judgement). The manual gives watts, not lumens. So set the lumens in the level until the average on the road reaches the lux values above. The ramp carries modern grey lamps of another kind, a welcome second light colour.

### 8.10 What is seen in the distance

I computed these views from footprints within 3 km and checked them against photos where a link is given ([tested][rtall]).

| Direction | What | In the game |
|---|---|---|
| Down Water Street to the south-west, azimuth 232 to 250 | 199 Water Street (135 m high, 333 m away), 127 John Street (127 m), 180 Water Street (104 m), behind them the tip of 70 Pine Street (249 m at the roof, 1932); photo [web][phsw] | plain window grids at night; own shapes for 199, 127 and 180; a stepped old tower with a spire for 70 Pine |
| Up Dover Street to the north-west | 375 Pearl Street (172 m slab, 196 m away), the Municipal Building (168 m, 1914), a thin strip of 8 Spruce Street (at most 6 degrees) | own slab; the Municipal Building may be copied; own tower for 8 Spruce |
| Down Dover Street to the south-east | bridge tower, then the river and the low lights of Brooklyn under the viaducts | tower at final quality, the rest as lights in the rain |
| East, under the deck | brick towers of the Alfred E. Smith Houses, 45 m high, 128 to 195 m away | plain brick towers with lit windows |

One World Trade Center cannot be seen from any of six points that I tested around the crossing. In rain at night the far towers shrink to rows of blurred windows, so simple shapes are enough. Towers of 1931 to 1990 are older than the US protection for buildings, but simple shapes of our own avoid every question.

### 8.11 Reference photos

**The place** (all on Wikimedia Commons; the licence is that of the photo, so use them only to look)

| Photo | Date | Licence | Shows |
|---|---|---|---|
| [Brooklyn Bridge April 2022 002][phramp] | 2022-04-27 | CC BY-SA 4.0 | view from the corner: red wooden house, scroll lamp, low ramp, deck and bridge tower |
| [Lower Manhattan December 2025 034][phdec] | 2025-12-13 | CC BY 4.0 | Water Street towards the bridge, winter, bare trees, fire escapes, scroll lamp |
| [Water Street in Lower Manhattan][ph279] | 2021-09-10 | CC BY-SA 4.0 | numbers 279, 277, 275 and 273 |
| [Water Street Lower Manhattan 002][ph270] | 2022-04-27 | CC BY-SA 4.0 | numbers 270 and 272 |
| [Lower Manhattan January 2023 021][ph274] | 2023-01-17 | CC BY-SA 4.0 | numbers 270 to 276 |
| [Lower Manhattan September 2022 003][phsw] | 2022-09-01 | CC BY-SA 4.0 | down Water Street to the towers |
| [Fishbridge Gardens 2023][phfish] | 2023-05-25 | CC BY-SA 4.0 | the garden on the north-west corner |
| [WTM by official-ly cool 059][ph059] | not confirmed | not confirmed (Commons refused my last requests with HTTP 429), see the page | stone blocks, STOP sign and ramp |

**The hour and the weather** (I read titles, dates and licences, but did not judge the pictures; none shows this very corner)

| Photo | Date | Licence |
|---|---|---|
| [Rainy evening on Stone Street, Financial District][fl1] | 2015-12-23 | all rights reserved |
| [Rainy night, cobblestones in SoHo][fl2] | 2015-01-03 | CC BY 2.0 |
| [Rainy night on the Lower East Side][fl3] | 2016-02-23 | CC BY 2.0 |
| [Rainy Manhattan night][fl4] | 2011-04-13 | all rights reserved |
| [Wet bricks at night][fl5], place not named | 2010-03-28 | all rights reserved |

### 8.12 The real place is changing

- The city opened more of the space under the bridge ("The Arches") in June 2025 and set aside 50 million dollars for it ([doc][arches]).
- The project plans two-way protected bicycle lanes on Dover Street ([web][goldman]). I found no date. On 22 August 2026 the city put up signs that let bicycles use the full lane of Dover Street, so at that time the lane was still shared ([tested][rsigns]).
- Decide on one state of the street, for example "winter 2025/26", and write it down. Then no later change makes the corner wrong.

## 9. Open points

1. The height of the ramp's underside is not in any data set, and not in the city's repair document of 2018 either.
2. No official data shows the lamps. Their type comes from photos and the manual.
3. No photo of this exact corner at night in the rain was found.
4. Nobody has confirmed how a court would treat a 3-D game model of a building newer than 1990, in the USA or elsewhere. The rule in 7.4 avoids the question.
5. The official lamp drawings (edition 2026, 291 pages, 102.7 MB) were above my download limit: [NYC DOT street lighting standard drawings][lampdraw]. I read only the index, through partial requests ([tested][lampdraw]). **The Type M pole is drawing LP-024 on pages 44 and 45**; arms start on page 75, lamps on page 85, foundations on page 94. Download the file once and open these pages before you model the lamp. The file is encrypted, but it opens without a password.
6. The ground floors of 275 and 277 Water Street have been altered. Their present state needs a look at more photos.
7. The conversion to Unreal axes in section 2 must be checked once on the PC with a visible test, for example: the bridge must stand north-east of the crossing.

## 10. What to do next

1. Copy `corner_dover_water_local_m.json` (438 KB) and `corner_dover_water_ground_1m.json` (402 KB) into the repository as cleaned city data, with the credit rows of 7.3. They contain no names of owners. The raw files stay out of the repository.
2. Copy `corner_dover_water_osm_local_m.json` (143 KB) beside them as a file of its own. It holds lamps, crossings, bollards, kerb ramps and paving, and it names its licence inside. Keep that note.
3. Build ground and streets from the terrain grid and the roadbed and sidewalk outlines. Add the kerb as a constant step.
4. Model the wooden corner house, 277, 275, 273 and 16 Dover Street first. They fill the main picture.
5. Build the ramp and the deck from repeated steel parts, and check them against the lidar points. Build the arch block from the measures in 8.6.
6. Load the lamp drawings once (9, point 5) and model the Type M lamp to size. It is the main light of the scene.
7. Design the three new houses and all shop signs yourself.

[3ddgn]: https://s-media.nyc.gov/agencies/oti/DA_Wise_DGN.zip
[3dgml]: https://s-media.nyc.gov/agencies/oti/DA_WISE_GML.zip
[3dmp]: https://s-media.nyc.gov/agencies/oti/DA_WISE_Multipatch.zip
[arches]: https://www.nyc.gov/mayors-office/news/2025/06/mayor-adams-invests-50-million-further-revitalize-the-arches-public-space-manhattan-side
[bloomberg]: https://news.bloomberglaw.com/ip-law/new-york-city-wins-trademark-battle-over-nypd-merchandise-sales
[circ41]: https://www.copyright.gov/circs/circ41.pdf
[copc]: https://noaa-nos-coastal-lidar-pds.s3.us-east-1.amazonaws.com/laz/geoid18/9306/20170504_982197.copc.laz
[cornell]: https://guides.library.cornell.edu/copyright/publicdomain
[curbz]: https://services6.arcgis.com/yG5s3afENB5iO9fj/arcgis/rest/services/Curb_2022/FeatureServer/4
[ddc1]: https://www.nyc.gov/assets/ddc/downloads/publications/infrastructure/Standard%20Highway%20Specs%20August%201%202015%20Vol%201.pdf
[ddc2]: https://www.nyc.gov/assets/ddc/downloads/publications/infrastructure/Standard%20Highway%20Specs%20August%201%202015%20Vol%202.pdf
[dep]: https://elevation.nationalmap.gov/arcgis/rest/services/3DEPElevation/ImageServer
[epsg]: https://spatialreference.org/ref/epsg/2263/
[faq]: https://www.nyc.gov/opendata/get-started/FAQs
[fl1]: https://www.flickr.com/photos/97845880@N08/23642323730/
[fl2]: https://www.flickr.com/photos/stevenpisano/15568729034
[fl3]: https://www.flickr.com/photos/stevenpisano/26305003116
[fl4]: https://www.flickr.com/photos/dickmann/5645796947
[fl5]: https://www.flickr.com/photos/nebbes61/4468534853
[goldman]: https://goldman.house.gov/media/press-releases/schumer-gillibrand-and-goldman-deliver-2-million-federal-reconnecting
[haas1]: https://culturenow.org/site/mural-on-con-ed-substation
[haas2]: https://untappedcities.com/2023/04/20/richard-haas-murals-nyc/
[lampdraw]: https://www.nyc.gov/html/dot/downloads/pdf/nycdot-street-lighting-standard-drawings.pdf
[law]: https://nyc-laws.readthedocs.io/en/latest/nycadmincode/t23/c05/
[laz1]: https://finder.nyc.gov/LiDAR/2017/NYC_2017_LiDAR_Suite/LiDAR_point_clouds/Classified/TopoBathymetric_Classified_LAZ/982195.laz
[laz2]: https://finder.nyc.gov/LiDAR/2017/NYC_2017_LiDAR_Suite/LiDAR_point_clouds/Classified/TopoBathymetric_Classified_LAZ/982197.laz
[lp1646]: http://s-media.nyc.gov/agencies/lpc/lp/1646.pdf
[lp948]: http://s-media.nyc.gov/agencies/lpc/lp/0948.pdf
[lp98]: http://s-media.nyc.gov/agencies/lpc/lp/0098.pdf
[lpcbridge]: https://www.nyc.gov/assets/lpc/downloads/pdf/presentation-materials/20180710/Brooklyn%20Bridge.pdf
[md3d]: https://raw.githubusercontent.com/CityOfNewYork/nyc-geo-metadata/master/Metadata/Metadata_3DBuildingModel.md
[mdbf]: https://raw.githubusercontent.com/CityOfNewYork/nyc-geo-metadata/master/Metadata/Metadata_BuildingFootprints.md
[mdcscl]: https://raw.githubusercontent.com/CityOfNewYork/nyc-geo-metadata/master/Metadata/Metadata_StreetCenterline.md
[noaa]: https://www.fisheries.noaa.gov/inport/item/64732
[noaadem]: https://noaa-nos-coastal-lidar-pds.s3.us-east-1.amazonaws.com/dem/NYC_topobathy_BE_DEM_2017_9307/NYC_topobathy_BE_DEM_2017_m9307_EPSG-6539.vrt
[nycterms]: https://www.nyc.gov/main/terms-of-use
[nysdem]: https://elevation.its.ny.gov/arcgis/rest/services/NYC_TopoBathymetric_2017_1_meter/ImageServer
[openny]: https://data.ny.gov/download/77gx-ii52/application%2Fpdf
[opmail]: https://maps.mail.ru/osm/tools/overpass/api/interpreter
[osmapi]: https://wiki.openstreetmap.org/wiki/API_v0.6
[osmattr]: https://osmfoundation.org/wiki/Licence/Attribution_Guidelines
[osmcap]: https://api.openstreetmap.org/api/0.6/capabilities
[osmcopy]: https://www.openstreetmap.org/copyright
[osmfaq]: https://osmfoundation.org/wiki/Licence/Licence_and_Legal_FAQ
[osmmap]: https://api.openstreetmap.org/api/0.6/map?bbox=-74.0085,40.7035,-73.9960,40.7130
[osmpol]: https://operations.osmfoundation.org/policies/api/
[osmsub]: https://osmfoundation.org/wiki/Licence/Community_Guidelines/Substantial_-_Guideline
[ph059]: https://commons.wikimedia.org/wiki/File:WTM_by_official-ly_cool_059.JPG
[ph270]: https://commons.wikimedia.org/wiki/File:Water_Street_Lower_Manhattan_002.jpg
[ph274]: https://commons.wikimedia.org/wiki/File:Lower_Manhattan_January_2023_021.jpg
[ph279]: https://commons.wikimedia.org/wiki/File:Water_Street_in_Lower_Manhattan.jpg
[phdec]: https://commons.wikimedia.org/wiki/File:Lower_Manhattan_December_2025_034.jpg
[phfish]: https://commons.wikimedia.org/wiki/File:Fishbridge_Gardens_2023_jeh.jpg
[phramp]: https://commons.wikimedia.org/wiki/File:Brooklyn_Bridge_April_2022_002.jpg
[phsw]: https://commons.wikimedia.org/wiki/File:Lower_Manhattan_September_2022_003.jpg
[plani]: https://raw.githubusercontent.com/CityOfNewYork/nyc-planimetrics/master/Capture_Rules.md
[pluto]: https://s-media.nyc.gov/agencies/dcp/assets/files/pdf/data-tools/bytes/pluto_readme.pdf
[rbf]: https://data.cityofnewyork.us/d/5zhs-2jue
[rbus]: https://data.ny.gov/d/2ucp-7wg5
[rcscl]: https://data.cityofnewyork.us/d/inkn-q76z
[rcurb]: https://data.cityofnewyork.us/d/5xvt-8cbk
[rdrain]: https://data.cityofnewyork.us/d/2w2g-fk3i
[rhd]: https://data.cityofnewyork.us/d/skyk-mpzq
[rhyd]: https://data.cityofnewyork.us/d/5bgh-vtsn
[rlpc]: https://data.cityofnewyork.us/d/gpmc-yuvp
[rpark]: https://data.cityofnewyork.us/d/7cgt-uhhz
[rpluto]: https://data.cityofnewyork.us/d/64uk-42ks
[rroad]: https://data.cityofnewyork.us/d/i36f-5ih7
[rsigns]: https://data.cityofnewyork.us/d/qt6m-xctn
[rtall]: https://data.cityofnewyork.us/d/5zhs-2jue
[rtrans]: https://data.cityofnewyork.us/d/r9cu-9r7b
[rtree]: https://data.cityofnewyork.us/d/hn5i-inap
[rtruck]: https://data.cityofnewyork.us/d/jjja-shxy
[sdmm]: https://www.nycstreetdesign.info/sites/default/files/2020-03/Materials_SDM_v3_2020_0.pdf
[sdml]: https://www.nycstreetdesign.info/sites/default/files/2020-03/Lighting_SDM_v3_2020_0.pdf
[slowzone]: https://www.nyc.gov/html/dot/html/pr2025/nyc-dot-regional-slow-zones.shtml
[socend]: https://dev.socrata.com/docs/endpoints.html
[soclimit]: https://dev.socrata.com/docs/queries/limit.html
[soctoken]: https://dev.socrata.com/docs/app-tokens.html
[tourism]: https://business.nyctourism.com/licensing
[tribeca]: https://tribecacitizen.com/tag/bridge-cafe
[uegeo]: https://dev.epicgames.com/documentation/en-us/unreal-engine/georeferencing-a-level-in-unreal-engine?application_version=5.9
[usc120]: https://www.law.cornell.edu/uscode/text/17/120
[usgs]: https://www.usgs.gov/faqs/what-are-terms-uselicensing-map-services-and-data-national-map
[v3]: https://data.cityofnewyork.us/api/v3/views/5zhs-2jue/query.geojson
[w250a]: https://tribecacitizen.com/2026/05/15/250-water-plans-could-break-ground-this-winter/
[w250b]: https://www.cityrealty.com/nyc/financial-district/250-water-street/181732
