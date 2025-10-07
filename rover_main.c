/*
 * Author: Rebecca Corder
 * Date: October 1, 2025
 * Main program integrating modular logic + file ops
 */

#include <stdio.h>
#include <stdlib.h>
#include "rover_module.h"

int main(void) {
    /* Step 1: Dynamic allocation */
    if (NUM_READINGS <= 0 || NUM_READINGS > 1000) {
        fputs("Configuration error: NUM_READINGS out of valid range.\n", stderr);
        return 1;
    }

    SensorData *readings = (SensorData *)calloc((size_t)NUM_READINGS, sizeof *readings);
    if (!readings) {
        fputs("Memory allocation failed for sensor data.\n", stderr);
        return 1;
    }

    float *dsi = (float *)calloc((size_t)NUM_READINGS, sizeof *dsi);
    if (!dsi) {
        fputs("Memory allocation failed for DSI array.\n", stderr);
        free(readings);
        return 1;
    }

    /* Step 2: Collect & validate input */
    getSensorDataStruct(readings, NUM_READINGS);

    /* Step 3: Calculations */
    float *temps = (float *)malloc(sizeof(float) * (size_t)NUM_READINGS);
    float *winds = (float *)malloc(sizeof(float) * (size_t)NUM_READINGS);
    if (!temps || !winds) {
        fputs("Memory allocation failed for temporary arrays.\n", stderr);
        free(temps); free(winds); free(dsi); free(readings);
        return 1;
    }
    for (int i = 0; i < NUM_READINGS; ++i) {
        temps[i] = readings[i].temperature;
        winds[i] = readings[i].windspeed;
    }

    float avg_temp = calculateAverage(temps, NUM_READINGS);
    float avg_wind = calculateAverage(winds, NUM_READINGS);
    computeDustSeverity(readings, NUM_READINGS, dsi);
    float avg_dsi = calculateAverage(dsi, NUM_READINGS);

    /* Step 4: Warning logic */
    WarningFlags flags;
    checkWarnings(readings, dsi, NUM_READINGS, &flags);

    /* Step 5: Print results */
    printResults(readings, dsi, NUM_READINGS, avg_temp, avg_wind, avg_dsi, &flags);

    /* Step 6: Write → Read-Back verification (DevSecOps: diagnostics + validation) */
    writeDataToFile(M4_FILENAME, readings, NUM_READINGS);
    readDataFromFile (M4_FILENAME);

    /* Step 7: Free memory */
    free(temps); temps = NULL;
    free(winds); winds = NULL;
    free(dsi);   dsi   = NULL;
    free(readings); readings = NULL;

    return 0;
}
