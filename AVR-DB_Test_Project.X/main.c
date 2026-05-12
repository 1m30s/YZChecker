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

/*
    Main application
*/

#define ADC_MODE_DEBUG 0
// ADC_DEBUG_MODE
// 0: Normal operation
// 1: For test use
// 2: ADC sample dump into UART

#define ADC_CONVERSION_SIGNAL 0
// 0: Normal operation
// 1: Output adc conv to PA6 (LUT0)

/////////////////////////////////////////////////////////
// DDS
/////////////////////////////////////////////////////////

// Sine Table (2 pi rad)
#define TABLE_SIZE 1024
const uint16_t g_sinTable[TABLE_SIZE] =
{
#include "sin_table.txt"
};
#define DDS_INTERVAL_HZ 80000 // 80 kHz (Timer Interval)
// accum
static uint32_t g_accumulator;
static uint16_t g_curPhaseSpeed;

// freq: frequency in Hz
void DDS_SetPhase(uint16_t freq)
{
	// freq -> phaseSpeed
	uint16_t ps = (uint32_t) freq * TABLE_SIZE * 256 / DDS_INTERVAL_HZ;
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

/////////////////////////////////////////////////////////
// ADC
/////////////////////////////////////////////////////////
static uint16_t g_adcResult[8];
#define ADC_STORAGE_SIZE 256 // samples
// 10ksps (100us) x 1024 samples -> sufficient for 100Hz sine wave 
static uint16_t g_adcStorage1[ADC_STORAGE_SIZE];
static uint16_t g_adcStorage2[ADC_STORAGE_SIZE];
static uint16_t g_adcStorage3[ADC_STORAGE_SIZE];
volatile uint8_t  g_adcResultReady;
static uint8_t g_adcStop;

#if ADC_CONVERSION_SIGNAL
#define ADC_CONV_START() ;
#else
#define ADC_CONV_START() EVSYS_SoftwareEventASet(1); // Channel 0 (Set Latch)
#endif

// 1 sequence = 10us (TCB0)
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
			ADC0_ChannelSelect(ADC0_CHANNEL_AIN3);
			ADC0_ConversionStart();
			ADC_CONV_START();
			break;
		case 4: // end conv
			g_adcStorage1[pos] = ADC0_ConversionResultGet();
			break;
		case 5: 
			ADC0_ChannelSelect(ADC0_CHANNEL_AIN4);
			ADC0_ConversionStart();
			ADC_CONV_START();
			break;
		case 9:
			g_adcStorage2[pos] = ADC0_ConversionResultGet();
			break;
		case 10:
			ADC0_ChannelSelect(ADC0_CHANNEL_AIN7);
			ADC0_ConversionStart();
			ADC_CONV_START();
			break;
		case 14:
			g_adcStorage3[pos] = ADC0_ConversionResultGet();
			break;
		case 15: // pos increment
			if(++pos == ADC_STORAGE_SIZE/2)
			{
				g_adcResultReady |= 1; // former half
			}
			else if(pos >= ADC_STORAGE_SIZE)
			{
				pos = 0;
				g_adcResultReady |= 2; // latter half
				
				g_adcStop = 1; // Stop conversion finished
			}
			break;
	}
	sequence = (sequence+1)&0xF; // 0-15
}

/////////////////////////////////////////////////////////
// Callback
/////////////////////////////////////////////////////////

// TCA0 Callback

void TCA0_Callback() 
{
	LED1_Toggle();
}
// TCB0 Callback

void TCB0_Callback() 
{
	DAC0_SetOutput(DDS_GetNextValue());
	
	ADC_Sequencer();
}


// fsps = 100us (10kHz)
void TCB2_Callback() 
{
#if (ADC_MODE_DEBUG == 1)
	static uint8_t cnt;
	if(++cnt >= 10)
	{
		// ADC Clock = 0.125 - 2MHz
		ADC0.SAMPCTRL = 10; // 16us/conversion
		g_adcResult[0] = ADC0_ChannelSelectAndConvert(ADC0_CHANNEL_AIN3);
		g_adcResult[1] = ADC0_ChannelSelectAndConvert(ADC0_CHANNEL_AIN4);
		g_adcResult[2] = ADC0_ChannelSelectAndConvert(ADC0_CHANNEL_AIN7);
		g_adcResultReady |= 1;
		cnt = 0;
	}
#else
	static uint16_t pos;
	g_adcStorage1[pos] = ADC0_ChannelSelectAndConvert(ADC0_CHANNEL_AIN3);
	g_adcStorage2[pos] = ADC0_ChannelSelectAndConvert(ADC0_CHANNEL_AIN4);
	g_adcStorage3[pos] = ADC0_ChannelSelectAndConvert(ADC0_CHANNEL_AIN7);
	if(++pos == ADC_STORAGE_SIZE/2)
	{
		g_adcResultReady |= 1; // former half
	}
	else if(pos >= ADC_STORAGE_SIZE)
	{
		pos = 0;
		g_adcResultReady |= 2; // latter half
	}
#endif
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
	printf("Start\n");
	printf("OP0 CAL = %d\n", OPAMP.OP0CAL);
	printf("OP1 CAL = %d\n", OPAMP.OP1CAL);
}
int main(void)
{
	uint16_t i;
	SYSTEM_Initialize();
	
	// Override VREF
	// ALWAYSON disabled; REFSEL Internal 2.048V reference; 
//    VREF.ADC0REF = VREF_REFSEL_2V048_gc;
	// ALWAYSON disabled; REFSEL Internal 2.048V reference; 
	VREF.ADC0REF = VREF_REFSEL_VDD_gc;
	
	// Override sample length
	ADC0.SAMPCTRL = 10; // 16us/conversion
	
	// Setup ADC
	// test: how it goes when convert over pull up pin
	// AIN3 = PD3
	//PORTD_set_pin_pull_mode(3, PORT_PULL_UP);
	//PORTD_pin_set_isc(3, PORT_ISC_INTDISABLE_gc); // port input enable

	// TCA0: For TCA overflow callback can be used for interval interrupt routine.
	TCA0_OverflowCallbackRegister(TCA0_Callback);
	TCA0_Start();

	// TCB0: For TCB interval interrupt is processed as capture callback, not overflow one. 
	//TCB0_OverflowCallbackRegister(TCB0_Callback);
	TCB0_CaptureCallbackRegister(TCB0_Callback);
	TCB0_Start();
	DDS_SetPhase(1000); // 1kHz
	//DDS_SetPhase(100); // 100Hz
	
	// TCB2: ADC
	TCB2_CaptureCallbackRegister(TCB2_Callback);
	//TCB2_Start();
	TCB2_Stop(); // Not use TCB2

	// Set TCB0 as most prior interrupt
	CPUINT.LVL1VEC = 14; // See DS P.70

	ENABLE_INTERRUPTS();
	
	PrintStatus();
	
	// Check register access
	//CheckRegisterAccess();

	while (1) {
		//sleep_cpu();
		//_delay_ms(100);
		//printf("A\n");
		
#if ADC_MODE_DEBUG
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
#else
		if(g_adcResultReady & 1)
		{
			g_adcResultReady &= ~1;
			for(i=0; i<ADC_STORAGE_SIZE/2; i++)
			{
				// Generic
				printf("%d,%d,%d\n", 
						g_adcStorage1[i], g_adcStorage2[i],g_adcStorage3[i]);

			}

		}
		if(g_adcResultReady & 2)
		{
			g_adcResultReady &= ~2;

			for(i=ADC_STORAGE_SIZE/2; i<ADC_STORAGE_SIZE; i++)
			{
				// Generic
				printf("%d,%d,%d\n", 
						g_adcStorage1[i], g_adcStorage2[i],g_adcStorage3[i]);

			}
		}
#endif
		//EVSYS_SoftwareEventASet(1); // Channel 0 (Set Latch)
		_delay_ms(100);
		//EVSYS_SoftwareEventASet(2); // Channel 1 (Reset Latch)
		g_adcStop = 0; // start next conversion sequence
	}
}