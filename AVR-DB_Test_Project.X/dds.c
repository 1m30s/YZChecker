/*
 * File:   dds.c
 * Author: Master
 *
 * Created on May 25, 2026, 1:21 AM
 */


#include <avr/io.h>

// Sine Table (2 pi rad)
#define TABLE_SIZE 1024
const uint16_t g_sinTable[TABLE_SIZE] =
{
#include "sin_table.txt"
};
#define DDS_INTERVAL_HZ 80000 // 80 kHz (Timer Interval); should be 16*N
#define ADC_INTERVAL_HZ (DDS_INTERVAL_HZ/16)
// accum
static uint32_t g_accumulator;
static uint16_t g_curPhaseSpeed;

uint16_t DDS_GetNextValue();

// freq: frequency in Hz
void DDS_SetPhaseSpeed(uint16_t freq)
{
	// freq -> phaseSpeed
	uint16_t ps;
	ps = (uint32_t) freq * TABLE_SIZE * 256 / ADC_INTERVAL_HZ;
	g_curPhaseSpeed = ps;
//	
//	// Update ADC Reference Signal
//	uint16_t i;
//	for(i=0; i<sizeof(g_adcRefSignal)/sizeof(g_adcRefSignal[0]); i++)
//	{
//		g_adcRefSignal[i] = (int16_t)DDS_GetNextValue() - 512; // unsigned -> signed
//	}
//	g_adcRefI = g_adcRefSignal;
//	uint16_t idx = ADC_INTERVAL_HZ / freq / 4; // 90d index
//	g_adcRefQ = &g_adcRefSignal[idx];
//	
	ps = (uint32_t) freq * TABLE_SIZE * 256 / DDS_INTERVAL_HZ;
	g_curPhaseSpeed = ps;
}

uint16_t DDS_GetNextValue() 
{
	g_accumulator = (g_accumulator + g_curPhaseSpeed) % ((uint32_t)TABLE_SIZE << 8);
	return g_sinTable[(uint16_t) (g_accumulator >> 8)];

	static uint16_t a;
	a ^= 0x3FF;
	return a;
}
