/**
 * AC1 Generated Driver File
 * 
 * @file ac1.c
 * 
 * @ingroup  ac1
 * 
 * @brief This file contains the API implementation for the AC1 driver.
 *
 * @version AC1 Driver Version 1.1.0
*/
/*
? [2026] Microchip Technology Inc. and its subsidiaries.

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

#include <util/atomic.h>
#include "../ac1.h"

static ac_cb_t AC1_cb = NULL;

int8_t AC1_Initialize(void)
{
    //WINSEL Select ACn+1 as upper limit in window compare; 
    AC1.CTRLB = (uint8_t)0x1U;

    //DACREF 102; 
    AC1.DACREF = (uint8_t)0x66U;
    
    //CMP disabled; INTMODE Window interrupt when input above both references; 
    AC1.INTCTRL = (uint8_t)0x0U;
    
    //INITVAL LOW; INVERT disabled; MUXNEG DAC Reference; MUXPOS Positive Pin 2;   
    AC1.MUXCTRL = (uint8_t)0x13U;

    
    //ENABLE enabled; HYSMODE No hysteresis; OUTEN disabled; POWER Power profile 0, Shortest response time, highest consumption; RUNSTDBY disabled; 
    AC1.CTRLA = (uint8_t)0x1U;

    return 0;
}

ISR(AC1_AC_vect)
{
    /* The interrupt flag has to be cleared manually */
    AC1.STATUS = (uint8_t)AC_CMPIF_bm;
    if (AC1_cb != NULL)
    {
        AC1_cb();
    }
}

void AC1_MuxSet(uint8_t mode)
{
    uint8_t temp;
    temp = AC1.MUXCTRL;
    temp &= (uint8_t)(~((uint8_t)AC_MUXPOS_gm | (uint8_t)AC_MUXNEG_gm));
    temp |= mode;
    AC1.MUXCTRL = temp;
}

void AC1_Invert(bool config)
{     
    if (true == config)
    {
        AC1.MUXCTRL |=  (uint8_t)AC_INVERT_bm;
    }
    else
    {
        AC1.MUXCTRL &= (uint8_t)(~AC_INVERT_bm);
    }
}

bool AC1_Read(void)
{
    uint8_t nullValue = 0U;
    return ((AC1.STATUS & (uint8_t)AC_CMPSTATE_bm) != nullValue);
}

void AC1_CallbackRegister(ac_cb_t comparator_cb)
{
    AC1_cb = comparator_cb;
}

void AC1_DACRefValueSet (uint8_t value)
{ 
    AC1.DACREF = value;
}
