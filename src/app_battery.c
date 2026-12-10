#include "tl_common.h"
#include "zcl_include.h"

#include "app_main.h"


static bool battery_low_flag = false;

bool battery_low() {
    return battery_low_flag;
}

/*
 * CR2032 discharge curve, from battery_level_in_percent() in the Nordic nRF5 SDK (app_util.h).
 * A coin cell stays near 2.9-3.0 V for most of its life and drops fast at the end,
 * so a linear mapping reads ~50% when the cell is nearly empty.
 * Returns Zigbee units: 0.5% steps, 0..200 (0xC8).
 */
static uint8_t get_battery_level(uint16_t battery_mv) {
    uint16_t percent;
    if (battery_mv >= 3000) {
        percent = 100;
    } else if (battery_mv > 2900) {
        percent = 100 - ((3000 - battery_mv) * 58) / 100;
    } else if (battery_mv > 2740) {
        percent = 42 - ((2900 - battery_mv) * 24) / 160;
    } else if (battery_mv > 2440) {
        percent = 18 - ((2740 - battery_mv) * 12) / 300;
    } else if (battery_mv > 2100) {
        percent = 6 - ((2440 - battery_mv) * 6) / 340;
    } else {
        percent = 0;
    }
    return percent * 2;
}

int32_t batteryCb(void *arg) {

    uint16_t voltage_raw = drv_get_adc_data();
    uint8_t level = get_battery_level(voltage_raw);
    battery_low_flag = voltage_raw < LOW_VBAT_MV;

    DEBUG(DEBUG_BATTERY_EN, "Voltage_raw: %d\r\n", voltage_raw);
    DEBUG(DEBUG_BATTERY_EN, "Voltage:     %d\r\n", voltage_raw/100);
    DEBUG(DEBUG_BATTERY_EN, "Level:       %d\r\n", level);

    uint8_t voltage = (voltage_raw + 50) / 100;   /* 100 mV units */

    zcl_setAttrVal(APP_ENDPOINT1, ZCL_CLUSTER_GEN_POWER_CFG, ZCL_ATTRID_BATTERY_VOLTAGE, &voltage);
    zcl_setAttrVal(APP_ENDPOINT1, ZCL_CLUSTER_GEN_POWER_CFG, ZCL_ATTRID_BATTERY_PERCENTAGE_REMAINING, &level);

    if(zb_isDeviceJoinedNwk()) {
        TL_SCHEDULE_TASK(forceReportBattery, NULL);
    }

    return 0;
}

