/* 
 * File:   iir_filter.h
 * Author: H.Yamada
 * Fixed point IIR filter
 * This library uses pre-calculated filter coefficients.
 * 
 * Created on 2026/07/26, 23:22
 */

#ifndef IIR_FILTER_H
#define	IIR_FILTER_H

#ifdef	__cplusplus
extern "C" {
#endif

#include <stdint.h>
	
//
#define IIR_SAMPLE_FS	4096
#define IIR_DC_OFFSET	2048
	
// Initialize IIR filter using pre-defined index.
void IIR_Init(uint8_t iir_idx);

void IIR_ClearBuffer();

// Apply IIR filter and overwrite by filtered sample.
// Input is raw adc value (unsigned) and output is filtered value (signed)
// Input DC offset is defined by IIR_DC_OFFSET.
// We want to use 2 different filter instances.
// To minimize overhead here uses two separate functions.
void IIR_Apply(int16_t* sample, uint16_t length);

// To get filtered samples:
// |----input---|
//   -> IIR_Apply()
// |---output---|
//   -> Truncate heading samples
//    |--tr.out-|

#ifdef	__cplusplus
}
#endif

#endif	/* IIR_FILTER_H */

