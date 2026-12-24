# Ocean Drive, Miami Beach: open map data and the first finished block

Checked on 24 December 2026. The area is latitude 25.7735 to 25.7885 and longitude -80.1335 to -80.1275. It holds Ocean Drive from 5th Street to 15th Street, the park, the beach and the first rows of houses behind.

## 1. Short answer

1. **Block.** Build the fronts of 1420, 1424 and 1430 Ocean Drive, the street in front of them and the park opposite. The centre of a 60 x 60 m square is latitude 25.786104, longitude -80.129532.
2. **Shape of the block.** The beach wall stands 61 to 66 m east of the middle of the street, so a 60 x 60 m square cannot hold both the hotels and the wall. Use 48 m along the street and 81 m across it (3,888 m², nearly the same area). Its centre is latitude 25.786054, longitude -80.129354. All three fronts, the whole street, 35 palms and trees, the wall and its opening to the beach lie inside.
3. **Street today.** Between the kerbs there are 11.5 m: a 2.7 m valet and parking lane on the hotel side, one southbound lane of 4.15 m, a 1.2 m buffer with black rubber separators, a green two-way bicycle lane of about 2.6 m and a concrete gutter. The east sidewalk is 3.1 m wide, the west one 4.5 m up to the porches.
4. **Data.** Everything was tested and downloaded: 59 files, 24.6 MB. The laser scan of 2021 gives every height, palm, lamp and wall position to about 10 cm. Ready-made files in the local frame of the block are in `mapdata/miami/derived/`.
5. **Rights to the data.** Data made by federal agencies of the United States is free to use. Florida's public records, which include county and city map layers, are not under copyright unless the legislature allows it. OpenStreetMap needs a credit and has a share-alike rule for databases, so use it for checking and not as a source of game geometry.
6. **Names.** All hotel names, letters and the hotel emblem in one porch wall have to be replaced. The three buildings date from 1938 to 1941 and are not protected as architecture in the United States. The lifeguard towers and some rooftop additions are newer; design your own.
7. **Open risk.** The layout of the street may change. A court confirmed on 16 December 2026 that the city needs the county's approval to close or rebuild it, and the street is closed to cars from 24 December 2026 to 18 January 2027. Fix the scene to the layout of 2025 and 2026 described here.

## 2. How to read this file

Every fact ends with a source and a tag.

| Tag | Meaning |
|---|---|
| doc | Read on the official page of the owner of the data or rule (for Unreal: the documentation for 5.9) |
| web | Read on another page |
| tested | I sent the request or measured it in the downloaded data |
| memory | My own knowledge, not confirmed |

**Heights** are metres above NAVD88, the American height zero, unless the text says "above the sidewalk". In the laser scan of 2021 the middle of the street is at 1.81 m and the sidewalk in front of the hotels at 1.89 m. The scan of 2024 reads about 4 cm higher (tested).

**Local frame of the block.** The origin is the highest line of the street in front of the middle hotel, 1424 Ocean Drive: latitude 25.786114, longitude -80.129611, or 587265.71 / 2852286.05 in UTM zone 17 North (EPSG:6346).

- `along` counts metres north along the street. The street points 7.99 degrees east of true north, which is 7.61 degrees in the UTM grid.
- `across` counts metres east, towards the sea. The hotels have negative values.
- For Unreal use X = along, Y = across and Z = up, each times 100. Unreal's system is left-handed with Z up ([Epic, doc](https://dev.epicgames.com/documentation/en-us/unreal-engine/coordinate-system-and-spaces-in-unreal-engine)). North, east and up form a left-handed system, so nothing is mirrored. If you use X = east and Y = north instead, the whole street comes out mirrored.

```python
# UTM 17N metres (EPSG:6346) <-> block frame, tested
import math
OX, OY, B = 587265.71, 2852286.05, math.radians(7.61)
def to_block(x, y):
    dx, dy = x - OX, y - OY
    return dx*math.sin(B) + dy*math.cos(B), dx*math.cos(B) - dy*math.sin(B)   # along, across
def to_utm(along, across):
    return OX + along*math.sin(B) + across*math.cos(B), OY + along*math.cos(B) - across*math.sin(B)
```

## 3. Which source for what

| Need | Best source | File | Remark |
|---|---|---|---|
| Building outlines with height | County, building footprints | `raw/mdc_building_footprint_ubid_folio.geojson` | Height is in **feet** and means the highest point. Outlines lie up to 1 m off, see section 13 |
| Year, architect, style, storeys | City, historic properties | `raw/cmb_historic_properties.geojson` | Better than the county's year and floor fields |
| Exact shape of roofs, palms, lamps, wall | Laser scan 2021 (NOAA) and 2024 (USGS) | `derived/block1400_lidar_2021.laz`, `..._2024.laz` | 77 to 86 points per m² in 2021 |
| Edge of the roadway | County, edge of pavement | `raw/mdc_edge_of_pavement.geojson` | Asphalt without the concrete gutter |
| Lanes and markings | Measured here, checked with photos of 2025 and 2026 | `derived/block1400_layout.json` | No open layer shows the present markings |
| Sidewalks | OpenStreetMap lines, widths from the laser scan | `raw/osm_highways.geojson` | The county's sidewalk layer is empty here |
| Parcels | County | `raw/mdc_parcels.geojson`, `raw/mdc_parcels_appraiser.geojson` | Owner names were left out on purpose |
| Street lamps | Measured in the laser scan | `derived/block1400_lamps_2021lidar.geojson` | The county's lamp layers are empty here |
| Trees | Laser scan; county tree crowns for the larger map | `derived/block1400_palms_2021lidar.geojson`, `raw/mdc_tree_canopy_polygons.geojson` | OpenStreetMap has 266 single trees |
| Bus stops | County, scheduling system | `raw/mdc_bus_stops_hastus_2026.geojson` | There is no stop on Ocean Drive in the block |
| Beach access points | State of Florida | `raw/fdep_public_beach_access_sites.geojson` | 12 points, only roughly placed |
| Beach, dunes, water line | Laser scan; county beach and shoreline layers | `raw/mdc_beach_polygon.geojson`, `raw/mdc_shoreline.geojson` | The shoreline layer was last edited in 2018 |
| Lifeguard towers | OpenStreetMap | `raw/osm_buildings.geojson` | 7 towers; the city has no open layer |
| Ground height | USGS 1 m model; laser scan near the block | `raw/usgs_3dep_dem_1m_utm17n.tif` | |
| Aerial photo | USGS, NAIP, 11 January 2023, 0.30 m | `raw/usgs_naip_20230111_030m_north.jpg`, `..._south.jpg` | |
| City limits | County | `raw/mdc_municipality_poly.geojson` | |
| Reference photos | Wikimedia Commons | `photos/PHOTOS.csv` | 184 openly licensed photos, 52 within 130 m |

The file `mapdata/miami/SOURCES.csv` holds the exact request, size, record count, coordinate system, terms and credit line for each file.

## 4. Miami-Dade County

### Request

The county keeps its layers on ArcGIS Online. This pattern worked for every layer in the table (tested). One page holds up to 2,000 records, and `exceededTransferLimit` in the answer says that more follow.

```bash
BASE=https://services.arcgis.com/8Pc9XBTAsYuxx9Ny/arcgis/rest/services
BOX='geometry=-80.1335,25.7735,-80.1275,25.7885&geometryType=esriGeometryEnvelope&inSR=4326&spatialRel=esriSpatialRelIntersects'
FIELDS=UBID,FOLIO,ADDRESS,BLDG_HEIGHT,FLOORS,YEAR_BUILT,BLDG_TYPE      # or * for all fields
curl -sS --max-filesize 60000000 -o footprints.geojson \
  "$BASE/BuildingFootprintUBIDFolio_gdb/FeatureServer/0/query?where=1%3D1&$BOX&outFields=$FIELDS&outSR=4326&f=geojson"
# count only:  &returnCountOnly=true&f=json      next page:  &resultOffset=2000
```

The start page is <https://gis-mdc.opendata.arcgis.com>. The full list of 731 datasets is at <https://gis-mdc.opendata.arcgis.com/api/feed/dcat-us/1.1.json> (tested). The older server `gisweb.miamidade.gov` often cuts connections; repeat the request (tested).

### Layers in the area

The downloads are GeoJSON in EPSG:4326. "Stored in" is the coordinate system on the server. The local record count equals the count on the server for each layer.

| File | Layer | Records | KB | Type | Stored in | Last edit | Content |
|---|---|---|---|---|---|---|---|
| `mdc_building_footprint_2d` | [BuildingFootprint2D_gdb](https://www.arcgis.com/home/item.html?id=d511e9ebc5aa4f49a23ff5fa2fb99786) | 366 | 306 | Polygon | 3857 | 2024-09-27 | Outlines; the height field is empty here |
| `mdc_building_footprint_2d_2018` | [BuildingFootprint2D2018_gdb](https://www.arcgis.com/home/item.html?id=1871e9a5d6654c0b9b404e25ee3d8810) | 315 | 270 | Polygon | 3857 | 2025-04-02 | Outlines of 2018; the height field is empty here |
| `mdc_building_footprint_ubid_folio` | [BuildingFootprintUBIDFolio_gdb](https://www.arcgis.com/home/item.html?id=7abe7f01391b4113b05030414669fef5) | 344 | 585 | Polygon | 3857 | 2026-11-23 | Outlines with height in feet, address, parcel |
| `mdc_edge_of_pavement` | [EdgeOfPavement_gdb](https://www.arcgis.com/home/item.html?id=1b6e5f012ea24b10a4690ffa63529836) | 76 | 284 | Polyline | 3857 | 2024-09-27 | Edge of the asphalt |
| `mdc_edge_of_pavement_2019` | [EdgeOfPavement2019_gdb](https://www.arcgis.com/home/item.html?id=1e648aef7989413a9cccea7333b782f4) | 84 | 212 | Polyline | 3857 | 2024-09-27 | Older version |
| `mdc_paved_path` | [PavedPath_gdb](https://www.arcgis.com/home/item.html?id=5ee76f3de89a4510871f7943ee20a80d) | 2 | 1 | Polyline | 3857 | 2023-04-05 | Two paths |
| `mdc_parcels` | [Parcelpoly_gdb](https://www.arcgis.com/home/item.html?id=347bce97227c4b54b04a3e626b558950) | 330 | 158 | Polygon | 3857 | 2026-12-21 | Parcel outlines |
| `mdc_parcels_appraiser` | [PaParcelView_gdb](https://www.arcgis.com/home/item.html?id=ed0468f5e579464b84727a4ab614fd40) | 330 | 270 | Polygon | 3857 | 2026-12-21 | Parcels with use and size, without owners |
| `mdc_addresses` | [GeoAddress_gdb](https://www.arcgis.com/home/item.html?id=eef6b33da60d47c0964387960c840eea) | 482 | 241 | Point | 3857 | 2026-12-21 | Address points |
| `mdc_tree_canopy_polygons` | [Miami_Area_Trees](https://www.arcgis.com/home/item.html?id=873adfe6d9de42f4bff86c1f77794172) | 1,380 | 1,476 | Polygon | 2236 | 2024-04-18 | Tree crowns, cut and simplified |
| `mdc_bus_stops` | [BusStops_gdb](https://www.arcgis.com/home/item.html?id=021adadcf6854f59852ff4652ad90c11) | 14 | 7 | Point | 3857 | 2024-09-27 | Stops |
| `mdc_bus_stops_hastus_2026` | [HASTUS_BusStopIntegrationView](https://www.arcgis.com/home/item.html?id=0b7546371dc74a22aaca0a6bc5e752be) | 14 | 4 | Point | 2236 | 2026-12-23 | Stops, newest |
| `mdc_bus_shelters` | [BusShelter_gdb](https://www.arcgis.com/home/item.html?id=e9081ab3d21249bcbae04d071032b6de) | 3 | 1 | Point | 3857 | 2023-04-05 | Shelters |
| `mdc_bus_routes` | [BusRoutes](https://www.arcgis.com/home/item.html?id=5db364aa108a42228ae736671c84278f) | 3 | 4 | Polyline | 3857 | 2026-12-21 | Routes, cut |
| `mdc_beach_polygon` | [Beachpoly_gdb](https://www.arcgis.com/home/item.html?id=d0d6e6c9d47145a0b05d6621ef29d731) | 1 | 3 | Polygon | 3857 | 2018-11-13 | Beach area, cut |
| `mdc_beach_areas` | [Beach_Areas](https://www.arcgis.com/home/item.html?id=976651959a4b41d282cfa4dc709264b3) | 1 | 3 | Polygon | 3857 | 2024-04-03 | Beach area, newer, cut |
| `mdc_beach_sections` | [PROS_Beach_Inspections_View_Public](https://www.arcgis.com/home/item.html?id=a5d504ed63b54019bc99b90602be53e7) | 1 | 4 | Polygon | 2236 | 2026-11-01 | Beach section |
| `mdc_shoreline` | [Shoreline_gdb](https://www.arcgis.com/home/item.html?id=58386199cc234518822e5f34f65eb713) | 2 | 11 | Polyline | 3857 | 2018-11-13 | Shoreline |
| `mdc_water_2019` | [WaterP2019_gdb](https://www.arcgis.com/home/item.html?id=02211bf99bb74ad0a249ba16f80be130) | 1 | 3 | Polygon | 3857 | 2024-09-27 | Sea, cut |
| `mdc_contours` | [Contour_gdb](https://www.arcgis.com/home/item.html?id=5b05985da3a7424e8edef002c5f582f2) | 3 | 30 | Polyline | 3857 | 2018-11-13 | Contour lines |
| `mdc_street_network` | [StreetNetwork_gdb](https://www.arcgis.com/home/item.html?id=89fbd809c1e346c1b975d4cecc2fb5e3) | 124 | 116 | Polyline | 3857 | 2026-12-21 | Street centre lines with names and lanes |
| `mdc_bike_lanes` | [BikeLane_gdb](https://www.arcgis.com/home/item.html?id=b874dd0e2d0941a689c56f54ae72d67c) | 2 | 1 | Polyline | 3857 | 2023-04-05 | Old bicycle lanes |
| `mdc_municipal_park_boundary` | [MunicipalParkBoundary_gdb](https://www.arcgis.com/home/item.html?id=16fe02a1defa45b28bf14a29fb5f0428) | 1 | 2 | Polygon | 3857 | 2024-09-27 | Outline of the park |
| `mdc_traffic_signals` | [TrafficSignals_gdb](https://www.arcgis.com/home/item.html?id=cae65b79f0724e9faa9b5e434dd12d4a) | 30 | 7 | Point | 3857 | 2026-12-22 | Traffic lights |
| `mdc_stormwater_points` | [StormWaterPoint_gdb](https://www.arcgis.com/home/item.html?id=52d4cc9a1dff4f01b70b1cbebc6f51aa) | 73 | 71 | Point | 3857 | 2023-06-16 | Drains; none in the block |
| `mdc_stormwater_lines` | [StormWaterLine_gdb](https://www.arcgis.com/home/item.html?id=5a96a507fbc0438c80106b3fe15b297c) | 85 | 91 | Polyline | 3857 | 2023-06-16 | Drain pipes; none in the block |
| `mdc_municipality_poly` | [Municipalitypoly_gdb](https://www.arcgis.com/home/item.html?id=5ece0745e24b4617a49f2e098df8117f) | 2 | 4 | Polygon | 3857 | 2026-06-02 | City limits, cut |
| `mdc_municipality_coastal_poly` | [MunicipalityCoastalpoly_gdb](https://www.arcgis.com/home/item.html?id=bd523e71861749959a7f12c9d0388d1c) | 1 | 2 | Polygon | 3857 | 2026-05-14 | City limits with water, cut |
| `mdc_municipal_zoning` | [MunicipalZone_gdb](https://www.arcgis.com/home/item.html?id=e59b1498eaab436f927dc54198d56b5b) | 21 | 26 | Polygon | 3857 | 2026-12-21 | Zoning, cut |
| `mdc_water_fountains` | [Water_Fountains](https://www.arcgis.com/home/item.html?id=30008cdaa5a244c4af141d8362617453) | 1 | 1 | Point | 2236 | 2024-04-16 | Fountain |

The files in `raw/` cover 604 x 1,664 m, or 1.0 km². That is already enough for the larger map around the block.

`mdc_tree_canopy_polygons` was cut to the area and simplified by 0.15 m, because the full answer was 43.6 MB. The server returned 1,396 polygons and 16 of them lay outside after cutting. Files marked "cut" were also trimmed to the area.

### What to know before using them

- **Only `mdc_building_footprint_ubid_folio` has heights**, for 322 of 344 outlines. The field `HEIGHT` of the two plain footprint layers is empty in this area (tested). OpenStreetMap gives a height in metres for 120 of 371 buildings (tested).
- `BLDG_HEIGHT` is in feet and means the highest point of the building. Checks against the laser scan: 1420 Ocean Drive 52 ft = 15.85 m against 15.8 m, 1424 Ocean Drive 62.3 ft = 19.0 m against 18.7 m, 1144 Ocean Drive 102 ft = 31.1 m against 31.0 m (tested).
- The fields `FLOORS`, `YEAR_BUILT` and `ADDRESS` are partly wrong. The outline of 1424 Ocean Drive, for example, carries the address and the year of 1420. Take year, storeys, style and architect from the city's layer (tested).
- The street network marks 1400 to 1440 Ocean Drive as one-way with one lane. It still marks the 1300 block as two-way, so its traffic fields are only partly up to date (tested).
- These layers have **no records** in the area (tested): [Sidewalk_gdb](https://www.arcgis.com/home/item.html?id=3b8f8359b0aa4fc08702da57a384d6e9), [StreetLightInventory_gdb](https://www.arcgis.com/home/item.html?id=e8615e7b34d64d8e918cc15e2b2720e8), StreetLightingSpTxFixture_gdb, PavedShoulder, WideCurbLane, Beach_gdb, and the county's own historic district and historic site layers. I found no county layer for beach access points.
- The county also offers a [3D model of its buildings](https://www.arcgis.com/home/item.html?id=ab4d3a61e60c441bbfc1098d701fc991) as a file geodatabase from 2017 and 2018. It has 481,242,715 bytes. That is above the limit for this task, so I did not download or judge it (doc).
- The parcel layers and the footprint layer with parcels can also hold names and postal addresses of owners. I left these fields out; do the same.
- Survey marks help to check heights. Mark D-146 at 5th Street and Ocean Drive is at 7.25 ft NAVD88 (tested, `raw/mdc_vertical_control_points.geojson`).

### Terms

The item pages and the [terms page of the portal](https://gis-mdc.opendata.arcgis.com/pages/terms-of-use) hold only a disclaimer: the county "provides this data for use "as is"", the data is "not accurate to surveying or engineering standards" and "for illustration purposes only" (doc). There is no ban on commercial use, no explicit permission and no required credit.

Florida law closes most of this gap. An appeals court ruled in 2004 on county map data: "The issue before us is whether a county property appraiser may require prospective commercial users of the records created in his office to first enter into a licensing agreement. We conclude that he may not." (Microdecisions v. Skinner, 889 So.2d 871, [opening of the decision on Leagle, web](https://www.leagle.com/decision/20041760889so2d87111343)). The records are not under copyright because the legislature never granted that right ([Reporters Committee, web](https://reporterscommittee.org/2004/public-official-cannot-claim-copyright-government-records)). The rule covers counties, cities and districts ([Wikipedia, web](https://en.wikipedia.org/wiki/Copyright_status_of_works_by_the_government_of_Florida)). How courts outside the United States would see it is open.

Suggested credit: "Miami-Dade County, GIS open data (modified)".

## 5. City of Miami Beach

The city's 54 services are at `https://services3.arcgis.com/5KQFejGl1FEovEL6/arcgis/rest/services/` (tested). The same request pattern works. The layer number after `FeatureServer` differs, see the table.

| File | Layer | Records | KB | Type | Stored in | Last edit | Content |
|---|---|---|---|---|---|---|---|
| `cmb_historic_properties` | [Historic_Properties_Database](https://www.arcgis.com/home/item.html?id=9839b488ad8e46b6b61eeb14936bbee4) | 401 | 375 | Polygon | 3857 | 2024-05-03 | Year, architect, style, storeys |
| `cmb_historic_districts` | [Historic_Districts](https://www.arcgis.com/home/item.html?id=0207535b25dd403cb5f6d2c2e9bf3f7c) | 4 | 13 | Polygon | 3857 | 2022-03-29 | Historic districts |
| `cmb_parking_spaces_ocean_drive_east_5to11` | [ParkingPoles_WFL1](https://www.arcgis.com/home/item.html?id=95abe7323f984459b9fe324aca796eba) | 95 | 29 | Point | 3857 | 2018-01-09 | Parking spaces of 2016 |
| `cmb_parking_poles` | [ParkingPoles_WFL1/FeatureServer/1](https://www.arcgis.com/home/item.html?id=95abe7323f984459b9fe324aca796eba) | 213 | 29 | Point | 3857 | 2018-01-09 | Parking poles of 2016 |
| `cmb_lidar2007_ground_10ft_lummus` | [LIDAR2007_10F_SpotElev/FeatureServer/10](https://www.arcgis.com/home/item.html?id=2a70f65140644ea888bf97aef5f84783) | 50,165 | 8,367 | Point | 2236 | - | Ground points of 2007 every 10 ft |
| `cmb_lidar2007_ground_10ft_southpoint` | [LIDAR2007_10F_SpotElev/FeatureServer/12](https://www.arcgis.com/home/item.html?id=2a70f65140644ea888bf97aef5f84783) | 4,118 | 674 | Point | 2236 | - | Same, further south |
| `cmb_coastal_construction_control_line` | [CCCL](https://www.arcgis.com/home/item.html?id=0349ec8a4961446db94cf0b936d34e27) | 7 | 2 | Polyline | 3857 | 2023-04-28 | Building limit at the beach |
| `cmb_parcel_road_elevations` | [ElevationsCalculatorService](https://www.arcgis.com/home/item.html?id=a680d7a9316e4c9b8603be3953db83fb) | 354 | 263 | Polygon | 2236 | 2017-03-29 | Road and parcel heights |
| `cmb_garages_and_lots` | [Garage_and_Lot_Locations](https://www.arcgis.com/home/item.html?id=3386ed1b58ff45b19db2794ef3f399e9) | 6 | 4 | Polygon | 3857 | 2017-01-13 | Garages |
| `cmb_commercial_loading_zones` | [City_of_Miami_Beach_Loading_Zones_WFL1](https://www.arcgis.com/home/item.html?id=3e7647c9795f400a96497be842250be7) | 2 | 1 | Point | 3857 | 2018-10-10 | Loading zones |
| `cmb_freight_loading_zones` | [City_of_Miami_Beach_Loading_Zones_WFL1/FeatureServer/1](https://www.arcgis.com/home/item.html?id=3e7647c9795f400a96497be842250be7) | 110 | 54 | Point | 3857 | 2018-10-10 | Freight zones |
| `cmb_freight_loading_zone_spaces` | [Freight_Loading_Zone_Spaces](https://www.arcgis.com/home/item.html?id=1f48816ded23498cb199b94fe7817aa5) | 62 | 19 | Point | 3857 | 2017-01-23 | Freight spaces |
| `cmb_motorcycle_parking` | [Motorcycle_Parking_CMB_Revised_WFL1](https://www.arcgis.com/home/item.html?id=3ab1b1976d754ef2aca17fd74c726ad7) | 64 | 29 | Point | 3857 | 2018-06-08 | Motorcycle parking |

- The parking poles and parking spaces show the state of 2016, before the street was rebuilt. Do not build from them (tested).
- The city has **no** open layer for street furniture, lifeguard towers, single trees, street lamps or beach access (tested, full list of services read).
- A private account has published 7 lamp records for the area under "[Miami Beach Light Poles](https://www.arcgis.com/home/item.html?id=26cd9a7b97074f509c2ff07703129da9)". None is on Ocean Drive in the block and no licence is stated, so I did not use them (tested).
- **Terms.** None of the city's items states a licence (tested). The city's [policies page](https://www.miamibeachfl.gov/policies-disclaimers/) speaks of public records under Chapter 119 but gives no data licence (doc). The Florida ruling above applies to cities as well (web). Suggested credit: "City of Miami Beach, GIS (modified)".

## 6. State of Florida: beach access points

The layer "[Florida Public Beach Access Sites](https://www.arcgis.com/home/item.html?id=36cd5e7726d64fafad800abdfb384857)" of the Florida Department of Environmental Protection has 12 records here, one for each street from 5th to 15th Street and one at 14th Place (tested).

```
https://ca.dep.state.fl.us/arcgis/rest/services/OpenData/AQUATIC_PRESERVES/MapServer/1/query?where=1%3D1&geometry=-80.1335,25.7735,-80.1275,25.7885&geometryType=esriGeometryEnvelope&inSR=4326&spatialRel=esriSpatialRelIntersects&outFields=*&outSR=4326&f=geojson
```

The points lie on the street, not on the path through the dunes. The terms call them "a relative location reference only" and ask for "Acknowledgement of the Originator when using the data set as a source" (doc). Credit: "FDEP, Florida Coastal Management Program". The real paths through the dunes near the block are at along -57, -31 and +25 in OpenStreetMap (tested).

## 7. OpenStreetMap

### Requests

| Request | Result on 24 December 2026 |
|---|---|
| `https://api.openstreetmap.org/api/0.6/map?bbox=-80.1335,25.7735,-80.1275,25.7885` | Works: 2,528,077 bytes of XML, 197,531 bytes when compressed; 8,048 nodes, 1,181 ways, 37 relations (tested) |
| `https://overpass.openstreetmap.fr/api/interpreter` | Works: 367 building ways and 4 relations (tested) |
| `overpass-api.de`, `lz4.overpass-api.de`, `z.overpass-api.de`, `overpass.openstreetmap.ru`, `overpass.osm.jp` | No connection from here (tested) |
| `overpass.kumi.systems`, `overpass.private.coffee`, `maps.mail.ru/osm/tools/overpass` | Error 504 (tested) |
| `overpass.atownsend.org.uk` | Answers, but holds no Miami data (tested) |

The order in the box is west, south, east, north. Use the main API only for small areas like this one.

### Content

There are 371 buildings, 238 sidewalk lines, 266 single trees, 7 lifeguard towers, 3 showers and public toilets. Ocean Drive is tagged as one-way with one lane, 20 mph and a separated bicycle lane on the left. The beach wall and the street lamps are missing (tested).

### Licence

OpenStreetMap uses the Open Database License 1.0. "You are free to copy, distribute, transmit and adapt our data, as long as you credit OpenStreetMap and its contributors. If you alter or build upon our data, you may distribute the result only under the same license." ([copyright page, doc](https://www.openstreetmap.org/copyright))

- For games the credit may stand "by a splash screen on application startup, in the game view, during gameplay, on the credits page, in the menu, or in another suitable location" ([attribution guideline, doc](https://osmfoundation.org/wiki/Licence/Attribution_Guidelines)).
- If a map made from the data is published, the database behind it has to be offered too ([Produced Work guideline, doc](https://osmfoundation.org/wiki/Licence/Community_Guidelines/Produced_Work_-_Guideline)). This is the reason to keep OpenStreetMap shapes out of the game map and out of files that mix sources.
- Credit: "© OpenStreetMap contributors, ODbL 1.0, https://www.openstreetmap.org/copyright".
- `raw/osm_api06_map.osm` contains the user names of contributors. Do not commit or ship it. The GeoJSON files made from it have no user names (tested).

## 8. Ground height, laser scans and aerial photo

### Laser scan 2021 (best source for the block)

NOAA offers the county's scan of 2021 as Entwine Point Tiles in EPSG:6346 with NAVD88 heights in metres (tested):

```
https://noaa-nos-coastal-lidar-pds.s3.amazonaws.com/entwine/geoid18/10338/ept.json
```

It has 77 to 86 points per m² here and classes for ground (2), plants (3 to 5) and buildings (6). The block at full detail took 60 tiles or 12.8 MB, the whole area at reduced detail 97 tiles or 30.7 MB (tested). `work/scripts/ept_fetch.py` reads only the tiles that touch a box:

```bash
python scripts/ept_fetch.py https://noaa-nos-coastal-lidar-pds.s3.amazonaws.com/entwine/geoid18/10338 MINX MINY MAXX MAXY 20 out.npz   # box in EPSG:6346 metres
```

Terms: the data is "open to the public and can be used as desired". NOAA asks for a credit for unaltered data and forbids suggesting that it endorses the product ([AWS registry, doc](https://registry.opendata.aws/noaa-coastal-lidar/)). Credit: "NOAA Coastal Lidar Data was accessed on 24 December 2026 from https://registry.opendata.aws/noaa-coastal-lidar."

### Laser scan 2024 (newer, thinner)

The USGS project FL_MiamiDade_D23 was flown over this area on 14 February 2024 at night (tested, time stamps in the file). It shows the present road markings by their brightness.

| File | Bytes | Covers |
|---|---|---|
| [318455_0901.laz](https://rockyweb.usgs.gov/vdelivery/Datasets/Staged/Elevation/LPC/Projects/FL_MiamiDade_D23/FL_MiamiDade_1_D23/LAZ/USGS_LPC_FL_MiamiDade_D23_LID2024_318455_0901.laz) | 114,641,426 | 5th to 15th Street; 22,434,580 points |
| 318755_0901.laz (same folder) | 70,324,022 | South of 5th Street |
| [DEM318455.tif](https://prd-tnm.s3.amazonaws.com/StagedProducts/Elevation/OPR/Projects/FL_MiamiDade_D23/FL_MiamiDade_1_D23/TIFF/USGS_OPR_FL_MiamiDade_D23_DEM318455.tif) | 17,082,759 | Ground model for the same tile |

Coordinates and heights are in **US survey feet** (EPSG:6438, NAVD88). The file is above 60 MB, so I read only the 25 of 449 blocks that touch the scene, 6.5 MB, with HTTP range requests (tested, `work/scripts/laz_range.py` and `laz_get.py`). The two scans differ by 15 to 30 cm sideways and 4 cm in height; do not mix them without a shift (tested).

Terms from the file's metadata: no access limits, "acknowledgement of the originating agencies would be appreciated", and whoever changes the data has to describe the change (doc). Credit: "U.S. Geological Survey, 3D Elevation Program (modified)".

### Ground model of the whole area

```
https://elevation.nationalmap.gov/arcgis/rest/services/3DEPElevation/ImageServer/exportImage?bbox=-80.1335,25.7735,-80.1275,25.7885&bboxSR=4326&imageSR=26917&size=604,1664&format=tiff&pixelType=F32&interpolation=RSP_BilinearInterpolation&f=image
```

The answer is a GeoTIFF of 4,261,519 bytes with heights from -0.56 to 5.39 m in EPSG:26917 (tested).

### Aerial photo

```
https://imagery.nationalmap.gov/arcgis/rest/services/USGSNAIPPlus/ImageServer/exportImage?bbox=586875,2850886,587487,2851720&bboxSR=26917&imageSR=26917&size=2040,2780&format=jpg&compressionQuality=92&bandIds=0,1,2&interpolation=RSP_BilinearInterpolation&f=image
```

One request may be up to 4,000 pixels per side. The picture dates from 11 January 2023 with 0.30 m per pixel. The service text calls the photos public domain (doc). Credit: "USGS, USDA, The National Map: Orthoimagery". On that day the green bicycle lane was already there, but the part from 13th Street to 14th Place was still closed to cars (tested).

## 9. Reference photos

- Wikimedia Commons lists 184 openly licensed photos within 350 m; `photos/PHOTOS.csv` names page, licence, date, size and position of each, sorted by distance. 52 are within 130 m, among them many details of August 2025 and two views of January 2026 (tested). Nine reduced copies are in the folder `photos/`.
- The API is `https://commons.wikimedia.org/w/api.php?action=query&generator=geosearch&ggscoord=25.7861|-80.1290&ggsradius=350&ggsnamespace=6&ggslimit=200&prop=imageinfo|coordinates&iiprop=url|extmetadata|size|timestamp&format=json`. After about ten image downloads it answered with error 429 for the rest of my work, so load slowly (tested).
- Use the photos for looking and comparing only. A photo used as a texture needs its author's credit, and with a "BY-SA" licence the result has to be shared under the same licence.
- The city published an [aerial view of exactly this block in April 2025](https://www.miamibeachfl.gov/wp-content/uploads/2025/04/OceanDriveAerial2025.jpg). No licence is stated there (tested).

| Photo | Date | Licence | Good for |
|---|---|---|---|
| [All three hotels](https://commons.wikimedia.org/wiki/File:Art_Deco_Hotels_Ocean_Drive_South_Beach.jpg) | 2 Aug 2025 | CC BY 4.0 | Present colours, rhythm of the row |
| [Front of 1420](https://commons.wikimedia.org/wiki/File:Art_Deco_Crescent_Hotel_South_Beach_-_54695247863.jpg) | 2 Aug 2025 | CC BY 4.0 | Eyebrows, medallions, porch |
| [Front of 1424](https://commons.wikimedia.org/wiki/File:McAlpin-Ocean_Plaza.jpg) | 25 Jul 2016 | CC BY-SA 4.0 | Symmetry, fin, lines |
| [Front of 1430 with the street](https://commons.wikimedia.org/wiki/File:Art_Deco_Ocean_Plaza_Hotel.jpg) | 2 Aug 2025 | CC BY 4.0 | Separators, markings, kerb |
| [Street towards the north, day](https://commons.wikimedia.org/wiki/File:Ocean_Drive_NB_past_14th_Street_Miami_Beach.jpeg) | 27 Jan 2026 | CC BY-SA 4.0 | Newest state of the street |
| [Same place at night](https://commons.wikimedia.org/wiki/File:Ocean_Drive_NB_past_14th_Street_Miami_Beach_at_night.jpeg) | 28 Jan 2026 | CC BY-SA 4.0 | Neon letters, floodlit fronts, lit palm trunks |
| [Street towards the south](https://commons.wikimedia.org/wiki/File:Ocean_Drive_in_the_Miami_Beach_Art_Deco_Historic_District.jpg) | 26 Feb 2024 | CC BY-SA 4.0 | Skyline in the distance |
| [Wall from the sea side](https://commons.wikimedia.org/wiki/File:LummusParkMiamiBeach-Seaside.JPG) | 5 May 2013 | CC BY-SA 3.0 | Stone and cap of the wall |

## 10. Files on disk

All paths start at `<map data>/miami/`.

### raw/ (files that are not in the tables above)

| File | Records or size | KB | Content |
|---|---|---|---|
| `mdc_vertical_control_points.geojson` | 6 | 5 | Survey marks of the county |
| `fdep_public_beach_access_sites.geojson` | 12 | 14 | Beach access points of the State of Florida |
| `osm_api06_map.osm` | 8,048 nodes / 1,181 ways / 37 relations | 2,528 | Original answer of OpenStreetMap; contains user names, do not commit |
| `osm_barriers.geojson` | 23 | 5 | Walls, fences, bollards |
| `osm_building_parts.geojson` | 37 | 17 | Building parts |
| `osm_buildings.geojson` | 371 | 189 | Buildings, with the lifeguard towers |
| `osm_highways.geojson` | 1,035 | 337 | Streets, sidewalks, paths, crossings |
| `osm_landcover_leisure.geojson` | 106 | 78 | Park, beach, dune plants |
| `osm_other.geojson` | 264 | 72 | Other objects |
| `osm_pois.geojson` | 277 | 89 | Hotels, restaurants, toilets, showers, bicycle stands |
| `osm_trees.geojson` | 266 | 45 | Single trees |
| `usgs_naip_20230111_030m_south.jpg` | 2040x2780 px | 1,360 | Aerial photo, south half, with .jgw |
| `usgs_naip_20230111_030m_north.jpg` | 2040x2780 px | 1,586 | Aerial photo, north half, with .jgw |
| `usgs_3dep_dem_1m_utm17n.tif` | 604x1664 px | 4,262 | Ground heights in metres NAVD88 |

### photos/

`PHOTOS.csv` and nine reduced reference photos, see section 9.

### derived/ (made here)

| File | Content |
|---|---|
| `block1400_frame.json` | Origin, direction and height zero of the local frame |
| `block1400_layout.json` | Every strip of the cross-section, the buildings, the small park building and the lifeguard tower in metres of the local frame |
| `block1400_street_profile.csv` | Height every 10 cm from the porches to the lawn, 2021 and 2024, with the brightness of 2024 |
| `block1400_facade_elements.csv` | 68 measured windows, eyebrows, discs, fins, canopies and doors of the three fronts |
| `block1400_palms_2021lidar.geojson` | 57 crowns with position and height |
| `block1400_lamps_2021lidar.geojson` | 8 park lamps with position and height |
| `block1400_beach_wall_2021lidar.geojson` | Centre lines of the wall, in three pieces |
| `block1400_lidar_2021.laz` | 813,173 points, EPSG:6346, metres |
| `block1400_lidar_2024.laz` | 258,341 points, moved to EPSG:6346 and metres |
| `area_lidar_2021_reduced.laz` | 2,420,030 points of the whole area, about 2.4 per m², 13 MB; for the dune and the surroundings |
| `skyline_towers.geojson` | 15 tall buildings outside the area with height, distance and direction from the block |

The large working files were deleted at the end. `work/scripts/` holds the Python scripts for loading and measuring. They need `pip install shapely pyproj numpy "laspy[lazrs]" rasterio pillow scipy` in a virtual environment and run from the folder `work/`.

## 11. The block: 1420, 1424 and 1430 Ocean Drive

### Why this one

- Three hotel fronts of 1938, 1940 and 1941 stand side by side on equal lots of 50 feet (15.24 m). They come from the two leading architects of the district and nothing newer stands between them (tested, city layer).
- Their eyebrows and window rows are at nearly the same heights, but each front is composed differently: one is asymmetrical with a curved band, one is strictly symmetrical, one has long window ribbons. The row looks varied although the houses have the same size (tested).
- The block has no crossing, no traffic light and no bus stop. Cars drive through in one direction (tested).
- The fronts have small private porches. The large restaurant tents that fill other blocks are missing (tested, photos of 2025 and 2026).
- The view south is straight and long. Two tall white towers stand almost exactly at its end, 2 km away (tested).
- A dense laser scan, 52 open photos and an official aerial view exist for comparison (tested).
- It is less famous than the blocks around 736, 940 and 1250 Ocean Drive, so the scene does not read as a copy of a landmark. One of the three, 1424, is still well known, see section 12.

**Drawback:** the park is wide here. The wall stands 72 to 78 m from the hotel fronts.

| Block | Fronts | Wall to middle of the street | Judgement |
|---|---|---|---|
| **1420 to 1430** | 1938, 1940, 1941, all with eyebrows or ledges | 61 to 66 m | Best row, needs 81 m across |
| 1300 and 1320 | 1939 (27 m wide) and 1936 | 48 to 52 m | Choice if hotels and wall must fit into 60 m; lies at the crossing with 13th Street and next to very famous houses |
| 700 to 736 | 1941, 1936, 1935, with a shop of 1953 between them | 42 to 49 m | Wall is nearest, but 736 is often called the most photographed Art Deco hotel ([Wikipedia, web](https://en.wikipedia.org/wiki/Ocean_Drive_(South_Beach))) |
| 640 to 660 | Three small hotels | 60 to 73 m | Less clear Art Deco |

(Distances tested in the laser scan of 2021; years from the city layer.)

### Position

| Area | Centre | South-west | South-east | North-east | North-west |
|---|---|---|---|---|---|
| **48 x 81 m, recommended** (`along` -27 to 21, `across` -14 to 67) | 25.786054, -80.129354 | 25.785890, -80.129787 | 25.785789, -80.128987 | 25.786218, -80.128920 | 25.786320, -80.129720 |
| 60 x 60 m (`along` -30 to 30, `across` -22 to 38), without the wall | 25.786104, -80.129532 | 25.785874, -80.129870 | 25.785798, -80.129278 | 25.786335, -80.129194 | 25.786410, -80.129787 |
| 60 x 90 m (`along` -30 to 30, `across` -22 to 68) | 25.786085, -80.129384 | 25.785874, -80.129870 | 25.785761, -80.128981 | 25.786297, -80.128898 | 25.786410, -80.129787 |

Outside the finished area the camera still sees the fronts of 1410, 1412, 1418 and 1440, the street from 14th Street (`along` -106) to 14th Place (`along` 60), the park to both sides, the sand strip and the dune. They need correct shapes and good materials, but no close detail.

### The three hotels

| | 1420 Ocean Drive | 1424 Ocean Drive | 1430 Ocean Drive |
|---|---|---|---|
| Year, architect | 1938, Henry Hohauser | 1940, L. Murray Dixon | 1941, L. Murray Dixon |
| Style (city) | Streamline Moderne | Art Deco | Art Deco |
| Storeys | 3 and a rooftop storey of 1997 | 3 and a rooftop storey of 1997 | 3 and a rooftop storey |
| Front, `along` | -22.6 to -10.3 | -7.5 to 5.05 | 7.7 to 20.2 |
| Width x depth | 12.3 x 38 m | 12.55 x 38 m | 12.5 x 38 m |
| Highest point, county | 52 ft = 15.85 m | 62.3 ft = 19.0 m | 62.5 ft = 19.05 m |
| Highest point, laser scan | 15.8 to 16.2 m | 18.7 to 18.9 m | 19.0 to 19.3 m |
| Parapet of the front | 13.05 m | 12.75 to 12.95 m | 12.75 m |
| Highest part of the front | Crest 13.6 m | Middle fin 16.25 m | Middle pylon 14.85 to 15.2 m |
| Centre of the house | 25.786005, -80.129935 | 25.786142, -80.129914 | 25.786277, -80.129893 |
| Parcel number (folio) | 0232340080610 | 0232341220001 | 0232341220001 |

Year, architect, style and storeys come from the city's [historic properties layer](https://www.arcgis.com/home/item.html?id=9839b488ad8e46b6b61eeb14936bbee4), positions and heights from the laser scan and the county (tested). All three are "contributing" buildings of the historic district (tested). The [National Register file](https://npgallery.nps.gov/GetAsset/d6af8385-db57-443f-b7a3-1c7dcf448c02) lists them with three storeys and describes the hotels opposite the park as "an uninterrupted line of nearly uniform scale, set back and architectural style" (doc). The upper wall of all fronts is at `across` -11.5 and the porch walls end at -10.3. Between the houses run passages 2.6 to 2.8 m wide (tested).

**1420, look in August 2025** (tested, photo). The composition is asymmetrical. The wall is white with pale yellow panels and bands and light blue trim. Rounded eyebrows wrap around both corners. A ribbed yellow band climbs the stair side and curls over at the top, next to a blue strip with a yellow ladder-like relief. A row of six small blue rings and one large yellow disc stands under the parapet. Fluted yellow piers carry the canopy. The low white porch wall has a yellow cap, crescent-shaped openings and a stepped round end. The porch floor is green, with four reddish speckled steps. In 2016 the house was cream and light blue.

**1424, look in 2016 and 2025** (tested, photos). The front is a mirror image left and right. The wall is white. Coral eyebrows, groups of thin coral lines and two coral discs meet pale sea green strips and a fin of the same green in the middle that rises above the parapet. Behind it an open roof canopy stands on thin green columns. A stepped coral panel carries the name. Sea green piers and a porch wall with small pointed arches form the ground floor. Glass blocks frame the door under a geometric grille. The awnings are beige.

**1430, look in August 2025** (tested, photo). A mottled grey-green stone panel fills the middle, topped by a T-shaped field of glass blocks. Two window ribbons of eleven bays with green glass wrap around the corners between sage green ledges. Thin fins stand under the parapet. The piers are pale yellow, the porch wall is made of sage green balusters with round yellow emblems, and pedestals clad in coral stone carry flat plant bowls. The awnings are beige, and a modern pergola stands on the roof.

**Features named in the task**

| Feature | Found on the three fronts |
|---|---|
| Eyebrows | 1420 and 1424 yes; 1430 has continuous ledges and a canopy |
| Porthole windows | None. The round shapes on 1420 and 1424 are ornaments, not windows |
| Neon | None can be seen on the three fronts in the day photos; I have no close night photo of them. Turquoise neon letters are on 1400. Neon is typical for the district, so it can go on your own signs |
| Terrazzo porches | Not confirmed by any text. The photos show speckled reddish steps, which fits terrazzo, and a green floor at 1420 |

Portholes and patterned terrazzo do belong to the district: the city's designation report names "patterned terrazzo" as a material and "portholes", "continuous "eyebrows"" and "racing stripe banding" as features ([designation report 1995, doc](https://www.floridabuilding.org/fbc/commission/FBC_1022/Acc_Adv_Council/590/590_1_ADDITION_DOC_DesignationReport.pdf)). They can be used for your own changes to the fronts. A terrazzo porch floor three houses to the south, at 1410, is [on an open photo](https://commons.wikimedia.org/wiki/File:Edgewater_Beach_Hotel_Terrazzo_Floor_South_Beach.jpg).

### Measures of the fronts

All heights are metres above the sidewalk (1.89 m NAVD88), measured in the laser scan of 2021 (tested, about 0.1 m).

| Part | 1420 | 1424 | 1430 |
|---|---|---|---|
| Porch floor | 0.55 | 0.45 | 0.45 |
| Top of the porch wall | 1.05 to 1.45 | 1.25 | 1.25 to 1.55 |
| Awning or canopy | 3.75 | 3.25 to 3.45 | 3.25, ledge 4.05 |
| Eyebrow or ledge over the ground floor | Canopy, see above | 4.05, middle 4.55 | 4.05 |
| Eyebrow over the 1st upper floor | 7.45 | 7.35 | Thin ledges above and below the ribbon |
| Eyebrow over the 2nd upper floor | 10.45 | 10.35 | Thin ledges above and below the ribbon |
| Window band, 1st upper floor | 5.64 to 7.18 | 5.58 to 7.07 | 5.75 to 7.15 |
| Window band, 2nd upper floor | 8.72 to 10.25 | 8.68 to 10.17 | 8.85 to 10.15 |
| Main roof | 11.95 | 11.85 | 11.95 |
| Rooftop storey, set back | 14.75 to 15.15 | 14.75 to 14.95 | Not measured apart |
| Roof canopy on columns | - | 14.95 | Pergola |
| Highest roof structure | 16.2 | 18.85 | 18.95 to 19.3 |

Widths come from near-frontal photos that were fitted to the known corners. Their heights agree with the laser scan within 0.1 to 0.2 m (tested). `x` counts from the south edge of the front. All 68 values are in `derived/block1400_facade_elements.csv`.

| Front | Element | Size and position |
|---|---|---|
| 1420 | Windows | 1.75 to 1.84 x 1.55 m at x 0.32, 3.81 and 10.2 |
| 1420 | Stair windows | 0.60 x 0.95 m at x 7.98 |
| 1420 | Small rings, large disc | 0.52 m wide at 11.6 m; 1.05 m wide at x 7.1 |
| 1420 | Ribbed band | 0.56 m wide at x 8.65 |
| 1424 | Outer windows, middle pair | 2.5 x 1.48 m; two of 0.92 x 1.48 m |
| 1424 | Middle field, fin | x 3.07 to 9.55; fin 0.63 m wide at x 6.02 |
| 1424 | Discs, eyebrows | 0.96 m wide at 11.5 m; 3.7 m long, 0.66 m beyond the corner |
| 1430 | Window ribbons | Full width, eleven bays of 1.02 to 1.14 m |
| 1430 | Stone panel | x 3.27 to 9.06, up to 14.0 m |
| 1430 | Glass block T | Head 2.17 x 0.8 m, stem 1.1 x 2.0 m |
| 1430 | Door, awnings | 1.7 x 2.0 m with 0.94 m transom; awnings 4.75 m wide |

### Neighbours in view

| Address | Year, architect | Style | Seen as |
|---|---|---|---|
| 1410 | 1935, Roy F. France; new building behind the front, 1998 | Mediterranean Revival | Washed in red light at night |
| 1412 | 1952, August Swarz; rooftop storey 2012 | Post War Modern | Low, balcony, pink umbrellas |
| 1418 | 1948, Henry Hohauser; rooftop storey 1996 | Post War Modern | Turquoise window bands, blue awnings |
| 1440 | 1941, L. Murray Dixon | Neoclassical Revival | 36 m wide, columns, shutters, white umbrellas |

(City layer and photos, tested.)

### The street today

The street was a two-way street with two lanes of 10 to 11.5 feet until 2020. It was closed to cars in May 2020. In January 2022 the city opened it again with one southbound lane and "two-way protected green bike lanes on the east side" ([city letters, doc](https://www.miamibeachfl.gov/wp-content/uploads/2024/12/Ocean-Drive-Updates-1-9.pdf)). The city's review of January 2025 describes a "one-way southbound road with a standard 12 ft lane, protected two-way bike lanes, on-street parking on the west side of the road, posted speed limit 25 MPH" ([review, doc](https://www.miamibeachfl.gov/wp-content/uploads/2025/03/20250115-Post-Implementation-Review-Ocean-Drive-1-way-SB_c_r.pdf)). North of 5th Street only valet cars use the west side ([memo, doc](https://www.miamibeachfl.gov/wp-content/uploads/2026/03/Technical-Memo-Ocean-Drive-and-5th-Street-Bike-Lane-Extension-January-2025.pdf)). A public notice of July 2025 still names this layout from 5th Street to 14th Place ([county legal ads, doc](https://www.miamidade.gov/resources/legal-ads/municipalities/miami-beach/july17mtginvite.pdf)), and the photo of 27 January 2026 shows it (tested).

Cross-section in the block, seen from the hotels towards the sea (tested, laser scans of 2021 and 2024; about 0.1 m):

| `across` in m | Width | What |
|---|---|---|
| -11.5 | | Upper wall of the hotels |
| -11.5 to -10.3 | 1.2 | Porch zone in front of the wall |
| -10.3 to -5.9 | 4.4 | West sidewalk, light concrete with a pink tint, joints about every 1.5 m |
| -5.9 to -5.7 | 0.2 | Kerb, 13 cm high, top and face painted yellow |
| -5.7 to -3.05 | 2.7 | Valet and parking lane, including the gutter |
| -3.05 | 0.1 | White line |
| -3.05 to 1.1 | 4.15 | Travel lane, one way, southbound |
| 1.1 to 2.3 | 1.2 | Buffer between two white lines, with white diagonal lines and separators |
| 2.4 to 5.05 | 2.65 | Green two-way bicycle lane, yellow dashes in the middle at 3.8 |
| 5.1 | 0.1 | White line |
| 5.2 to 5.75 | 0.55 | Gutter, bare concrete |
| 5.75 to 5.9 | 0.15 | Kerb, 14 cm high, grey concrete |
| 5.9 to 8.95 | 3.05 | East sidewalk, concrete with a pink tint |
| from 8.95 | | Lawn of the park |

- The road falls about 1.8 percent to both sides. Its middle is at 1.81 m, both gutters are at 1.71 m, the west sidewalk rises from 1.84 to 1.92 m towards the porches and the east sidewalk from 1.85 to 1.89 m towards the lawn (NAVD88, tested, scan of 2021).
- The separators are black rubber humps with white reflecting stripes, one about every 2.8 m, each with one white diagonal line (tested, photo of August 2025; in January 2026 the stripes are worn at 14th Street). They match the type "Zebra 13" of the city's memo: 2 ft 8.2 in x 8.25 in x 5.1 in, or 82 x 21 x 13 cm (doc, same memo).
- White bicycle symbols and arrows stand on the green lane (tested, photos).
- There are no lamp posts on the west side. Special lamps stand on the park side to keep light away from the beach, and power lines run in the alley behind (doc, traffic study in the review).
- Small things in the photos: a blue valet stand with umbrella, red plastic posts, black waste bins, red fire hose connections at the passages between the houses, wall lamps on the porch piers, and at 14th Street a yellow-green pedestrian sign in the road and a ladder-striped crossing (tested).

### Park, wall and beach

- **Ground.** The lawn starts at 1.89 m, rises to a low bank of 2.36 m between `across` 14 and 20 and falls to 1.97 m at the promenade (tested, 2021).
- **Palms.** The scan shows 57 crowns between `along` -45 and 45, of which 35 stand in the recommended area. The park crowns are 6.5 to 16.8 m high, half of them between 9.3 and 14.8 m, with a radius of about 3.8 m. Most look like coconut palms in the photos. Three dense round crowns at about (-28, 48), (12, 54) and (43, 49) are broad-leaved trees whose species I could not identify (tested).
- **Palms on the hotel side.** Five stand in the west sidewalk at `along` -39.6, -26.1, -7.9, 7.4 and 20.6, 8.2 to 10.1 m high, one in front of each passage between houses. Dark green double floodlights are strapped to the trunks at about 4 m. In January 2026 warm white light strings were wound around the trunks (tested).
- **Lamps along the street.** `along` -32.2, -4.1 and 24.1 at `across` 12.0 to 12.25, 5.0 m high. A flat round white disc of about 1.25 m sits on a slim white pole and is lit from below. Some carry blue-green banners (tested).
- **Lamps along the promenade.** (-44.5, 58.7), (-20.4, 53.9) and (28.0, 59.1), 4.9 m high (tested).
- **Small building.** A flat-roofed toilet block of about 4 x 4 m and 2.85 m height stands at `along` 17 to 21 and `across` 41 to 45, with hedges on both sides (tested).
- **Promenade.** Plain grey concrete, about 5.5 m wide, winding along the wall. It lies between about 55 and 61 m near the middle of the block and further east at both ends (tested).
- **Beach wall.** 0.75 m high above the promenade and 0.45 to 0.5 m thick. Its centre line is at `across` 60.8 to 61.9 for `along` -27 to 0 and swings out to 66.4 at `along` 24. The opening to the beach, 3 m wide, lies at `along` -26.5 to -23.5, screened by a short piece of wall 1.7 m behind it. The wall consists of rough porous coral limestone with a smooth, flat, grey concrete cap (tested, scan of 2021 and photo of 2013, which was taken 240 m further south). The National Register file also names a "3 1/2' CORAL ROCK WALL" (doc).
- **Beyond the wall.** Hard sand with thin grass from 62 to 90 m at about 1.9 m, a dune with bushes and a crest of 4.35 m at 110 to 118 m, then the open beach down to the water line at about 210 to 215 m (tested, 2021).
- **Lifeguard tower.** The nearest one stands at `along` -27.5, `across` 211 (tested, OpenStreetMap). The dune hides its lower part from the street.

### What is seen in the distance

Directions are true compass directions from the middle of the street. The street itself points to 8.0 and 188.0 degrees. Heights above the horizon are angles at eye level.

| Direction | What | Distance | Direction | Angle |
|---|---|---|---|---|
| South, on the axis | White tower, 141 m high (100 South Pointe Drive) | 2,156 m | 188.7° | 3.7° |
| South, on the axis | White tower, 123 m high (50 South Pointe Drive) | 2,047 m | 189.0° | 3.4° |
| South, right of the axis | Tower, 63 m high (120 Ocean Drive) | 1,801 m | 191.6° | 1.9° |
| South, right side | Hotels in a row; higher ones at 1400 (24 m), 1320 (36 m), 1220 (45 m) and 1144 (31 m) | 98 to 425 m | 192 to 208° | 4 to 14° |
| North, ahead and right | 1500 Ocean Drive, 53 m, closes the street behind 15th Street | 205 m | 8 to 24° | up to 15° |
| North-east | 1455 Ocean Drive, 52 to 54 m, stands on the park side behind 14th Place | 128 m | 22 to 36° | up to 25° |
| North, behind | Towers at 1601 Collins (82 m) and 2001 Collins (117 m) | 368 and 1,051 m | 4.4° and 7.5° | about 12.5° and 6.3° |
| East | Palms, promenade, wall, dune, then the sea horizon | | 98° | |
| West | Only the hotels; nothing taller shows above them from the street | | 278° | |

(Tested with the county heights and the laser scan. Cruise ships leave the port to the south in the evening: memory.)

### Sun, moon and shadow

The sun sets behind the hotels, over the city and not over the sea. The fronts face 98 degrees, so they lie in shade from the early afternoon. At sunset their light comes from the sky, the sea side and the lamps.

| | 21 December 2026 | 24 December 2026 | 21 June 2026 |
|---|---|---|---|
| Sunset | 17:35 EST | 17:36 EST | 20:15 EDT |
| Azimuth at sunset | 244.2° | 244.3° | 296.7° |
| Elevation at sunset | -0.8° | -0.8° | -0.8° |
| End of civil twilight | | 18:01 | 20:41 |

At sunset the centre of the sun is 0.83 degrees below the horizon by definition, because the air bends the light. The values come from the [U.S. Naval Observatory](https://aa.usno.navy.mil/data/api) and from my own calculation; both agree within one minute and 0.1 degrees (tested):

```
https://aa.usno.navy.mil/api/rstt/oneday?date=2026-12-24&coords=25.7861,-80.1299&tz=-5
```

Light direction for Unreal in the block frame. `Pitch` is minus the elevation and `Yaw` is azimuth minus 7.99 plus 180. That positive yaw turns from X towards Y is memory; check it once with a test arrow.

| Time | Elevation | Azimuth | Yaw of the light |
|---|---|---|---|
| 23 Dec, 16:30 EST | 12.0° | 236.4° | 48.4° |
| 23 Dec, 17:00 | 6.3° | 240.2° | 52.2° |
| 23 Dec, 17:15 | 3.3° | 242.0° | 54.0° |
| 23 Dec, 17:25 | 1.3° | 243.1° | 55.1° |
| 23 Dec, 17:36 | -0.9° | 244.3° | 56.3° |
| 23 Dec, 17:51 | -4.0° | 245.9° | 57.9° |
| 21 Jun, 19:15 EDT | 11.5° | 290.6° | 102.6° |
| 21 Jun, 19:41 | 6.1° | 293.1° | 105.1° |
| 21 Jun, 19:55 | 3.2° | 294.5° | 106.5° |
| 21 Jun, 20:15 | -0.8° | 296.7° | 108.7° |
| 21 Jun, 20:34 | -4.6° | 298.8° | 110.8° |

Last direct sun, with the shadows of the houses only (own calculation from the laser scan, tested):

| Place | 23 December | 21 June |
|---|---|---|
| Road | 14:35 to 14:50 | about 16:00 |
| East sidewalk | 15:40 to 15:50 | 17:20 to 17:50 |
| Lawn | 16:05 to 16:35 | 18:00 to 18:55 |
| Beach wall | 16:32 to 16:54 | 19:10 to 19:25 |
| Palm crowns 8 m high | 16:45 to 17:10 | 19:15 to 19:58 |
| Palm crowns 12 m high | 17:16 to 17:20 | |

**Suggested moment.** 23 December 2026, 17:10 to 17:45. The last warm light leaves the palm crowns at 17:20. The full moon rises over the sea at 17:14; at 17:45 it stands 6 degrees high at 62 degrees, while the sun is 2.8 degrees below the horizon on the other side (tested with the same observatory service). With this the sea side has its own light and the neon already shows.

### At night

Photo of 28 January 2026, looking north from 14th Street (tested): turquoise neon letters glow on the canopy of 1400 and light its underside. The front of 1410 is washed in red and a front next to it in blue. Warm light falls out of the porches and umbrellas glow from inside. The palm trunks on both sides carry warm white strings. The old lamp at the corner gives amber light, the disc lamps in the park give soft white pools, and the beach stays dark. The three chosen fronts are too far away in this photo to judge their own lighting.

## 12. Names, signs, art and the rights to the buildings

### Replace these

| Where | What must not appear |
|---|---|
| 1420 | The name Crescent Hotel, and the crescent-shaped openings in the porch wall, which picture that name |
| 1424 | The name McAlpin and its letter panel |
| 1430 | The name Ocean Plaza (older: Delnick's) and its letter sign. 1424 and 1430 are run today as one resort of [Hilton Grand Vacations](https://www.hiltongrandvacations.com/florida/hgvc-mcalpin-ocean-plaza), so no Hilton marks either |
| 1400, 1410, 1418, 1440 | Eurostars Winter Haven, the Marriott sign at 1410, Penguin Hotel with its penguin figure, The Betsy |
| Alley behind 1440, about 45 m behind the fronts | The large ball between two buildings, a work of art called "the orb" ([photo](https://commons.wikimedia.org/wiki/File:The_Betsy_Orb_South_Beach.jpg)). It is not visible from the street front. Leave it out |
| Skyline to the north | The yellow "Royal Palm" sign on a high building at 15th Street |
| Street | Names of restaurants, valet firms and car makers, menus, banners on the lamps, the city's logo, the lifeguards' logo |
| Beach | The lifeguard towers. They were designed by the office of William Lane and built from 2015 on ([Metropolis, web](https://metropolismag.com/projects/miami-beach-gets-36-colorful-new-lifeguard-towers/)). Design your own tower |

I found no murals on the three fronts (tested, photos of 2016 to 2026).

### Are the designs protected?

This is information, not legal advice.

- **United States.** The protection of buildings as architectural works applies to works created on or after 1 December 1990 ([note to 17 U.S.C. § 120, doc](https://www.law.cornell.edu/uscode/text/17/120)). The three fronts of 1938 to 1941 are older. For newer buildings, the owner cannot prevent "pictures, paintings, photographs, or other pictorial representations of the work, if the building in which the work is embodied is located in or ordinarily visible from a public place" (same paragraph, doc). That a 3D model in a game counts as such a picture is a common reading that I could not confirm with a source (memory).
- **Newer parts.** The rooftop storeys of 1418, 1420 and 1424 are from 1996 and 1997, the lifeguard towers from 2015 on, the large ball is a separate work of art. The paragraph above speaks of buildings only, so do not rely on it for art.
- **Other countries.** In many countries protection lasts 70 years after the death of the architect. Dixon died on 8 October 1949, so his designs are free there since 2020. Hohauser died on 31 March 1963, so protection may last until the end of 2033 ([Dixon](https://en.wikipedia.org/wiki/Lawrence_Murray_Dixon), [Hohauser](https://en.wikipedia.org/wiki/Henry_Hohauser), web; the 70 years are memory). Germany allows pictures of the outside of buildings on public streets (memory).
- **Brands.** Names, letters and logos can be trademarks at any age. 1424 is called "one of the most widely photographed buildings in South Beach" ([Miami New Times, web](https://www.miaminewtimes.com/arts/the-ten-best-art-deco-buildings-in-miami-beach-6517806)), so it is the front to change most.

### How to make them your own

Keep what belongs to the place: lot width, three storeys, heights of the eyebrows, porch, setback, palms, light. Change what belongs to one hotel:

- 1420: replace the crescents by plain slots or a wave, use five or seven rings instead of six, choose other colours.
- 1424: change the middle fin, the number of lines and the place of the discs, use another pair of colours than coral and sea green.
- 1430: change the T-shaped glass field and the emblems in the porch wall.
- Give all three invented names, letters and door grilles. Keep a photo sheet that shows the difference.

## 13. Pitfalls when importing

1. County heights are feet. Multiply by 0.3048 for metres or by 30.48 for Unreal units.
2. The USGS scan of 2024 and some county and city layers use US survey feet (EPSG:6438, 2236). Ask the service for `outSR=4326` or reproject.
3. GeoJSON lists longitude first, latitude second.
4. True north and grid north differ by 0.378 degrees here. The street is at 7.61 degrees in the grid and 7.99 degrees true. Sun angles are true.
5. The county's street line has a kink inside the block. Do not take the direction of the street from it; I did so at first and was wrong by 0.9 degrees. The value here comes from both kerbs in both scans (tested).
6. The layers do not lie exactly on each other. Compared with the walls in the laser scan, the city's outlines are 1.2 to 1.6 m too far north and 0.7 m too far east, the county's outlines 0.5 to 1.2 m too far north, and OpenStreetMap's outlines up to 0.8 m too far north (tested on four houses). The cause may be a mix-up of the datums NAD83 and WGS84 (memory). Place houses by the laser scan and use the layers for the facts attached to them.
7. The footprints are the outlines of the roofs seen from the air. Porches and canopies are not in them.
8. Requests with a box also return shapes that only touch the box. Cut them afterwards.
9. The area is flat. The whole street scene lies between 1.7 and 2.4 m, so use the laser scan and not the 1 m ground model for kerbs.

## 14. Credits for the game

```
Map data: U.S. Geological Survey (3D Elevation Program, The National Map); U.S. Department of Agriculture;
Miami-Dade County; City of Miami Beach; Florida Department of Environmental Protection, Florida Coastal
Management Program. NOAA Coastal Lidar Data was accessed on 24 December 2026 from
https://registry.opendata.aws/noaa-coastal-lidar. The data was changed. None of these agencies endorses this game.
```

Only if OpenStreetMap data is used:

```
Contains data © OpenStreetMap contributors, available under the Open Database License (ODbL) 1.0,
https://www.openstreetmap.org/copyright
```

## 15. Risks and open points

1. **The street may be rebuilt.** On 16 December 2026 an appeals court confirmed that the city may not close or change Ocean Drive without the county ([Miami Beach Journal, web](https://miamibeachjournal.org/articles/appeals-court-sides-with-clevelander-upholds-order-barring-miami-beach-from-closing-ocean-drive-wit)). On 19 May 2026 the county commission told its mayor to work with the city and the state towards "the potential future pedestrianization of Ocean Drive between 5th Street and 14th Place", to review the city's request to change the lanes and to approve it if it meets state law (Resolution R-442-26, [doc](https://www.miamidade.gov/govaction/legistarfiles/MinMatters/Y2026/260905min.pdf)).
2. **Closed for the holidays.** The street is a pedestrian promenade from 24 December 2026, 6 a.m., to 18 January 2027, 10 p.m. ([city, doc](https://www.miamibeachfl.gov/wp-content/uploads/2026/12/Ocean-Drive-Transforms-into-a-Pedestrian-Promenade-for-the-Holidays.pdf)). Photos from these weeks do not show the normal state.
3. **Lamps may change.** The city commission voted in November 2026 for new lighting in Lummus Park ([Miami Beach Journal, web](https://miamibeachjournal.org/articles/lummus-park-lighting-wins-unanimous-vote-but-not-with-gta-vi-money)). I could read only the first lines of that article.
4. **City data has no stated licence.** Florida law speaks for free use, but the city has not said so itself.
5. **Colours change.** 1420 was painted differently in 2016 and in 2025. Take colours from the photos of August 2025.
6. **Porch floors** are not confirmed as terrazzo.
7. **The county's 3D building model** (481 MB) was not looked at. It is older than both scans.
8. **Rights outside the United States** for the 1420 design are open until the end of 2033.
9. **Look-alikes.** At least one well-known crime game has a street modelled on Ocean Drive ([Wikipedia, web](https://en.wikipedia.org/wiki/Ocean_Drive_(South_Beach))). Work from the data and photos named here only, and keep the source list as proof.

## 16. Limits of this research

- I downloaded one file of 137 MB, the National Register file, without checking its size first, and a later test of all links most likely transferred it a second time without storing it. Both broke the limit of 60 MB per download. The file is deleted. Its server does not tell the size in advance, so use `curl --max-filesize 60000000` with that address.
- The tree crown layer is simplified and seven other large shapes are cut to the area, as marked in the tables.
- These pages refused access, so I did not read them: usgs.gov on copyright, the disclaimer page on miamidade.gov, hilton.com, two news sites and the full text of the Florida court decision.
- At first I placed the houses by the city's outlines. The check against the laser scan showed the offset named in section 13, so all positions in this file come from the scan. The widths of the fronts of 1424 and 1430 were corrected in the same step.
- Measures from photos depend on perspective. Where a photo and the laser scan disagree, trust the laser scan.
- Nobody visited the place. Everything not visible from the street, from the air or in the scans is unknown.
