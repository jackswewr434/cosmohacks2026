#pragma once
#include <Wire.h>
#include "servercomm.h"
#include <Adafruit_BME680.h>

#define I2C_SDA 18
#define I2C_SCL 19
#define SEALEVELPRESSURE_HPA (1013.25)

Adafruit_BME680 bme(&Wire);
float lastEco2 = NAN;
float cleanGasOhms = 50000.0f;

void bmeInit() {
    Wire.begin(I2C_SDA, I2C_SCL);

    if (!bme.begin(0x77)) {
        Serial.println("Could not find a valid sensor!");
        ledError();
        return;
    }

    bme.setTemperatureOversampling(BME680_OS_8X);
    bme.setHumidityOversampling(BME680_OS_2X);
    bme.setPressureOversampling(BME680_OS_4X);
    bme.setIIRFilterSize(BME680_FILTER_SIZE_3);
    bme.setGasHeater(320, 150);
}

void bmeReading() {
    static unsigned long lastRead = 0;
    if (millis() - lastRead < 3000) return;
    lastRead = millis();

    unsigned long endTime = bme.beginReading();
    if (endTime == 0) {
        Serial.println("Failed to begin reading");
        return;
    }

    if (!bme.endReading()) {
        Serial.println("Failed to complete reading");
        return;
    }

    float gasOhms = bme.gas_resistance;
    if (gasOhms > cleanGasOhms) {
        cleanGasOhms = gasOhms;
    }

    float ratio = cleanGasOhms / max(gasOhms, 1.0f);
    lastEco2 = constrain(400.0f * pow(ratio, 1.5f), 400.0f, 5000.0f);

    Serial.print("Pressure: ");
    Serial.print(bme.pressure / 100.0);
    Serial.println(" hPa");

    Serial.print("Gas = ");
    Serial.print(gasOhms / 1000.0);
    Serial.println(" KOhms");

    Serial.print("Approx. Altitude = ");
    Serial.print(bme.readAltitude(SEALEVELPRESSURE_HPA));
    Serial.println(" m");

    Serial.print("Est. eCO2 = ");
    Serial.print(lastEco2);
    Serial.println(" ppm");
}
