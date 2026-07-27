/* 
 * File:   iir_filter.h
 * Author: H.Yamada
 *
 * Created on 2026/07/26, 23:22
 */

#include "main.h"
#include "iir_filter.h"

// Calculated IIR band pass filter
// The center frequency is 
//  50,60,100,200,500,1000,2000
// Hz where sample rate is 1 kHz 
#define FILTER_IDX_SIZE 7
#define FILTER_ORDER 2

const int16_t g_iirFilterCoeffPreset[FILTER_IDX_SIZE*(FILTER_ORDER+1)*2] = { // The order is b0, b1, b2, a0, a1, a2
401, 0, -401, 16384, -31722, 15580, // 50Hz
336, 0, -336, 16384, -31926, 15711, 
203, 0, -203, 16384, -32300, 15977, // 100
102, 0, -102, 16384, -32547, 16179, // 200
41, 0, -41, 16384, -32683, 16301, // 500
20, 0, -20, 16384, -32726, 16342, // 1k
10, 0, -10, 16384, -32747, 16363, // 2k
};
static int16_t g_iirFilterCoeff[(FILTER_ORDER+1)*2]; // y[-2], y[-1], 
static int16_t g_iirSampleX[FILTER_ORDER];  // for second order filter
static int32_t g_iirSampleY[FILTER_ORDER];  // 

// Initialize IIR filter using pre-defined index.
void IIR_Init(uint8_t iir_idx)
{
	uint8_t i;
	for(i=0; i<(FILTER_ORDER+1)*2; i++){
		g_iirFilterCoeff[i] = g_iirFilterCoeffPreset[(FILTER_ORDER+1)*2*iir_idx + i];
	}
	IIR_ClearBuffer();
}
void IIR_ClearBuffer()
{
	uint8_t i;
	for(i=0; i<FILTER_ORDER; i++) {
		g_iirSampleX[i] = 0;
		g_iirSampleY[i] = 0;
	}
}
// Apply IIR filter and overwrite by filtered sample.
void IIR_Apply(int16_t* sample, uint16_t length)
{
	int16_t d;
	uint16_t i;
	int32_t val;
	
	for(i=0; i<length; i++)
	{
		int16_t x0 = ((int16_t)sample[i]-IIR_DC_OFFSET);
		
		val = (int32_t)g_iirFilterCoeff[0] * x0; // b0*x0
		//val += g_iirFilterCoeff[1] * g_iirSampleX[0] ; // b1*x1
		val += (int32_t)g_iirFilterCoeff[2] * g_iirSampleX[1] ; // b2*x2
		val -= ((int32_t)g_iirFilterCoeff[4] * g_iirSampleY[0]) / 16 ; // a1*y1
		val -= ((int32_t)g_iirFilterCoeff[5] * g_iirSampleY[1]) / 16 ; // a2*y2

		// Store keeping 32bit value
		g_iirSampleX[1] = g_iirSampleX[0];
		g_iirSampleX[0] = x0;

		g_iirSampleY[1] = g_iirSampleY[0];
		g_iirSampleY[0] = val / 1024;
		
		d = val / 16384; // divide by a0
		
		sample[i] = d;
	}
	
}



