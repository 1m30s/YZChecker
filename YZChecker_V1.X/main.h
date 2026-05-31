
#pragma once

#define ADC_MODE_DEBUG 0
// ADC_DEBUG_MODE
// 0: Normal operation
// 1: For test use
// 2: ADC sample dump into UART

#define ADC_CONVERSION_SIGNAL 0
// 0: Normal operation
// 1: Output adc conv status to PA6 (LUT0)

// Note: Storage size must be multiple of signal wavelength
#if ADC_MODE_DEBUG
#define ADC_STORAGE_SIZE 256 // samples
#else
#define ADC_STORAGE_SIZE 2000 // samples
// ADC_STORAGE_SIZE must be multiple of IQ wave length.
// 2000 samples x 10kHz = 200ms
// Note that total SRAM size is 16kB, 
#endif

#define ADC_RESOLUTION 4096

#define EXT_GAIN -15.667

// Auto range function
#define ADC_OVF_0 128
#define ADC_OVF_1 (ADC_RESOLUTION-128)
#define ADC_UNDER (ADC_RESOLUTION/12)// diff between avg

#define DEBUG_PRINT 1