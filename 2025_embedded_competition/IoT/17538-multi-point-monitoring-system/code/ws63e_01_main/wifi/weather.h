/**
 * Copyright (c) Adragon
 *
 * Description: WiFi STA and HTTP Get to get weather forecasts. \n
 *              This file is used to parse data in json format.
 *              
 *
 * History: \n
 * 2025-03-18, Create file. \n
 */
#ifndef WEATHER_H
#define WEATHER_H

#include <stdio.h>
#include <string.h>

extern char numfx_value[10];
extern char numfl_value[10];
extern char numtq_value[10];
extern char temperature[10];
extern char humidity[10];
extern char last_update[50];
extern char city_id[50];

extern char timeres_Id[15];
extern char dateset_Id[15];
extern char cpubset_Id[15];
extern char cpumset_Id[15];
extern char cpucset_Id[15];
extern char cpuwset_Id[15];
extern char gpubset_Id[15];
extern char gpumset_Id[15];
extern char gpucset_Id[15];
extern char gpuwset_Id[15];
extern char ramset_Id[15];
extern char dramset_Id[15];

const char* get_city_name(const char* cityId);
const char* get_weather_description(const char* numtq);
const char* get_wind_description(const char* numfl);
const char* get_wind_direction_description(const char* numfx);
void parse_weather_data(const char* json_data);
void parse_CGRD_data(const char* json_data);


#endif // WEATHER_H