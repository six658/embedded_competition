
#ifndef SGP30_H
#define SGP30_H

#include "ohos_types.h"
#include <stdint.h>

/**
 * @brief Initialize SGP30 sensor
 * @return Returns IOT_SUCCESS if successful, otherwise returns an error code
 */
uint32_t Sgp30Init(void);

/**
 * @brief Measure air quality (CO2 and TVOC)
 * @param co2 Pointer to store CO2 concentration (in ppm)
 * @param tvoc Pointer to store TVOC concentration (in ppb)
 * @return Returns IOT_SUCCESS if successful, otherwise returns an error code
 */
uint32_t Sgp30MeasureAirQuality(uint16_t *co2, uint16_t *tvoc);

#endif // SGP30_H
