#include <Wire.h>
#include <Adafruit_BME680.h>
#include <bme68x.h>
#include <bme68x_defs.h>

#define I2C_SDA 18
#define I2C_SCL 19
#define SEALEVELPRESSURE_HPA (1013.25)

Adafruit_BME680 bme(&Wire);

void bmeInit() {
    Wire.begin(I2C_SDA, I2C_SCL);

    if (!bme.begin(0x77)) {
        Serial.println("Could not find a valid sensor!");
        while (1);
    }
    bme.setTemperatureOversampling(BME680_OS_NONE);
    bme.setHumidityOversampling(BME680_OS_NONE); //will change later i just want to get ecO2 readings for now
    bme.setPressureOversampling(BME680_OS_4X);
    bme.setIIRFilterSize(BME680_FILTER_SIZE_3);
    bme.setGasHeater(320, 150);
}

void bmeReading() {
    unsigned long endTime = bme.beginReading();
    if (endTime == 0) {
        Serial.println("Failed to begin reading");
        return;
    }

    if (!bme.endReading()) {
        Serial.println("Failed to complete reading");
        return;
    }

    Serial.print("Pressure: ");
    Serial.print(bme.pressure / 100.0);
    Serial.println(" hPa");

    Serial.print("Gas = ");
    Serial.print(bme.gas_resistance / 1000.0);
    Serial.println(" KOhms");

    Serial.print(F("Approx. Altitude = "));
    Serial.print(bme.readAltitude(SEALEVELPRESSURE_HPA));
    Serial.println(F(" m"));
}
