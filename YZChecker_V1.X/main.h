#pragma once

#define APPL_MSG "YZChecker V1.1 [26/07/25] / Y-Logic\n"

#define ADC_MODE_DEBUG 0
// ADC_DEBUG_MODE0
// 0: Normal operation
// 1: For test use
// 2: ADC sample dump into UART
// 3: Normal operation + dump ADC samples at every conversion

#define ADC_CONVERSION_SIGNAL 0
// 0: Normal operation
// 1: Output adc conv status to PA6 (LUT0)

// Use IIR filter for preprocess -> runtime config
#define IIR_FILTER_ENABLE 1

// ADC buffer length
// Note: Storage size must be multiple of signal wavelength
#if (ADC_MODE_DEBUG == 1 || ADC_MODE_DEBUG == 2)
#define ADC_LEADING_SIZE  0 // how many samples throw away by filter
#define ADC_STORAGE_SIZE 400 // samples
#define ADC_AVERAGE_SIZE 400 // profile length
#else
#define ADC_LEADING_SIZE  (IIR_FILTER_ENABLE * 256) // how many extra samples needed for impluse filter
#define ADC_STORAGE_SIZE 1000 // samples
#define ADC_AVERAGE_SIZE 512 // profile length

// ADC_STORAGE_SIZE must be multiple of IQ wave length.
// minimum multiplex : 50Hz and 60Hz = 10Hz (100ms)
// ADC runs 10ksps. 2000 samples x 10kHz = 200ms 
// Note that total SRAM size is 16kB, one sample needs 2kB so ADC_STORAGE_SIZE is up to 4-6k.
#endif

// 12bit ADC
#define ADC_RESOLUTION 4096

// do not use diff adc for AVR-DB
#define USE_DIFF_ADC 0

// Gain on external opamp --> Use g_extAmpGain value
#define EXT_GAIN (-15.667)

// External divider ratio
#define EXT_DIV (11.0)

// Auto range function
#define ADC_OVF_0 128
#define ADC_OVF_1 (ADC_RESOLUTION-128)
#define ADC_UNDER (ADC_RESOLUTION/20)// diff between avg

// Auto shutdown function
#define AUTO_SHUTDOWN 300 // sec

#define DEBUG_PRINT 1

