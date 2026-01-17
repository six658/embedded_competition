#===============================================================================
# Copyright (C) 2024 HiHope Open Source Organization .
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#     http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.
#===============================================================================
if(DEFINED CONFIG_SAMPLE_SUPPORT_Cabinet)
    set(SOURCES "${SOURCES}" "${CMAKE_CURRENT_SOURCE_DIR}/Cabinet/src/SLE_WiFi_Coexist_Server_adv.c" "${CMAKE_CURRENT_SOURCE_DIR}/Cabinet/src/SLE_WiFi_Coexist_Server.c" "${CMAKE_CURRENT_SOURCE_DIR}/Cabinet/src/WiFi_SoftAP.c" "${CMAKE_CURRENT_SOURCE_DIR}/Cabinet/inc" PARENT_SCOPE)
set(SOURCES_LIST
    ${CMAKE_CURRENT_SOURCE_DIR}/Cabinet/wifi/wifi_connect.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Cabinet/mqtt_demo.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Cabinet/Opendoor/open_door.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Cabinet/cjson/cjson_demo.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Cabinet/environment/aht20_test.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Cabinet/environment/ssd1306_fonts.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Cabinet/environment/ssd1306.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Cabinet/environment/sht31.c
)
set(HEADER_LIST
    ${CMAKE_CURRENT_SOURCE_DIR}/Cabinet/wifi 
    ${CMAKE_CURRENT_SOURCE_DIR}/Cabinet/cjson
    ${CMAKE_CURRENT_SOURCE_DIR}/Cabinet/environment
    ${CMAKE_CURRENT_SOURCE_DIR}/Cabinet/Opendoor
)    
elseif(DEFINED CONFIG_SAMPLE_SUPPORT_SLE_WIFI_COEXIST_CLIENT)
    set(SOURCES "${SOURCES}" "${CMAKE_CURRENT_SOURCE_DIR}/SLE_WiFi_Coexist_Client/src/SLE_WiFi_Coexist_Client.c" "${CMAKE_CURRENT_SOURCE_DIR}/SLE_WiFi_Coexist_Client/src/WiFi_STA.c" "${CMAKE_CURRENT_SOURCE_DIR}/SLE_WiFi_Coexist_Server/inc" PARENT_SCOPE)

set(SOURCES "${SOURCES}" "${CMAKE_CURRENT_SOURCE_DIR}/mq3.c" "${CMAKE_CURRENT_SOURCE_DIR}/ssd1306_fonts.c" "${CMAKE_CURRENT_SOURCE_DIR}/ssd1306.c" "${CMAKE_CURRENT_SOURCE_DIR}/gpiomq3.c" "${CMAKE_CURRENT_SOURCE_DIR}/RGB.c" "${CMAKE_CURRENT_SOURCE_DIR}/sht31.c"PARENT_SCOPE)
endif()


