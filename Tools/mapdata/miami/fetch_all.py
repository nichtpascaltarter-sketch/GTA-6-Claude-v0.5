import sys; sys.path.insert(0,'scripts')
import agol, json, os
MD='https://services.arcgis.com/8Pc9XBTAsYuxx9Ny/arcgis/rest/services/'
MB='https://services3.arcgis.com/5KQFejGl1FEovEL6/arcgis/rest/services/'
R='../raw/'
UB='OBJECTID,UBID,UNIQUEID,FOLIO,PARENT_FOLIO,ADDRESS,CITY,ZIP_CODE,SOURCE,TYPE,BLDG_HEIGHT,ADJUSTED_AREA,ACTUAL_AREA,LIVING_AREA,UNITS,FLOORS,LOT_SIZE,YEAR_BUILT,BLDG_TYPE'
PA='OBJECTID,FOLIO,X_COORD,Y_COORD,TRUE_SITE_ADDR,TRUE_SITE_CITY,TRUE_SITE_ZIP_CODE,CONDO_FLAG,PARENT_FOLIO,DOR_CODE_CUR,DOR_DESC,SUBDIVISION,FLOOR_COUNT,UNIT_COUNT,BUILDING_ACTUAL_AREA,BUILDING_HEATED_AREA,LOT_SIZE,YEAR_BUILT'
jobs=[
('mdc_building_footprint_2d',MD+'BuildingFootprint2D_gdb/FeatureServer/0',None),
('mdc_building_footprint_2d_2018',MD+'BuildingFootprint2D2018_gdb/FeatureServer/0',None),
('mdc_building_footprint_ubid_folio',MD+'BuildingFootprintUBIDFolio_gdb/FeatureServer/0',UB),
('mdc_edge_of_pavement',MD+'EdgeOfPavement_gdb/FeatureServer/0',None),
('mdc_edge_of_pavement_2019',MD+'EdgeOfPavement2019_gdb/FeatureServer/0',None),
('mdc_paved_path',MD+'PavedPath_gdb/FeatureServer/0',None),
('mdc_parcels',MD+'Parcelpoly_gdb/FeatureServer/0','OBJECTID,PID,TTRRSS,FOLIO,CONDOFLG'),
('mdc_parcels_appraiser',MD+'PaParcelView_gdb/FeatureServer/0',PA),
('mdc_addresses',MD+'GeoAddress_gdb/FeatureServer/0',None),
('mdc_tree_canopy_polygons',MD+'Miami_Area_Trees/FeatureServer/0',None),
('mdc_bus_stops',MD+'BusStops_gdb/FeatureServer/0',None),
('mdc_bus_stops_hastus_2026',MD+'HASTUS_BusStopIntegrationView/FeatureServer/0',None),
('mdc_bus_shelters',MD+'BusShelter_gdb/FeatureServer/0',None),
('mdc_bus_routes',MD+'BusRoutes/FeatureServer/0',None),
('mdc_beach_polygon',MD+'Beachpoly_gdb/FeatureServer/0',None),
('mdc_beach_areas',MD+'Beach_Areas/FeatureServer/0',None),
('mdc_beach_sections',MD+'PROS_Beach_Inspections_View_Public/FeatureServer/0',None),
('mdc_shoreline',MD+'Shoreline_gdb/FeatureServer/0',None),
('mdc_water_2019',MD+'WaterP2019_gdb/FeatureServer/0',None),
('mdc_contours',MD+'Contour_gdb/FeatureServer/0',None),
('mdc_street_network',MD+'StreetNetwork_gdb/FeatureServer/0',None),
('mdc_bike_lanes',MD+'BikeLane_gdb/FeatureServer/0',None),
('mdc_municipal_park_boundary',MD+'MunicipalParkBoundary_gdb/FeatureServer/0','OBJECTID,FOLIO,ID,NAME,ADDRESS,CITY,CLASS,TOTACRE,TYPE,DEVELOP'),
('mdc_traffic_signals',MD+'TrafficSignals_gdb/FeatureServer/0','OBJECTID,ASSETID,INTRSECTN,CNSTRSTAT,ASSETTYPE,LAT,LON'),
('mdc_stormwater_points',MD+'StormWaterPoint_gdb/FeatureServer/0',None),
('mdc_stormwater_lines',MD+'StormWaterLine_gdb/FeatureServer/0',None),
('mdc_municipality_poly',MD+'Municipalitypoly_gdb/FeatureServer/0',None),
('mdc_municipality_coastal_poly',MD+'MunicipalityCoastalpoly_gdb/FeatureServer/0',None),
('mdc_municipal_zoning',MD+'MunicipalZone_gdb/FeatureServer/0',None),
('mdc_water_fountains',MD+'Water_Fountains/FeatureServer/0',None),
('cmb_historic_properties',MB+'Historic_Properties_Database/FeatureServer/0',None),
('cmb_historic_districts',MB+'Historic_Districts/FeatureServer/0',None),
('cmb_parking_spaces_ocean_drive_east_5to11',MB+'ParkingPoles_WFL1/FeatureServer/0','FID,OBJECTID,TYPE,SPACE_NUMB,RENTAL_TYP,Zone_Time,METER_TYPE,ENFORCEMEN,METER_RATE,Num_Space,Status'),
('cmb_parking_poles',MB+'ParkingPoles_WFL1/FeatureServer/1',None),
('cmb_lidar2007_ground_10ft_lummus',MB+'LIDAR2007_10F_SpotElev/FeatureServer/10','OBJECTID_1,grid_code'),
('cmb_lidar2007_ground_10ft_southpoint',MB+'LIDAR2007_10F_SpotElev/FeatureServer/12','OBJECTID_1,grid_code'),
('cmb_coastal_construction_control_line',MB+'CCCL/FeatureServer/0',None),
('cmb_parcel_road_elevations',MB+'ElevationsCalculatorService/FeatureServer/0',None),
('cmb_garages_and_lots',MB+'Garage_and_Lot_Locations/FeatureServer/0',None),
('cmb_commercial_loading_zones',MB+'City_of_Miami_Beach_Loading_Zones_WFL1/FeatureServer/0',None),
('cmb_freight_loading_zones',MB+'City_of_Miami_Beach_Loading_Zones_WFL1/FeatureServer/1',None),
('cmb_freight_loading_zone_spaces',MB+'Freight_Loading_Zone_Spaces/FeatureServer/0',None),
('cmb_motorcycle_parking',MB+'Motorcycle_Parking_CMB_Revised_WFL1/FeatureServer/0',None),
]
sel=sys.argv[1:]
for n,u,of in jobs:
    if sel and n not in sel: continue
    try: agol.get(u,R+n+'.geojson',extra={'outFields':of} if of else None)
    except BaseException as e: print(n,'FAIL',repr(e)[:200])
