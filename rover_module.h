/*
 * Author: Rebecca Corder
 * Date: October 1, 2025
 * Header for constants, structures, prototypes (incl. file ops)
 */
#ifndef ROVER_MODULE_H
#define ROVER_MODULE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

/* Configuration */
#define LABEL_MAX_LEN 20
#define M4_FILENAME "sensor_data.txt"

/* Runtime configuration for number of readings */
extern const int   NUM_READINGS;

/* Valid ranges */
extern const float TEMP_MIN;
extern const float TEMP_MAX;
extern const float WIND_MIN;
extern const float DUST_MIN;
extern const float DUST_MAX;
extern const float RADIATION_MIN;

/* Warning thresholds */
extern const float WARN_TEMP;
extern const float WARN_WIND;
extern const float WARN_DUST_LEVEL;
extern const float WARN_RADIATION;
extern const float WARN_DUST_SEV;

/* Data structures */
typedef struct {
    char  label[LABEL_MAX_LEN + 1];
    float temperature;     /* °C */
    float windspeed;       /* m/s */
    float dust_level;      /* % */
    float radiation_level; /* mSv/h */
} SensorData;

typedef struct {
    bool temp;
    bool wind;
    bool dust;
    bool radiation;
    bool shutdown; /* true if critical conditions require shutdown */
} WarningFlags;

/* Step 1: Input collection & validation */
void getSensorDataStruct(SensorData *data, int size);

/* Step 2/3: Calculations */
float calculateAverage(const float *values, int size);
void  computeDustSeverity(const SensorData *data, int size, float *out_dsi);

/* Step 4: Warning logic */
void checkWarnings(const SensorData *data, const float *dsi, int size, WarningFlags *out_flags);

/* Step 5: Formatted results */
void printResults(const SensorData *data,
                  const float *dsi,
                  int size,
                  float avg_temp,
                  float avg_wind,
                  float avg_dsi,
                  const WarningFlags *flags);

/* Step 6: File operations */
void writeDataToFile(const char *filename, const SensorData *data, int size);
void readDataFromFile (const char *filename);

#endif /* M4_ROVER_MODULE_H */
