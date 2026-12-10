#ifndef SRC_INCLUDE_APP_BATTERY_H_
#define SRC_INCLUDE_APP_BATTERY_H_

#define LOW_VBAT_MV             2700                        /* below 2700 mV (~16%) - battery low, CR2032 near end of life */
#define BATTERY_TIMER_INTERVAL  TIMEOUT_4HOUR

int32_t batteryCb(void *arg);
bool battery_low();

#endif /* SRC_INCLUDE_APP_BATTERY_H_ */
