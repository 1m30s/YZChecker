 /*
 * MAIN Generated Driver File
 * 
 * @file main.c
 * 
 * @defgroup main MAIN
 * 
 * @brief This is the generated driver implementation file for the MAIN driver.
 *
 * @version MAIN Driver Version 1.0.2
 *
 * @version Package Version: 3.1.2
*/

/*
? [2025] Microchip Technology Inc. and its subsidiaries.

    Subject to your compliance with these terms, you may use Microchip 
    software and any derivatives exclusively with Microchip products. 
    You are responsible for complying with 3rd party license terms  
    applicable to your use of 3rd party software (including open source  
    software) that may accompany Microchip software. SOFTWARE IS ?AS IS.? 
    NO WARRANTIES, WHETHER EXPRESS, IMPLIED OR STATUTORY, APPLY TO THIS 
    SOFTWARE, INCLUDING ANY IMPLIED WARRANTIES OF NON-INFRINGEMENT,  
    MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE. IN NO EVENT 
    WILL MICROCHIP BE LIABLE FOR ANY INDIRECT, SPECIAL, PUNITIVE, 
    INCIDENTAL OR CONSEQUENTIAL LOSS, DAMAGE, COST OR EXPENSE OF ANY 
    KIND WHATSOEVER RELATED TO THE SOFTWARE, HOWEVER CAUSED, EVEN IF 
    MICROCHIP HAS BEEN ADVISED OF THE POSSIBILITY OR THE DAMAGES ARE 
    FORESEEABLE. TO THE FULLEST EXTENT ALLOWED BY LAW, MICROCHIP?S 
    TOTAL LIABILITY ON ALL CLAIMS RELATED TO THE SOFTWARE WILL NOT 
    EXCEED AMOUNT OF FEES, IF ANY, YOU PAID DIRECTLY TO MICROCHIP FOR 
    THIS SOFTWARE.
*/
#include <avr/io.h>
//#include <avr/ioavr128db28.h>

#include "mcc_generated_files/system/system.h"
#include "util/delay.h"
#include "avr/pgmspace.h"
#include "avr/sleep.h"
#include "avr/eeprom.h"

#include "main.h"
#include "iir_filter.h"

#include "AQM1248/AQM1248_Driver.h"
#include "YSwitchProc.h"

struct sEEPData{
	uint8_t d[16];
};
struct sEEPData EEMEM e_structData;
uint8_t EEMEM e_data = 0;

/*
    Main application
*/

//static int16_t g_adcRefSignal[ADC_STORAGE_SIZE];
//static int16_t* g_adcRefI, * g_adcRefQ;
//static uint16_t g_refSignalSize;

// --> No ref signal and not use DDS, use pre-calculated buffer to simplify irq routine


void _CheckSectionTime(){LCD_CS_SetLow(); _delay_us(10); LCD_CS_SetHigh();}

/////////////////////////////////////////////////////////
// DDS
/////////////////////////////////////////////////////////
#define FREQ_LIST_LENGTH 7
#define FREQ_IDX_100HZ   2
const uint16_t g_freqList[]       = {50,60,100,200,500,1000,2000};

// Compensation for ADC sampling timing (comp3)
#define COMP3_EN 1
const float g_adcCompensationRe[] = {1.000,1.000,1.000,0.999,0.992,0.969,0.876};
const float g_adcCompensationIm[] = {-0.013,-0.015,-0.025,-0.050,-0.125,-0.249,-0.482};

// Compensation for coupling capacitor
// Multiply (1+i g_phaseCompensation[], which is reactance) over measured signal
// Primary coupling cap + amplifier
//const float g_phaseCompensation[] = {0.677,	0.564,	0.339,	0.169,	0.068,	0.034,	0.017}; // 47k, 100nF
//const float g_phaseCompensation1[] = {0.226,	0.188,	0.113,	0.056,	0.023,	0.011,	0.006}; // 300k, 47nF
#define EXT_AMP_EN 1
const float g_extAmpGainRe[] = {-14.91,-15.13,-15.47,-15.62,-15.66,-15.66,-15.67};
const float g_extAmpGainIm[] = {3.365, 2.847, 1.746, 0.881, 0.353, 0.177, 0.088};


// Secondary coupling cap (comp2)
#define COMP2_EN 1
const float g_phaseCompensation2[] = {-0.036, -0.030,	-0.018,	-0.009,	-0.004,	-0.002,	-0.001}; // 4k, 22uF

// Default value of pStatus->outputImp
const float g_outImpRe = 10000.0;
const float g_outImpIm[] = {6776.0, 5646.7, 3388.0, 1694.0, 677.6, 338.8, 169.4}; // 470nF, 50-2kHz

extern const uint16_t* g_ddsList[];
extern const int16_t* g_sinList[];
extern const int16_t* g_cosList[];

const uint16_t* g_ddsRef;//
const int16_t* g_adcRefI;
const int16_t* g_adcRefQ;

/////////////////////////////////////////////////////////
// ADC
/////////////////////////////////////////////////////////
static uint16_t g_adcResult[8];
// 10ksps (100us) x 1024 samples -> sufficient for 100Hz sine wave 
static int16_t g_adcStorage1[ADC_STORAGE_SIZE + ADC_LEADING_SIZE]; // AIN3/2/5 (MEASURE)
//static int16_t g_adcStorage2[ADC_STORAGE_SIZE + ADC_LEADING_SIZE]; // AIN4 (COMP)
static int16_t g_adcStorage3[ADC_STORAGE_SIZE + ADC_LEADING_SIZE]; // AIN7 (REF)
volatile uint8_t  g_adcResultReady;
volatile uint8_t g_adcStop;

uint8_t g_curRange  = 0;
#define CH_MAX 2
uint8_t g_pgaLevel  = 0; // 0: x1, 1: x15, 2: x225
//uint8_t g_measureCh = 5; // Measure ADC channel AIN3: x1, AIN2: x15, AIN5: x225

#if ADC_CONVERSION_SIGNAL
#define ADC_CONV_START() ;
#else
#define ADC_CONV_START() EVSYS_SoftwareEventASet(1); // Channel 0 (Set Latch)
#endif

// gainCh: 0-2
void ADC_SetPGAGain(uint8_t gainCh) 
{
	g_pgaLevel = gainCh;
	if(gainCh == 0) // x1
	{
		//MUXBOT Negative input pin for OPn; MUXTOP OPn output; MUXWIP R1 = 1R, R2 = 15R, R2/R1 = 15; 
		
		if(ALT_SW_GetValue() == 0) OPAMP.OP0RESMUX = 0xE9; // connect
		else OPAMP.OP0RESMUX = 0xE1; // disconnect
		//OPAMP.OP0RESMUX = 0x69; // G=-1
		//OPAMP.OP0RESMUX = 0xE1; // disconnect
		//MUXBOT Link OP[n-1] output; MUXTOP OPn output; MUXWIP R1 = 1R, R2 = 15R, R2/R1 = 15; 
		
		OPAMP.OP1RESMUX = 0x71; // G=-1

		
		// TEST
		OPAMP.OP0RESMUX = 0x69; // connect, G=-1
	}
	else if(gainCh == 1) // x-15
	{
		//MUXBOT Negative input pin for OPn; MUXTOP OPn output; MUXWIP R1 = 1R, R2 = 15R, R2/R1 = 15; 
		OPAMP.OP0RESMUX = 0xE9;
		//MUXBOT Link OP[n-1] output; MUXTOP OPn output; MUXWIP R1 = 1R, R2 = 15R, R2/R1 = 15; 
		OPAMP.OP1RESMUX = 0xF0;
	}
	else // x225
	{
		//MUXBOT Negative input pin for OPn; MUXTOP OPn output; MUXWIP R1 = 1R, R2 = 15R, R2/R1 = 15; 
		OPAMP.OP0RESMUX = 0xE9;
		//MUXBOT Link OP[n-1] output; MUXTOP OPn output; MUXWIP R1 = 1R, R2 = 15R, R2/R1 = 15; 
		OPAMP.OP1RESMUX = 0xF1;
	}
}
int16_t ADC_GetPGAGain()
{
	if(g_pgaLevel == 2) return 15*15;
	else if(g_pgaLevel == 1) return -15;
	else return -1;//1;
}

uint8_t ADC_GetPGAChannel()
{
	if(g_pgaLevel == 2) return ADC0_CHANNEL_AIN5;
	else if(g_pgaLevel == 1) return ADC0_CHANNEL_AIN2;
	else return ADC0_CHANNEL_AIN2;//ADC0_CHANNEL_AIN3;
}
// Auto range function
// Read last data and determine if we should change pga gain
// Call this before DC cut (that is, raw value is unsigned)
uint8_t ADC_GetNextGainCh()
{
	
	uint8_t curCh = g_pgaLevel;
	
	uint16_t i;
	uint32_t avg = 0, mean = 0;
	uint16_t vmin=65535, vmax=0;
	uint8_t  over_under = 0;
	for(i=0; i<ADC_STORAGE_SIZE; i++)
	{
		uint16_t d = (uint16_t)g_adcStorage1[ADC_LEADING_SIZE+i];
		if(d > ADC_OVF_1) over_under = 1;
		else if(d < ADC_OVF_0) over_under = 1;
		if(d > vmax) {/*printf("*+ d/vmax=%d,%d\n", d,vmax);*/vmax = d;}
		else if(d < vmin) {/*printf("*- d/vmin=%d,%d\n", d,vmin);*/ vmin = d;}
		avg += d;
	}
	avg /= ADC_STORAGE_SIZE;
	for(i=0; i<ADC_STORAGE_SIZE; i++)
	{
		int16_t d = g_adcStorage1[ADC_LEADING_SIZE+i];
		// sigma(|d-avg|)/N)
		if(d>avg) mean += (d - avg);
		else mean += (avg - d);
	}
//	mean /= ADC_STORAGE_SIZE;
//	if(DEBUG_PRINT) printf("mean = %d\n", mean);
//	if(DEBUG_PRINT) printf("max = %d, min = %d\n", vmax, vmin);
	
//	if(mean < ADC_UNDER) over_under = 2;
	if(vmax - vmin < ADC_UNDER) over_under = 2;
	
	if(over_under == 1 && curCh > 0) {
		curCh --; // Level over: decrease gain
		if(DEBUG_PRINT) printf("* RANGE_OVER\n");
	}
	else if(over_under == 2 && curCh < CH_MAX) {
		curCh ++; // Too low: increase gain
		if(DEBUG_PRINT) printf("* RANGE_UNDER\n");
	}
	return curCh;
}

// 1 sequence = 12.5us (TCB0)
static void ADC_Sequencer()
{
	// Sequencer
	static uint8_t sequence;
	static uint16_t pos; // adc buffer pos
	if(g_adcStop)
	{
		sequence = pos = 0;
		return;
	}
	switch(sequence)
	{
		case 0: // start conv
			// Overwrite sample length
			ADC0.SAMPCTRL = 40; // 35us/conversion
			ADC0_ChannelSelect(ADC_GetPGAChannel()); // After PGA
			//ADC0_ChannelSelect(ADC0_CHANNEL_AIN3); // PGA_IN
			//ADC0_ChannelSelect(ADC0_CHANNEL_AIN2); // OP0OUT
			//ADC0_ChannelSelect(ADC0_CHANNEL_AIN5); // OP1OUT
			//ADC0_ChannelSelect(ADC0_CHANNEL_AIN4); // Another channel
			//ADC0_ChannelSelect(ADC0_CHANNEL_AIN7); // REF
			ADC0_ConversionStart();
			ADC_CONV_START();
			break;
		case 3: // end conv
			g_adcStorage1[pos] = ADC0_ConversionResultGet();
			break;
		case 4: 
			// Overwrite sample length
			ADC0.SAMPCTRL = 20; // 22us/conversion
			ADC0_ChannelSelect(ADC0_CHANNEL_AIN7); // REF
			ADC0_ConversionStart();
			ADC_CONV_START();
			break;
		case 6:
			g_adcStorage3[pos] = ADC0_ConversionResultGet();
			break;
		case 7: // pos increment
			if(++pos == ADC_LEADING_SIZE + ADC_STORAGE_SIZE/2)
			{
				g_adcResultReady |= 1; // former half
			}
			else if(pos >= ADC_LEADING_SIZE + ADC_STORAGE_SIZE)
			{
				pos = 0;
				g_adcResultReady |= 2; // latter half
				
				g_adcStop = 1; // conversion finished
			}
			break;
	}
	sequence = (sequence+1)%8; // 0-7
}

/////////////////////////////////////////////////////////
// ADC
/////////////////////////////////////////////////////////

int16_t ADC_GetTemperature()
{
	// Assuming that ADC has been initialized as 12bit single end mode, right aligned
	
	// Set VDDREF = 2.048V
	uint8_t vref_base = VREF.ADC0REF;
	VREF.ADC0REF = VREF_REFSEL_2V048_gc;
	_delay_ms(1);
	
	// The code below are modified from data sheet
	uint16_t sigrow_offset = SIGROW.TEMPSENSE1; // Read unsigned offset from signature row
	uint16_t sigrow_slope = SIGROW.TEMPSENSE0; // Read unsigned gain/slope from signature row
	// Set INITDLY > 25xfADC
	// Set SAMPCTRL > 28xfADC
	uint8_t ctrld_base = ADC0.CTRLD;
	uint8_t samplen_base = ADC0.SAMPCTRL;
	ADC0.CTRLD = 0x80; // INITDLY = DLY128
	ADC0.SAMPCTRL = 255;
	
	uint16_t adc_reading = ADC0_ChannelSelectAndConvert(ADC0_CHANNEL_TEMPSENSE); // Since INITDLY has set, a dummy conversion required
	adc_reading = ADC0_ChannelSelectAndConvert(ADC0_CHANNEL_TEMPSENSE);
	uint32_t temp = sigrow_offset - adc_reading;
	temp *= sigrow_slope; // Result can overflow 16-bit variable
	temp += 4096 / 2; // Ensures correct rounding on division below
	temp = temp*10/4096; // Round off to nearest degree in Kelvin
	
	// Restore
	ADC0.CTRLD = ctrld_base;
	ADC0.SAMPCTRL = samplen_base;
	// Restore VREF
	VREF.ADC0REF = vref_base;
	_delay_ms(1);
	//return (int16_t)temp - 273; // Temperature in degC
	return (int16_t)temp - 2730; // Temperature in x0.1 degC
}

// ac: analog comparator module number + 1 (1-3 <-> AC0-AC2)
// - ac=0 : not use ac, use int divider
// - if ac is specified, the function changes VREF.ACREF, therefore care must be taken if other ac uses VREF.ACREF.
uint16_t ADC_GetVDD(uint8_t use_ac)
{
	// Assuming that ADC has been initialized as 12bit single end mode
	uint16_t vdd = 0;
	uint8_t vref_base = VREF.ADC0REF;

	// Change VREF to VDD
	VREF.ADC0REF = VREF_REFSEL_VDD_gc;
	uint8_t samplen_base = ADC0.SAMPCTRL;
	ADC0.SAMPCTRL = 64;
	
	if(use_ac) // use ac0 vref
	{
		adc_channel_t ch = ADC0_CHANNEL_DACREF0;
		if(use_ac == 1)
		{
			// Setup AC0
			AC0.DACREF = 255;
			AC0.CTRLA = 0x01; // Enable AC0
		}
		else if(use_ac == 2)
		{
			AC1.DACREF = 255;
			AC1.CTRLA = 0x01; // Enable AC1
			ch = ADC0_CHANNEL_DACREF1;
		}
		else if(use_ac == 3)
		{
			AC2.DACREF = 255;
			AC2.CTRLA = 0x01; // Enable AC2
			ch = ADC0_CHANNEL_DACREF2;
		}
		VREF.ACREF = VREF_REFSEL_1V024_gc;
		
		_delay_ms(1);

		// Run ADC
		uint16_t res = ADC0_ChannelSelectAndConvert(ch);
		
		// Get VDD (1020mV = 1024x255/256)
		vdd = (uint32_t)1020 * 4096 / res ; // mV

	}
	else // use vdddiv10
	{
		// Change VREF to INT 1.024V
		VREF.ADC0REF = VREF_REFSEL_1V024_gc;
		_delay_ms(1);

		// Run ADC
		uint16_t res = ADC0_ChannelSelectAndConvert(ADC0_CHANNEL_VDDDIV10);
		
		// Get VDD (1020mV = 1024x255/256)
		vdd = (uint32_t)1024 * res / 4096 * 10; // mV
	}
	// Restore VREF
	VREF.ADC0REF = vref_base;
	ADC0.SAMPCTRL = samplen_base;
	_delay_ms(1);
	return vdd;
}

// Get voltage between ch and AIN1 (VGND)
// Call this only when interval adc is stopped.
// Result voltage is Raw value
int16_t ADC_GetDifferentialVoltage(adc_channel_t ch)
{
#if (USE_DIFF_ADC)
	// Differential mode (resolution is 4 times larger from single end mode)
	uint8_t ctrla = ADC0.CTRLA;
	// Set to differential mode
	ADC0.CTRLA = 0x21;
	
    ADC0.MUXPOS = ch;
    ADC0.MUXNEG = (ADC_MUXNEG_AIN1_gc);
    ADC0.COMMAND |= ADC_STCONV_bm;
	_delay_ms(1);
    while (0U != (ADC0.COMMAND & ADC_STCONV_bm));
	int16_t ret = (int16_t)ADC0.RES;


	// Restore to single-end mode
	ADC0.CTRLA = ctrla;
    ADC0.MUXPOS = (ADC_MUXPOS_AIN3_gc);              /* MUXPOS (AIN3) */
    ADC0.MUXNEG = (ADC_MUXNEG_GND_gc);               /* MUXNEG (GND) */
	
	return ret * 2;
#else
	// Pseudo-differential mode
	int16_t neg = ADC0_ChannelSelectAndConvert(ADC_MUXNEG_AIN1_gc);
	int16_t pos = ADC0_ChannelSelectAndConvert(ch);
	return pos - neg;
#endif
}


/////////////////////////////////////////////////////////
// Signal Processing
/////////////////////////////////////////////////////////
struct sMeasureParam
{
	uint8_t  calDone;
	float    outputImpRe[FREQ_LIST_LENGTH], outputImpIm[FREQ_LIST_LENGTH]; // impedance for each frequency index of g_freqList
//	float    phaseCompensation1[FREQ_LIST_LENGTH];
	float    phaseCompensation2[FREQ_LIST_LENGTH];
	float    adcCompensationRe[FREQ_LIST_LENGTH];
	float    adcCompensationIm[FREQ_LIST_LENGTH];
	float	 extAmpGainRe[FREQ_LIST_LENGTH];
	float	 extAmpGainIm[FREQ_LIST_LENGTH];
	
	// Measure condition
	uint8_t  curFreqIdx; // current frequency index. actual frequency is g_freqList[curFreqIdx].
	uint8_t displayMode; // Mode
	// 0: Z = A + jB
	// 1: Z = |X| + deg
	uint8_t iirEnable; // IIR enable
	
	// Measure information
	uint8_t  dcRange; // 0 (ext divider off), 1(ext divider on)
	
	// Status 
	float vdd;
	int16_t dcOffset;
};
struct sResultData
{
	
	// Conversion error for impedance check
	uint8_t conversionError; // 0: completed, 1: error
	// Impedance Zx
	float impedanceRe, impedanceIm, impedanceAbs; // ohm
	float admittanceRe, admittanceIm; // S
	float impedanceDeg; // deg
	// Voltage
	float measI, measQ, refI, refQ; // raw
	
	// DC voltage
	float dcVoltage; // mV
	
};

struct sMeasureParam EEMEM e_calData;
void DSP_LoadCalibrationValue(struct sMeasureParam* pStatus)
{
	eeprom_read_block(pStatus, &e_calData, sizeof(struct sMeasureParam));
	if(pStatus->calDone != 1)
	{
		// set default value
		uint8_t i;
		for(i=0; i<sizeof(g_freqList)/sizeof(g_freqList[0]); i++)
		{
			pStatus->outputImpRe[i] = g_outImpRe;
			if(i < FREQ_LIST_LENGTH)
			{
				pStatus->outputImpIm[i] = g_outImpIm[i];
				//pStatus->phaseCompensation1[i] = g_phaseCompensation1[i];
				pStatus->extAmpGainRe[i] = g_extAmpGainRe[i];
				pStatus->extAmpGainIm[i] = g_extAmpGainIm[i];
				pStatus->adcCompensationRe[i] = g_adcCompensationRe[i];
				pStatus->adcCompensationIm[i] = g_adcCompensationIm[i];
				pStatus->phaseCompensation2[i] = g_phaseCompensation2[i];
			}else{
				pStatus->outputImpIm[i] = 0;
				pStatus->extAmpGainRe[i] = 0;
				pStatus->extAmpGainIm[i] = 0;
				pStatus->adcCompensationRe[i] = 0;
				pStatus->adcCompensationIm[i] = 0;
				//pStatus->phaseCompensation1[i] = 0;
				pStatus->phaseCompensation2[i] = 0;
			}
		}
		
		pStatus->calDone = 0;
	}
	
	
	// non-volatile parameters
	pStatus->dcRange = 0;
	if(pStatus->iirEnable > 1) pStatus->iirEnable = 0;
	if(pStatus->curFreqIdx >= FREQ_LIST_LENGTH || ADC_MODE_DEBUG) pStatus->curFreqIdx = FREQ_IDX_100HZ; // 100Hz
	if(pStatus->displayMode >= 4) pStatus->displayMode = 0;
	
}
void DSP_Calibrate(struct sMeasureParam* pStatus)
{
	// Do calibration
	// Currently no calibration implemented, so set calDone = 1 to enable storing EEPROM
	pStatus->calDone = 1;

	if(pStatus->calDone == 1)
	{
		// Store to EEPROM
		eeprom_write_block(pStatus, &e_calData, sizeof(struct sMeasureParam));
	}
	DSP_LoadCalibrationValue(pStatus);
}

void DSP_CalculateIQ_2(const int16_t* seqData, const int16_t* refSignalI, const int16_t* refSignalQ, uint16_t length,
		float* pResultI, float* pResultQ)
{
	int32_t val_i = 0, val_q = 0; // ADC 12bit x range
	uint16_t i;
	uint16_t refLength = refSignalI[0];
	uint16_t refIdx = 0;
	for(i=0; i<length; i++)
	{
		val_i += ((int32_t)seqData[i] * refSignalI[1+refIdx]) / 512;
		val_q += ((int32_t)seqData[i] * refSignalQ[1+refIdx]) / 512;
		refIdx = refIdx+1;
		if(refIdx >= refLength) refIdx = 0;
	}
	*pResultI = (float) val_i / length;
	*pResultQ = (float) val_q / length;
	
}
#include <math.h>
// Convert IQ to norm / phase. Phase is in degree (-90 to +90)
void DSP_IQtoPhase(float valI, float valQ, float refI, float refQ,  float* pResultGain, float* pResultPhase)
{
	// val/ref
	// Complex Division
	// a+bi/c+di = (a+bi)(c-di)/(c+di)(c-di) = (ac+bd + (bc-ad)i) / (c^2+d^2)
	float divI, divQ;
	divI = (valI*refI + valQ*refQ) / (refI*refI + refQ*refQ);
	divQ = (valQ*refI - valI*refQ) / (refI*refI + refQ*refQ);
	if(DEBUG_PRINT) printf("div = [%f,%f]\n", divI,divQ);

	// norm, phase
	float norm = sqrt(divI*divI + divQ*divQ);
	float phase = 90.0f;
	if(divI != 0) phase = atan(divQ/divI);
	else if(divQ > 0) phase = +3.14159/2;
	else phase = -3.14159/2;
	phase = 360 * phase / 2 / 3.14159;
	
	*pResultGain = norm;
	*pResultPhase = phase;
}

void   DSP_RemoveDCOffset(int16_t* signal, uint16_t length)
{
	int32_t avg = 0;
	uint16_t i;
	for(i=0; i<ADC_AVERAGE_SIZE; i++) avg += signal[i];
	avg /= ADC_AVERAGE_SIZE;
	for(i=0; i<length; i++)
	{
		signal[i] -= avg;
	}
}

// Phase fix and Apply IQ Mixer
uint8_t DSP_AnalyzeChannelData(const int16_t* meas, const int16_t* ref, 
		struct sResultData* pResult, const struct sMeasureParam* pParam)
{
	
	//float comp1 = pParam->phaseCompensation1[pParam->curFreqIdx];
	float comp2 = pParam->phaseCompensation2[pParam->curFreqIdx];
	float comp3_i = pParam->adcCompensationRe[pParam->curFreqIdx];
	float comp3_q = pParam->adcCompensationIm[pParam->curFreqIdx];
	
	float ref_i, ref_q;
	float meas_i, meas_q;
	DSP_CalculateIQ_2(ref, g_adcRefI, g_adcRefQ, ADC_STORAGE_SIZE, &ref_i, &ref_q);
	DSP_CalculateIQ_2(meas, g_adcRefI, g_adcRefQ, ADC_STORAGE_SIZE, &meas_i, &meas_q);
	
	if(DEBUG_PRINT) {
		float phase_diff = (atanf(ref_q / (float)ref_i) - atanf(meas_q / (float)meas_i)) * 360 / 2 / 3.14159;
		printf("Ref/Meas IQ(Before ACD) = %d%+di/%d%+di, dphase=%d/10 deg\n", 
				(int)ref_i, (int)ref_q,
				(int)meas_i, (int)meas_q, (int)(phase_diff*10));
	}
	// Compensate meas value
	if(COMP3_EN){
		// (a+bi) * (c+di) = ac-bd + (ad+bc)i
		float mi = meas_i, mq = meas_q;
		meas_i = mi * comp3_i - mq * comp3_q;
		meas_q = mi * comp3_q + mq * comp3_i;
	}
	
	// Phase correction for coupling capacitor
	// a+bi * (1+di) = a-bd + (b+ad)i
	if(COMP2_EN){
		float temp = meas_i;
		meas_i = meas_i - meas_q*comp2;
		meas_q = meas_q + temp*comp2;
	}
	
	
	// Apply gain
	ref_i  *= (float)ADC_GetPGAGain();
	ref_q  *= (float)ADC_GetPGAGain();
	
	// ext amp gain as complex value
	if(EXT_AMP_EN){
		float ri = ref_i, rq = ref_q;
		ref_i = ri * pParam->extAmpGainRe[pParam->curFreqIdx] - rq * pParam->extAmpGainIm[pParam->curFreqIdx];
		ref_q = ri * pParam->extAmpGainIm[pParam->curFreqIdx] + rq * pParam->extAmpGainRe[pParam->curFreqIdx];
	}
	// set result
	pResult->refI = ref_i;
	pResult->refQ = ref_q;
	pResult->measI = meas_i;
	pResult->measQ = meas_q;
	
	if(DEBUG_PRINT) {
		float phase_diff = (atanf(ref_q / (float)ref_i) - atanf(meas_q / (float)meas_i)) * 360 / 2 / 3.14159;
		printf("Ref/Meas IQ(After ACD) = %d%+di/%d%+di, dphase=%d/10 deg\n", 
				(int)ref_i, (int)ref_q,
				(int)meas_i, (int)meas_q, (int)(phase_diff*10));
	}
	
	return 0;
}
// Voltage -> Impedance
uint8_t DSP_CalculateImpedance(struct sResultData* pResult, const struct sMeasureParam* pParam)
{
	// current output impedance (Zo) is:
	float ZoI = pParam->outputImpRe[pParam->curFreqIdx]; // ohm
	float ZoQ = pParam->outputImpIm[pParam->curFreqIdx];
	
	// DEBUG: fixed value
	if(0){
		pResult->measI = -80.0;
		pResult->measQ = 1619.2;
		pResult->refI = -14016.0;
		pResult->refQ = 12486.0;
	}
	
	// Vmeas(re) : pResult->measI
	// Vmeas(im) : pResult->measQ
	
	// Zx = Zo * Vmeas / (Vref-Vmeas)
	// since the value is complex, calculate as (a+bi)/(c+di)
	
	float a = ZoI * pResult->measI - ZoQ * pResult->measQ;
	float b = ZoI * pResult->measQ + ZoQ * pResult->measI;
	float c = pResult->refI - pResult->measI;
	float d = pResult->refQ - pResult->measQ;
	a *= 0.001;
	b *= 0.001;
	c *= 0.001;
	d *= 0.001;
	float w = c*c+d*d;
//	if(DEBUG_PRINT)printf("%d,%d\n", (int)ZoI, (int)ZoQ);
//	if(DEBUG_PRINT) printf("%d,%d,%d,%d\n", (int)a,(int)b,(int)c,(int)d,(int)w);
	if(w > 1e-6)
	{
		pResult->impedanceRe = (a*c+b*d)/w;
		//if(pResult->impedanceRe < 0) pResult->impedanceRe  = 0;

		pResult->impedanceIm = (b*c-a*d)/w;
		if(pResult->impedanceRe != 0) pResult->impedanceDeg = atan(pResult->impedanceIm / pResult->impedanceRe) * 360.0 / (2 * 3.14159);

		float w2 = pResult->impedanceRe * pResult->impedanceRe + pResult->impedanceIm * pResult->impedanceIm;
		pResult->impedanceAbs = sqrt(w2);

		pResult->admittanceRe = pResult->impedanceRe/w2;
		if(pResult->admittanceRe < 0) pResult->admittanceRe = 0;
		pResult->admittanceIm = -pResult->impedanceIm/w2;
	}
	else
	{
		// error
		pResult->impedanceIm = 0;
		pResult->impedanceRe = 0;
		pResult->impedanceDeg = 0;
		pResult->impedanceAbs = 0;
		
		pResult->admittanceIm = 0;
		pResult->admittanceRe = 0;
	}

	// extra: phase diff
	// atan(meas/ref)
//	float phaseRe, phaseIm;
//	phaseRe = (pResult->measI * pResult->refI + pResult->measQ * pResult->refQ);
//	phaseIm = (pResult->measQ * pResult->refI - pResult->measI * pResult->refQ);
//	if(phaseRe != 0)
//	{
//		pResult->phaseDiff = atan(phaseIm/phaseRe) * 360.0/(2*3.14159);
//	}
//	else
//	{
//		pResult->phaseDiff = 0;
//	}
	
	return 0;
}

uint8_t DSP_PrintResult(const struct sResultData* pResult, uint16_t freq)
{
	printf("DC Voltage = %dmV, Freq = %dHz\n", (int)pResult->dcVoltage, freq);
	printf("Gain=x%d, Ref IQ = %d%+di/ Meas IQ (After ACD) = %d%+di\n", 
		ADC_GetPGAGain(),
		(int)pResult->refI, (int)pResult->refQ, (int)(pResult->measI), (int)(pResult->measQ));
	//printf("Phase diff = %d deg\n", (int)pResult->phaseDiff);
	
//	int impInt[2] = {(int)pResult->impedanceRe, (int)pResult->impedanceIm};
	
	uint32_t rei = pResult->impedanceRe>0? (uint16_t)(pResult->impedanceRe * 10): 0;
	uint32_t imi = (uint32_t)(fabs(pResult->impedanceIm) * 10);

	uint16_t impInt[2] = {rei/10, imi/10};
	uint8_t impFrc[2] = {(pResult->impedanceRe>=0)? rei - impInt[0]*10: 0,
		imi - impInt[1]*10 };
//	int impFrc[2] = {(int)(pResult->impedanceRe*10) - impInt[0]*10, 
//		(pResult->impedanceIm >= 0) ? ((int)(pResult->impedanceIm*10) - impInt[1]*10):
//		((int)(-pResult->impedanceIm*10) + impInt[1]*10) };
	
	
//	printf("Impedance = %d%+di ohm, |X| = %d ohm %+d deg\n", 
//		(int)pResult->impedanceRe, (int)pResult->impedanceIm, 
//		(int)pResult->reactance, (int)pResult->impedanceDeg);
	printf("Impedance = %d.%01d%+d.%01di ohm, |Z| = %d ohm %+d deg\n", 
		impInt[0], impFrc[0], impInt[1], impFrc[1],
		(int)pResult->impedanceAbs, (int)pResult->impedanceDeg);
	//while(1);
}

/////////////////////////////////////////////////////////
// DDS2
/////////////////////////////////////////////////////////
void DDS2_SetFrequency(uint8_t freqIdx, struct sMeasureParam* pParam)
{
	pParam->curFreqIdx = freqIdx;
	// Update index pointer
	g_ddsRef = g_ddsList[freqIdx];
	g_adcRefI = g_cosList[freqIdx];
	g_adcRefQ = g_sinList[freqIdx];
	
	// Update IIR filter coefficients
	IIR_Init(freqIdx);
}

uint16_t DDS2_GetNextValue()
{
	static uint16_t idx;
	//idx = (idx+1)%g_ddsRef[0];
	idx = idx+1;
	if(idx >= g_ddsRef[0]) idx = 0;
	return g_ddsRef[1+idx];
}
/*
	static uint16_t idx;
	idx = (idx+1)%g_ddsRef[0];
	return g_ddsRef[1+idx];
 *  this code is compliled as:
 * 
    6048:	e0 91 c9 60 	lds	r30, 0x60C9	; 0x8060c9 <g_ddsRef>
    604c:	f0 91 ca 60 	lds	r31, 0x60CA	; 0x8060ca <g_ddsRef+0x1>
    6050:	80 91 c3 60 	lds	r24, 0x60C3	; 0x8060c3 <idx.5687>
    6054:	90 91 c4 60 	lds	r25, 0x60C4	; 0x8060c4 <idx.5687+0x1>
    6058:	01 96       	adiw	r24, 0x01	; 1
    605a:	60 81       	ld	r22, Z
    605c:	71 81       	ldd	r23, Z+1	; 0x01
    605e:	0e 94 b6 30 	call	0x616c	; 0x616c <__udivmodhi4>
    6062:	80 93 c3 60 	sts	0x60C3, r24	; 0x8060c3 <idx.5687>
    6066:	90 93 c4 60 	sts	0x60C4, r25	; 0x8060c4 <idx.5687+0x1>
    606a:	01 96       	adiw	r24, 0x01	; 1
    606c:	88 0f       	add	r24, r24
    606e:	99 1f       	adc	r25, r25
    6070:	e8 0f       	add	r30, r24
    6072:	f9 1f       	adc	r31, r25
    6074:	80 81       	ld	r24, Z
    6076:	91 81       	ldd	r25, Z+1	; 0x01
    6078:	08 95       	ret
 * 
 * __udivmodhi4 needs very long time, so we modified as above code
 */

/////////////////////////////////////////////////////////
// Callback
/////////////////////////////////////////////////////////
volatile uint8_t g_swState;

// TCA0 Callback
void TCA0_Callback() 
{
	// Chceck switch
	uint8_t sw = (ALT_SW_GetValue() ? 0x2: 0x0) | (POW_SW_GetValue()? 0x1: 0x0);
	GetSwitchState(sw, (uint8_t*)&g_swState);
	//LED1_Toggle();
//	LCD_RS_SetDigitalOutput();
//	LCD_RS_Toggle();
//	
//	LCD_CS_SetDigitalOutput();
//	LCD_CS_Toggle();
	
}
// TCB0 Callback

void TCB0_Callback() 
{
//	DAC0_SetOutput(DDS_GetNextValue()); // previous on demand calculate
	DAC0_SetOutput(DDS2_GetNextValue()); // pre-calculated table
	
	ADC_Sequencer();
}

// TCB2
// fsps = 100us (10kHz)
void TCB2_Callback() // currently not used
{
#if (ADC_MODE_DEBUG == 1)
	static uint8_t cnt;
	if(++cnt >= 10)
	{
		// ADC Clock = 0.125 - 2MHz
		ADC0.SAMPCTRL = 10; // 16us/conversion
		g_adcResult[0] = ADC0_ChannelSelectAndConvert(ADC0_CHANNEL_AIN3);
//		g_adcResult[1] = ADC0_ChannelSelectAndConvert(ADC0_CHANNEL_AIN4);
		g_adcResult[2] = ADC0_ChannelSelectAndConvert(ADC0_CHANNEL_AIN7);
		g_adcResultReady |= 1;
		cnt = 0;
	}
#elif(0 && ADC_MODE_DEBUG == 2)
	static uint16_t pos;
	g_adcStorage1[pos] = ADC0_ChannelSelectAndConvert(ADC0_CHANNEL_AIN3);
//	g_adcStorage2[pos] = ADC0_ChannelSelectAndConvert(ADC0_CHANNEL_AIN4);
	g_adcStorage3[pos] = ADC0_ChannelSelectAndConvert(ADC0_CHANNEL_AIN7);
	if(++pos == ADC_LEADING_SIZE + ADC_STORAGE_SIZE/2)
	{
		g_adcResultReady |= 1; // former half
	}
	else if(pos >= ADC_LEADING_SIZE + ADC_STORAGE_SIZE)
	{
		pos = 0;
		g_adcResultReady |= 2; // latter half
	}
#endif
}
void System_Shutdown()
{
	// Write EEPROM
	
	// Shutdown LCD
	AQM1248_Shutdown();
	
	// Shutdown power
	VHOLD_ResetPullUp();
}
void RTC_Callback()
{
	System_Shutdown();
}

#define PORTE                (*(PORT_t *) 0x0480) /* I/O Ports */
void CheckRegisterAccess()
{
	// OPAMP Path
	// OP0 -> PD2 -> AIN2
	// OP1 -> PD5 -> AIN5
	// OP2 -> PE2 -> AIN10
	int8_t tmp;
	tmp = PORTD.PIN2CTRL;
	PORTD.PIN2CTRL = tmp ^ 0x04;
	if((tmp != PORTD.PIN2CTRL) && (tmp^0x04 == PORTD.PIN2CTRL)) printf("PD2: OK\n");
	else  printf("PD2: NG\n");
	PORTD.PIN2CTRL = tmp;
	
	tmp = PORTE.PIN2CTRL;
	PORTE.PIN2CTRL = tmp ^ 0x04;
	if((tmp != PORTE.PIN2CTRL) && (tmp^0x04 == PORTE.PIN2CTRL)) printf("PE2: OK\n");
	else  printf("PE2: NG\n");
	PORTE.PIN2CTRL = tmp;

	// OPAMP
	tmp = OPAMP.OP0CTRLA;
	OPAMP.OP0CTRLA = tmp ^ 0x07;
	if((tmp != OPAMP.OP0CTRLA) && (tmp^0x07 == OPAMP.OP0CTRLA)) printf("OPAMP0: OK\n");
	else  printf("OPAMP0: NG\n");
	OPAMP.OP0CTRLA = tmp;
	
	register8_t* pOP1 = (register8_t*)(&OPAMP.OP0CTRLA + 8);
	tmp = *pOP1;
	(*pOP1) = tmp ^ 0x07;
	if((tmp != (*pOP1)) && (tmp^0x07 == (*pOP1))) printf("OPAMP1: OK\n");
	else  printf("OPAMP1: NG\n");
	(*pOP1) = tmp;
	
	register8_t* pOP2 = (register8_t*)(&OPAMP.OP0CTRLA + 16);
	tmp = *pOP2;
	(*pOP2) = tmp ^ 0x07;
	if((tmp != (*pOP2)) && (tmp^0x07 == (*pOP2))) printf("OPAMP2: OK\n");
	else  printf("OPAMP2: NG\n");
	(*pOP2) = tmp;
}
void PrintStatus()
{
	printf(APPL_MSG);
	//printf("OP0 CAL = %d\n", OPAMP.OP0CAL);
	//printf("OP1 CAL = %d\n", OPAMP.OP1CAL);
}
static void PrintADC(uint16_t i)
{
	uint16_t refLength = g_adcRefI[0];
	uint16_t refIdx = i%refLength;

	// Gain applied
	if(0)
	{
		printf("%d,%d,%d,%d\n", 
				g_adcStorage1[i] * -15/ADC_GetPGAGain(), g_adcStorage3[i]*15, // MEAS, REF
	//			(int32_t)g_adcStorage1[i]*g_adcRefI[i]/512, (int32_t)g_adcStorage1[i]*g_adcRefQ[i]/512);
	//			g_adcRefI[i],g_adcRefQ[i]);
				g_adcRefI[1+refIdx] * 15, g_adcRefQ[1+refIdx] * 15); // REFI, REFQ
	}else{
		// RAW value
		printf("%d,%d,%d,%d\n", 
				g_adcStorage1[i], g_adcStorage3[i], // MEAS, REF
				g_adcRefI[1+refIdx] , g_adcRefQ[1+refIdx] ); // REFI, REFQ
	}
}
uint8_t MeasureDCOffset(struct sMeasureParam* pParam)
{
	// Update pParam->vdd and pResult->dcVoltage
	pParam->vdd = ADC_GetVDD(1) * 0.001; // 1: use AC0
	
	// short input
	SEL_CAL_SetHigh();
	_delay_ms(100);
	pParam->dcOffset = ADC_GetDifferentialVoltage(ADC0_CHANNEL_AIN17);
	
	SEL_CAL_SetLow();
	
	if(DEBUG_PRINT) printf("DC offset = %d\n", pParam->dcOffset);
	
	return 0;
}
uint8_t MeasureDCVoltage(struct sResultData* pResult, struct sMeasureParam* pParam)
{
	// Update pParam->vdd and pResult->dcVoltage
	pParam->vdd = ADC_GetVDD(1); // [mV], 1: use AC0
	
	// Acquire
	int16_t raw = ADC_GetDifferentialVoltage(ADC0_CHANNEL_AIN17) - pParam->dcOffset; // -4096 (+VDD) - +4095 (-VDD)
	
	pResult->dcVoltage = pParam->vdd * raw / 4096.0; // float
	
	if(DEBUG_PRINT) printf("VDD = %d mV, RAW = %d, RANGE=%d\n", (int)pParam->vdd, raw, pParam->dcRange);
	
	// Range?
	if(pParam->dcRange == 0) // Range: 1/1
	{
		if((raw < -2000) || (raw > +2000))
		{
			SEL_RANGE_SetHigh();
			pParam->dcRange = 1;
		}
	}
	else // Range: 1/11
	{
		if((raw > -2000/12) && (raw < +2000/12))
		{
			SEL_RANGE_SetLow();
			pParam->dcRange = 0;
		}
		pResult->dcVoltage *= EXT_DIV;
	}

	return 0;
}
// LCD start up message
void LCD_StartMessage()
{
	AQM1248_Clear();
	AQM1248_DrawText(APPL_MSG, 0, 0);
	_delay_ms(200);
}
void LCD_UpdateLCD(const struct sResultData* pResult, const struct sMeasureParam* pParam)
{
	// x range = 0-23
	// y range = 0-5
	//                0123456789012345678901234
//	AQM1248_DrawText("0123456789012345678901234", 0, 0); 
	char buf[32];
	//sprintf(buf, "Freq = %dHz   Mode = %d     ", g_freqList[pParam->curFreqIdx], pParam->displayMode);
	sprintf(buf, "Freq = %dHz   IIR = %d     ", g_freqList[pParam->curFreqIdx], pParam->iirEnable);
	
	AQM1248_DrawText(buf, 0, 0);
	
	// Node voltage
	// xx.x V
	int16_t nodeVoltage100 = (int16_t)(pResult->dcVoltage / 1000 * 100);
	uint8_t sign = 0;
	if(nodeVoltage100 < 0) {
		nodeVoltage100 = -nodeVoltage100;
		sign = 1;
	}
	AQM1248_DrawText("V =", 0, 1);
	// AQM1248_ShowNumber(uint16_t value, uint8_t digits, uint8_t x, uint8_t y, uint8_t dpPos)
//	AQM1248_ShowNumber( 123, 4, 5*0, 2, 2); // 1.23
	AQM1248_ShowNumber( nodeVoltage100, 4, 2, 2, 2); // 1.23 
	AQM1248_DrawText("V", 11, 4);
	if(sign)
	{
		AQM1248_DrawText("-", 0, 3);
	}
	else
	{
		AQM1248_DrawText("+", 0, 3);
	}

	int16_t Zdeg10 = (int16_t) (pResult->impedanceDeg * 10);
	uint16_t ZAbs = (int16_t) pResult->impedanceAbs;
	
	uint16_t ZAbs10 = (int16_t) (pResult->impedanceAbs * 10);
	
	if(pParam->displayMode == 0 || pParam->displayMode == 1)
	{
		if(ZAbs > 9999)
		{
			ZAbs = 9999;
		}
//		AQM1248_ShowNumber(5678, 4, 5*13, 2, 3); // 567.8
		AQM1248_ShowNumber(ZAbs, 4, 5*13, 2, 4); // 5678
		AQM1248_DrawText("\x80", 24, 4); // ohm
//		sprintf(buf, "|Z| = ",);
		sprintf(buf, "|Z| = (%d)", ADC_GetPGAGain() );
		AQM1248_DrawText(buf, 12, 1);
//		AQM1248_DrawText("Z = 123.4 + 567.8i [\x80""]", 0, 5); // (1)
		AQM1248_ClearLine(5);
		
		
		uint32_t rei = pResult->impedanceRe>0? (uint16_t)(pResult->impedanceRe * 10): 0;
		uint32_t imi = (uint32_t)(fabs(pResult->impedanceIm) * 10);
		
		uint8_t impSign[2] = { ((pResult->impedanceRe>=0)? 1: 0) , ((pResult->impedanceIm>=0)? 1: 0)};
		uint16_t impInt[2] = {rei/10, imi/10};
		uint8_t impFrc[2] = {(pResult->impedanceRe>=0)? rei - impInt[0]*10: 0,
			imi - impInt[1]*10 };
		
		if(impInt[0] > 9999 || impInt[1] > 9999)
		{
			sprintf(buf, "Z = O.L.");
		}
		else if(pParam->displayMode == 0)
		{
			if(impSign[1])
			{
				sprintf(buf, "Z = %d.%d+%d.%di [\x80""]", 
						impInt[0], impFrc[0], impInt[1], impFrc[1]);
			}
			else
			{
				sprintf(buf, "Z = %d.%d-%d.%di [\x80""]", 
						impInt[0], impFrc[0], impInt[1], impFrc[1]);
			}
		}
		else
		{
			sprintf(buf, "Z = %d.%d [\x80""] \x82"" %+d\x81", 
					ZAbs, ZAbs10%10, (int)pResult->impedanceDeg);
		}
		AQM1248_DrawText(buf, 0, 5); // (1)
	}	
	else if(pParam->displayMode == 2 || pParam->displayMode == 3)
	{
	//	AQM1248_DrawText("Z = 123.4 [mS] + \x81""56.7 [\x82""]", 0, 5); // (2)
	//	AQM1248_DrawText("Y = 123.4 + 567.8i [mS] ", 0, 5); // (3)
	}

}

int main(void)
{
	uint16_t i;
	static struct sResultData res;
	static struct sMeasureParam param;
	SYSTEM_Initialize();
	
	// Set VHOLD high using pull up resistor
	VHOLD_SetPullUp();
	// Set up auto power off
	
	// Overwrite SPI setting
	
	
	// Override VREF
	// ALWAYSON disabled; REFSEL Internal 2.048V reference; 
//    VREF.ADC0REF = VREF_REFSEL_2V048_gc;
	// ALWAYSON disabled; REFSEL Internal 2.048V reference; 
	VREF.ADC0REF = VREF_REFSEL_VDD_gc;
	
	// Acquire DC offset and DC voltage
	MeasureDCOffset(&param);
	MeasureDCVoltage(&res, &param);
	
	//PORTD_set_pin_pull_mode(3, PORT_PULL_UP);
	//PORTD_pin_set_isc(3, PORT_ISC_INTDISABLE_gc); // port input enable

	// TCA0: For TCA overflow callback can be used for interval interrupt routine.
	TCA0_OverflowCallbackRegister(TCA0_Callback);
	TCA0_Start();

	// TCB0: For TCB interval interrupt is processed as capture callback, not overflow one. 
	//TCB0_OverflowCallbackRegister(TCB0_Callback);
	TCB0_CaptureCallbackRegister(TCB0_Callback);
	TCB0_Start();
	
	// TCB2: ADC
	TCB2_CaptureCallbackRegister(TCB2_Callback);
	//TCB2_Start();
	TCB2_Stop(); // Not use TCB2
	
	// RTC
	if(AUTO_SHUTDOWN)
	{
		RTC_WriteCMPRegister(AUTO_SHUTDOWN);
		RTC_WritePeriod(AUTO_SHUTDOWN);
		RTC_SetOVFIsrCallback(RTC_Callback);
		RTC_Start();
		RTC_WriteCounter(0); // Clear RTC
	}
	
	// LCD
	AQM1248_Init();
	AQM1248_SetContrast(0x18);

	// Start Display
	LCD_StartMessage();
	// wait for switch released
	while(POW_SW_GetValue() == 0);
	g_swState = 0;
	
	AQM1248_Clear();
	// Set TCB0 as most prior interrupt
	CPUINT.LVL1VEC = 14; // See DS P.70
	
	// When SPI peripheral is used, MCU can't control LCD_RS pin which is assigned to MISO, 
	// so we can't use SPI peripheral for this MCU and send SPI by GPIO.
	//SPI1_Open(0);

	ENABLE_INTERRUPTS();
	
	ADC_SetPGAGain(0); // lowest gain
	DSP_LoadCalibrationValue(&param);
	DDS2_SetFrequency(param.curFreqIdx, &param); // update frequency to the last setting
	
	PrintStatus();
	
	while (1) {
		//sleep_cpu();
		//_delay_ms(100);
		//printf("A\n");
		
#if (ADC_MODE_DEBUG == 1)
		if(g_adcResultReady)
		{
			g_adcResultReady = 0;
			
			// Generic
			printf("%d,%d,%d\n", g_adcResult[0], g_adcResult[1], g_adcResult[2]);

			// For Data Streamer
			/*
			putchar(0x03);
			putchar(g_adcResult[0]);
			putchar(g_adcResult[0]>>8);
			putchar(g_adcResult[1]);
			putchar(g_adcResult[1]>>8);
			putchar(g_adcResult[2]);
			putchar(g_adcResult[2]>>8);
			putchar(0xFC);
			*/
			/*
			// Use DataStreamer Library
			DataStreamer.ch1 = g_adcResult[0];
			DataStreamer.ch2 = g_adcResult[1];
			DataStreamer.ch3 = g_adcResult[2];
			WriteFrame();
			*/
		}
		//EVSYS_SoftwareEventASet(1); // Channel 0 (Set Latch)
		//_delay_ms(100);
		//EVSYS_SoftwareEventASet(2); // Channel 1 (Reset Latch)
		g_adcStop = 0; // start next conversion sequence
#elif(ADC_MODE_DEBUG == 2)
		if(g_adcResultReady && (g_adcStop == 1))
		{
			
			g_adcResultReady = 0;
			
			// Update Internal Gain for next time
			uint8_t nextGain = ADC_GetNextGainCh(); // 0-2
			// Remove DC offset (uint->int)
			DSP_RemoveDCOffset(&g_adcStorage1[ADC_LEADING_SIZE], ADC_STORAGE_SIZE );
			DSP_RemoveDCOffset(&g_adcStorage3[ADC_LEADING_SIZE], ADC_STORAGE_SIZE );
			for(i=0; i<ADC_STORAGE_SIZE; i++)
			{
				PrintADC(ADC_LEADING_SIZE + i);
			}
			
			// Update PGA gain for next conv
			ADC_SetPGAGain(nextGain);

		}
		//EVSYS_SoftwareEventASet(1); // Channel 0 (Set Latch)
		//_delay_ms(100);
		//EVSYS_SoftwareEventASet(2); // Channel 1 (Reset Latch)
		g_adcStop = 0; // start next conversion sequence
#else
		if(g_adcResultReady && (g_adcStop == 1))
		{
			g_adcResultReady = 0;
			_CheckSectionTime(); // 1
			// Update Internal Gain for next time
			uint8_t nextGain = ADC_GetNextGainCh(); // 0-2
			
			// Measure other voltages
			//uint16_t temp = ADC_GetTemperature();
			//printf("Temp = %d.%d degC\n", temp/10, temp%10);
			//printf("VDD(0) = %d mV\n", ADC_GetVDD(0));
			//printf("VDD(1) = %d mV\n", ADC_GetVDD(1));
			
			MeasureDCVoltage(&res, &param);
			_CheckSectionTime(); // 2
			
			// Remove DC offset (uint->int)
			DSP_RemoveDCOffset(&g_adcStorage1, ADC_LEADING_SIZE + ADC_STORAGE_SIZE);
			DSP_RemoveDCOffset(&g_adcStorage3, ADC_LEADING_SIZE + ADC_STORAGE_SIZE);
			_CheckSectionTime(); // 3
			
			if(IIR_FILTER_ENABLE && param.iirEnable)
			{
				// Apply IIR filter over REF and MEAS (DC offset removed at the same time)
				IIR_ClearBuffer();
				IIR_Apply((int16_t*)g_adcStorage1, ADC_LEADING_SIZE + ADC_STORAGE_SIZE);
				IIR_ClearBuffer();
				IIR_Apply((int16_t*)g_adcStorage3, ADC_LEADING_SIZE + ADC_STORAGE_SIZE);
				_CheckSectionTime(); // 4
			}
			
#if(ADC_MODE_DEBUG == 3)
			for(i=ADC_LEADING_SIZE; i<ADC_LEADING_SIZE+ADC_STORAGE_SIZE; i++)
			{
				PrintADC(i);
			}
#endif
			
			// Analyze data and generate IQ signal
			DSP_AnalyzeChannelData(
					&g_adcStorage1[ADC_LEADING_SIZE],  // measured signal
					&g_adcStorage3[ADC_LEADING_SIZE],  // phase and amplitude ref
					&res, &param);
			_CheckSectionTime(); // 5
			
			DSP_CalculateImpedance(&res, &param);
			_CheckSectionTime(); // 6

#if(DEBUG_PRINT)
			// Print result to uart
			DSP_PrintResult(&res, g_freqList[param.curFreqIdx]);
#endif			
			
			// Update PGA gain for next conv
			ADC_SetPGAGain(nextGain);
			
			// Check switch
			{
				uint8_t swState = g_swState;
				if(swState)
				{
					g_swState = 0;
					RTC_WriteCounter(0);
					
					if(swState == (SW_SW1 | SW_LONG))
					{
						// power off
						System_Shutdown();
					}
					else if(swState == SW_SW1)
					{
						// Change frequency
						uint8_t idx = param.curFreqIdx + 1;
						if(idx >= FREQ_LIST_LENGTH) idx = 0;
						DDS2_SetFrequency(idx, &param);
					}
					else if(swState == (SW_SW2 | SW_LONG))
					{
						if(IIR_FILTER_ENABLE) param.iirEnable ^= 1;
					}
					else if(swState == SW_SW2)
					{
						param.displayMode = (param.displayMode + 1) % 2;
					}
				
				}
			}
			LCD_UpdateLCD(&res, &param);
			
#if(ADC_MODE_DEBUG)
			_delay_ms(500);
#endif
			res.conversionError = 0;
			g_adcStop = 0; // start next conversion sequence
		}
#endif
		
	}
}