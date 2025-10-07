/*
 * Author: Rebecca Corder
 * Date: October 1, 2025
 * Description: Input, calculations, warnings, printing, and secure file ops
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>      /* For DevSecOps-friendly diagnostics */
#include "rover_module.h"

/* Define configuration & thresholds */
const int   NUM_READINGS   = 5;

const float TEMP_MIN       = -100.0f;
const float TEMP_MAX       =  100.0f;
const float WIND_MIN       =    0.0f;
const float DUST_MIN       =    0.0f;
const float DUST_MAX       =  100.0f;
const float RADIATION_MIN  =    0.0f;

const float WARN_TEMP      =   50.0f;
const float WARN_WIND      =   40.0f;
const float WARN_DUST_LEVEL=   75.0f;
const float WARN_RADIATION =    5.0f;
const float WARN_DUST_SEV  =   80.0f;

/* Internal helpers (not exported) */
static bool safe_getline(char *buf, size_t size) {
    if (!buf || size == 0) return false;
    if (fgets(buf, (int)size, stdin) == NULL) return false; /* FIO37-C: don't assume fgets() returns a nonempty string */
    size_t len = strlen(buf);
    if (len && buf[len - 1] == '\n') buf[len - 1] = '\0';
    return true;
}

static float prompt_get_float(const char *prompt, float min, float max) {
    char line[128];
    char *end = NULL;

    for (;;) {
        if (prompt) fputs(prompt, stdout); /* FIO30-C: constant format string */
        if (!safe_getline(line, sizeof line)) {
            clearerr(stdin);
            puts("Input error. Please try again.");
            continue;
        }

        char *p = line;
        while (*p && isspace((unsigned char)*p)) ++p;
        if (*p == '\0') {
            puts("No input provided. Please enter a number.");
            continue;
        }

        errno = 0;
        float val = strtof(p, &end);
        if (end == p || errno == ERANGE) {
            puts("Invalid number. Please enter a valid numeric value.");
            continue;
        }
        while (*end && isspace((unsigned char)*end)) ++end;
        if (*end != '\0') {
            puts("Unexpected characters after number. Enter only a number.");
            continue;
        }
        if (val < min || val > max) {
            printf("Value out of range (%.2f–%.2f). Re-enter.\n", min, max);
            continue;
        }
        return val;
    }
}

/* Step 1: Input collection & validation */
void getSensorDataStruct(SensorData *data, int size) {
    if (!data || size <= 0) return;

    puts("MEDA Rover - Milestone 4");
    printf("Collecting %d readings. Provide a short label (max %d chars) for each.\n\n",
           size, LABEL_MAX_LEN);

    for (int i = 0; i < size; ++i) {
        char line[128];

        printf("Reading %d label: ", i + 1);
        if (!safe_getline(line, sizeof line)) {
            snprintf(data[i].label, sizeof data[i].label, "Reading%d", i + 1);
        } else {
            /* Copy up to LABEL_MAX_LEN, null-terminate */
            strncpy(data[i].label, line, LABEL_MAX_LEN);
            data[i].label[LABEL_MAX_LEN] = '\0';
        }

        char prompt[128];
        snprintf(prompt, sizeof prompt, "Enter Temperature %d (%.1f to %.1f °C): ",
                 i + 1, TEMP_MIN, TEMP_MAX);
        data[i].temperature = prompt_get_float(prompt, TEMP_MIN, TEMP_MAX);

        snprintf(prompt, sizeof prompt, "Enter Windspeed %d (>= %.1f m/s): ",
                 i + 1, WIND_MIN);
        data[i].windspeed = prompt_get_float(prompt, WIND_MIN, 1.0e9f);

        snprintf(prompt, sizeof prompt, "Enter Dust Level %d (%.1f–%.1f %%): ",
                 i + 1, DUST_MIN, DUST_MAX);
        data[i].dust_level = prompt_get_float(prompt, DUST_MIN, DUST_MAX);

        snprintf(prompt, sizeof prompt, "Enter Radiation Level %d (>= %.1f mSv/h): ",
                 i + 1, RADIATION_MIN);
        data[i].radiation_level = prompt_get_float(prompt, RADIATION_MIN, 1.0e9f);

        puts("");
    }
}

/* Step 2/3: Calculations */
float calculateAverage(const float *values, int size) {
    if (!values || size <= 0) return 0.0f;
    double sum = 0.0;
    for (int i = 0; i < size; ++i) sum += values[i];
    return (float)(sum / (double)size);
}

void computeDustSeverity(const SensorData *data, int size, float *out_dsi) {
    if (!data || !out_dsi || size <= 0) return;
    for (int i = 0; i < size; ++i) {
        /* Simple model: dust amplified by wind factor */
        out_dsi[i] = data[i].dust_level * (1.0f + (data[i].windspeed / 100.0f));
    }
}

/* Step 4: Warning logic */
void checkWarnings(const SensorData *data, const float *dsi, int size, WarningFlags *out_flags) {
    if (!data || !dsi || !out_flags || size <= 0) return;

    WarningFlags f = { false, false, false, false, false };
    for (int i = 0; i < size; ++i) {
        if (data[i].temperature      > WARN_TEMP)      f.temp      = true;
        if (data[i].windspeed        > WARN_WIND)      f.wind      = true;
        if (data[i].dust_level       > WARN_DUST_LEVEL)f.dust      = true;
        if (data[i].radiation_level  > WARN_RADIATION) f.radiation = true;
        if (dsi[i]                   > WARN_DUST_SEV)  f.dust      = true;
    }
    if (f.temp || f.radiation) f.shutdown = true;

    *out_flags = f;
}

/* Step 5: Output */
void printResults(const SensorData *data,
                  const float *dsi,
                  int size,
                  float avg_temp,
                  float avg_wind,
                  float avg_dsi,
                  const WarningFlags *flags)
{
    if (!data || !dsi || !flags || size <= 0) return;

    puts("\nEntered Sensor Data");
    puts("-----------------------------------------------------------------------------------------------------");
    printf("| %-3s | %-20s | %-13s | %-12s | %-9s | %-15s | %-7s |\n",
           "#", "Label", "Temperature", "Windspeed", "Dust(%)", "Radiation", "DSI");
    puts("-----------------------------------------------------------------------------------------------------");
    for (int i = 0; i < size; ++i) {
        printf("| %3d | %-20s | %9.2f °C | %8.2f m/s | %7.2f %% | %9.2f mSv/h | %7.2f |\n",
               i + 1,
               data[i].label,
               data[i].temperature,
               data[i].windspeed,
               data[i].dust_level,
               data[i].radiation_level,
               dsi[i]);
    }
    puts("-----------------------------------------------------------------------------------------------------");
    printf("Average Temperature : %.2f °C\n",  avg_temp);
    printf("Average Windspeed   : %.2f m/s\n", avg_wind);
    printf("Average Dust Severity Index : %.2f\n", avg_dsi);

    puts("\nSystem Warnings:");
    if (flags->temp)      printf("- Temperature exceeds safe limits (> %.2f °C).\n",   WARN_TEMP);
    if (flags->wind)      printf("- Windspeed exceeds safe limits (> %.2f m/s).\n",    WARN_WIND);
    if (flags->dust)      printf("- Dust level / Dust Severity Index exceeds limits.\n");
    if (flags->radiation) printf("- Radiation exceeds safe limits (> %.2f mSv/h).\n",  WARN_RADIATION);
    if (!(flags->temp || flags->wind || flags->dust || flags->radiation)) {
        puts("All systems nominal. No warnings detected.");
    }

    printf("\nSystem Status: ");
    if (flags->shutdown) {
        puts("SHUTDOWN REQUIRED - take immediate protective actions.");
    } else if (flags->dust) {
        puts("OPERATIONAL WITH CAUTION - dust mitigation recommended.");
    } else {
        puts("OPERATIONAL - no critical conditions detected.");
    }
}

/* Step 6: File Operations (secure, with error diagnostics) */
void writeDataToFile(const char *filename, const SensorData *data, int size) {
    if (!filename || !data || size <= 0) {
        fputs("writeDataToFile: invalid arguments.\n", stderr);
        return;
    }

    errno = 0;
    FILE *file = fopen(filename, "w"); /* FIO42-C: This will be closed later */
    if (file == NULL) {
        perror("Error opening file for write");
        return;
    }

    /* Write a simple, readable, structured table */
    if (fprintf(file,
                "# MEDA Sensor Data (M4)\n"
                "# idx,label,temperature_C,windspeed_mps,dust_pct,radiation_mSvph,DSI\n") < 0) {
        perror("Error writing header");
        fclose(file);
        return;
    }

    /* Recompute DSI locally to persist alongside raw values */
    for (int i = 0; i < size; ++i) {
        float dsi = data[i].dust_level * (1.0f + (data[i].windspeed / 100.0f));
        if (fprintf(file, "%d,%s,%.2f,%.2f,%.2f,%.2f,%.2f\n",
                    i + 1,
                    data[i].label,
                    data[i].temperature,
                    data[i].windspeed,
                    data[i].dust_level,
                    data[i].radiation_level,
                    dsi) < 0) {
            perror("Error writing row");
            fclose(file);
            return;
        }
    }

    if (fclose(file) == EOF) {
        perror("Error closing file after write");
    }
}

void readDataFromFile(const char *filename) {
    if (!filename) {
        fputs("readDataFromFile: invalid filename.\n", stderr);
        return;
    }

    errno = 0;
    FILE *file = fopen(filename, "r");
    if (file == NULL) {
        perror("Error opening file for read");
        return;
    }

    char buffer[256]; /* FIO37-C: don't assume nonempty */
    puts("\nStored Sensor Data (verifying persisted output):");
    while (fgets(buffer, sizeof buffer, file) != NULL) {
        fputs(buffer, stdout); /* FIO30-C: constant format string */
    }

    if (ferror(file)) {
        perror("Error while reading file");
        clearerr(file);
    }

    if (fclose(file) == EOF) {
        perror("Error closing file after read");
    }
}
