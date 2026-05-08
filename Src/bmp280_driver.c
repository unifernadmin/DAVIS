#include "bmp280_driver.h"

/* ---------- Calibration ---------- */
static uint16_t dig_T1;
static int16_t  dig_T2, dig_T3;
static uint16_t dig_P1;
static int16_t  dig_P2, dig_P3, dig_P4, dig_P5;
static int16_t  dig_P6, dig_P7, dig_P8, dig_P9;

static int32_t t_fine;

/* ---------- Raw data ---------- */
static int32_t adc_T;
static int32_t adc_P;

/* ---------- Internal functions ---------- */
static void BMP280_WriteReg(uint8_t reg, uint8_t data);
static void BMP280_ReadRegs(uint8_t reg, uint8_t *buf, uint8_t len);
static void BMP280_ReadRawTemperature(void);
static void BMP280_ReadRawPressure(void);

/* ---------- Init ---------- */
void BMP280_Init(void)
{
    uint8_t calib[24];

    /* Configure BMP280 */
    BMP280_WriteReg(REG_CTRL_MEAS, 0x27);   // Temp x1, Press x1, Normal mode
    BMP280_WriteReg(REG_CONFIG,    0xA0);   // Standby/filter config

    /* Read full calibration block */
    BMP280_ReadRegs(REG_CALIB_START, calib, 24);

    /* Temperature calibration */
    dig_T1 = (uint16_t)(calib[1]  << 8 | calib[0]);
    dig_T2 = (int16_t) (calib[3]  << 8 | calib[2]);
    dig_T3 = (int16_t) (calib[5]  << 8 | calib[4]);

    /* Pressure calibration */
    dig_P1 = (uint16_t)(calib[7]  << 8 | calib[6]);
    dig_P2 = (int16_t) (calib[9]  << 8 | calib[8]);
    dig_P3 = (int16_t) (calib[11] << 8 | calib[10]);
    dig_P4 = (int16_t) (calib[13] << 8 | calib[12]);
    dig_P5 = (int16_t) (calib[15] << 8 | calib[14]);
    dig_P6 = (int16_t) (calib[17] << 8 | calib[16]);
    dig_P7 = (int16_t) (calib[19] << 8 | calib[18]);
    dig_P8 = (int16_t) (calib[21] << 8 | calib[20]);
    dig_P9 = (int16_t) (calib[23] << 8 | calib[22]);
}

/* ---------- Write one register ---------- */
static void BMP280_WriteReg(uint8_t reg, uint8_t data)
{
    BMP280_CS_LOW();

    SPI_Transfer(SPI1, reg & 0x7F);   // Write mode
    SPI_Transfer(SPI1, data);

    BMP280_CS_HIGH();
}

/* ---------- Read multiple registers ---------- */
static void BMP280_ReadRegs(uint8_t reg, uint8_t *buf, uint8_t len)
{
    uint8_t i;

    BMP280_CS_LOW();

    SPI_Transfer(SPI1, reg | 0x80);   // Read mode

    for (i = 0; i < len; i++)
    {
        buf[i] = SPI_Transfer(SPI1, 0x00);
    }

    BMP280_CS_HIGH();
}

/* ---------- Read raw temperature ---------- */
static void BMP280_ReadRawTemperature(void)
{
    uint8_t buf[3];

    BMP280_ReadRegs(REG_TEMP_MSB, buf, 3);

    adc_T = ((int32_t)buf[0] << 12) |
            ((int32_t)buf[1] << 4)  |
            ((int32_t)buf[2] >> 4);
}

/* ---------- Read raw pressure ---------- */
static void BMP280_ReadRawPressure(void)
{
    uint8_t buf[3];

    BMP280_ReadRegs(REG_PRESS_MSB, buf, 3);

    adc_P = ((int32_t)buf[0] << 12) |
            ((int32_t)buf[1] << 4)  |
            ((int32_t)buf[2] >> 4);
}

/* ---------- Get temperature ---------- */
float BMP280_GetTemperature(void)
{
    int32_t var1, var2;
    float temperature;

    BMP280_ReadRawTemperature();

    var1 = ((((adc_T >> 3) - ((int32_t)dig_T1 << 1))) * ((int32_t)dig_T2)) >> 11;

    var2 = (((((adc_T >> 4) - ((int32_t)dig_T1)) *
              ((adc_T >> 4) - ((int32_t)dig_T1))) >> 12) *
              ((int32_t)dig_T3)) >> 14;

    t_fine = var1 + var2;

    temperature = (t_fine * 5 + 128) >> 8;
    return temperature / 100.0f;
}

/* ---------- Get pressure ---------- */
float BMP280_GetPressure(void)
{
    int64_t var1, var2, p;

    /* MUST update temperature first for correct t_fine */
    BMP280_GetTemperature();
    BMP280_ReadRawPressure();

    var1 = ((int64_t)t_fine) - 128000;
    var2 = var1 * var1 * (int64_t)dig_P6;
    var2 = var2 + ((var1 * (int64_t)dig_P5) << 17);
    var2 = var2 + (((int64_t)dig_P4) << 35);

    var1 = ((var1 * var1 * (int64_t)dig_P3) >> 8) +
           ((var1 * (int64_t)dig_P2) << 12);

    var1 = (((((int64_t)1) << 47) + var1) * ((int64_t)dig_P1)) >> 33;

    if (var1 == 0)
        return 0;

    p = 1048576 - adc_P;
    p = (((p << 31) - var2) * 3125) / var1;

    var1 = (((int64_t)dig_P9) * (p >> 13) * (p >> 13)) >> 25;
    var2 = (((int64_t)dig_P8) * p) >> 19;

    p = ((p + var1 + var2) >> 8) + (((int64_t)dig_P7) << 4);

    return (float)p / 25600.0f;   // hPa
}
