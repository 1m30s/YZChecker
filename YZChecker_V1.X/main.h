#pragma once

#define APPL_MSG "YZChecker V1.0 [26/06/07] / Y-Logic\n"

#define ADC_MODE_DEBUG 0
// ADC_DEBUG_MODE0
// 0: Normal operation
// 1: For test use
// 2: ADC sample dump into UART

#define ADC_CONVERSION_SIGNAL 0
// 0: Normal operation
// 1: Output adc conv status to PA6 (LUT0)

// ADC buffer length
// Note: Storage size must be multiple of signal wavelength
#if ADC_MODE_DEBUG
#define ADC_STORAGE_SIZE 256 // samples
#else
#define ADC_STORAGE_SIZE 3000 // samples
// ADC_STORAGE_SIZE must be multiple of IQ wave length.
// minimum multiplex : 50Hz and 60Hz = 10Hz (100ms)
// ADC runs 10ksps. 2000 samples x 10kHz = 200ms 
// Note that total SRAM size is 16kB, one sample needs 2kB so ADC_STORAGE_SIZE is up to 4-6k.
#endif

#define ADC_RESOLUTION 4096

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