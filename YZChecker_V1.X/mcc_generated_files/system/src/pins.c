/**
 * Generated Driver File
 * 
 * @file pins.c
 * 
 * @ingroup  pinsdriver
 * 
 * @brief This is generated driver implementation for pins. 
 *        This file provides implementations for pin APIs for all pins selected in the GUI.
 *
 * @version Driver Version 1.1.0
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

#include "../pins.h"

static void (*IO_PD4_InterruptHandler)(void);
static void (*IO_PA6_InterruptHandler)(void);
static void (*IO_PD3_InterruptHandler)(void);
static void (*IO_PD2_InterruptHandler)(void);
static void (*IO_PD5_InterruptHandler)(void);
static void (*RXD_InterruptHandler)(void);
static void (*TXD_InterruptHandler)(void);
static void (*IO_PD6_InterruptHandler)(void);
static void (*IO_PD1_InterruptHandler)(void);
static void (*IO_PD7_InterruptHandler)(void);
static void (*IO_PF0_InterruptHandler)(void);
static void (*IO_PF1_InterruptHandler)(void);
static void (*IO_PA7_InterruptHandler)(void);
static void (*VHOLD_InterruptHandler)(void);
static void (*POW_SW_InterruptHandler)(void);
static void (*ALT_SW_InterruptHandler)(void);
static void (*SEL_CAL_InterruptHandler)(void);
static void (*SEL_RANGE_InterruptHandler)(void);
static void (*LCD_DO_InterruptHandler)(void);
static void (*LCD_RS_InterruptHandler)(void);
static void (*LCD_SCK_InterruptHandler)(void);
static void (*LCD_CS_InterruptHandler)(void);

void PIN_MANAGER_Initialize()
{

  /* OUT Registers Initialization */
    PORTA.OUT = 0x1;
    PORTC.OUT = 0x0;
    PORTD.OUT = 0x0;
    PORTF.OUT = 0x0;

  /* DIR Registers Initialization */
    PORTA.DIR = 0xF1;
    PORTC.DIR = 0xF;
    PORTD.DIR = 0x40;
    PORTF.DIR = 0x0;

  /* PINxCTRL registers Initialization */
    PORTA.PIN0CTRL = 0x0;
    PORTA.PIN1CTRL = 0x0;
    PORTA.PIN2CTRL = 0x0;
    PORTA.PIN3CTRL = 0x8;
    PORTA.PIN4CTRL = 0x0;
    PORTA.PIN5CTRL = 0x0;
    PORTA.PIN6CTRL = 0x0;
    PORTA.PIN7CTRL = 0x0;
    PORTC.PIN0CTRL = 0x0;
    PORTC.PIN1CTRL = 0x0;
    PORTC.PIN2CTRL = 0x0;
    PORTC.PIN3CTRL = 0x0;
    PORTC.PIN4CTRL = 0x0;
    PORTC.PIN5CTRL = 0x0;
    PORTC.PIN6CTRL = 0x0;
    PORTC.PIN7CTRL = 0x0;
    PORTD.PIN0CTRL = 0x0;
    PORTD.PIN1CTRL = 0x0;
    PORTD.PIN2CTRL = 0x4;
    PORTD.PIN3CTRL = 0x4;
    PORTD.PIN4CTRL = 0x4;
    PORTD.PIN5CTRL = 0x4;
    PORTD.PIN6CTRL = 0x0;
    PORTD.PIN7CTRL = 0x0;
    PORTF.PIN0CTRL = 0x0;
    PORTF.PIN1CTRL = 0x0;
    PORTF.PIN2CTRL = 0x0;
    PORTF.PIN3CTRL = 0x0;
    PORTF.PIN4CTRL = 0x0;
    PORTF.PIN5CTRL = 0x0;
    PORTF.PIN6CTRL = 0x8;
    PORTF.PIN7CTRL = 0x0;

  /* PORTMUX Initialization */
    PORTMUX.ACROUTEA = 0x0;
    PORTMUX.CCLROUTEA = 0x1;
    PORTMUX.EVSYSROUTEA = 0x1;
    PORTMUX.SPIROUTEA = 0x0;
    PORTMUX.TCAROUTEA = 0x0;
    PORTMUX.TCBROUTEA = 0x0;
    PORTMUX.TCDROUTEA = 0x0;
    PORTMUX.TWIROUTEA = 0x0;
    PORTMUX.USARTROUTEA = 0x0;
    PORTMUX.ZCDROUTEA = 0x0;

  // register default ISC callback functions at runtime; use these methods to register a custom function
    IO_PD4_SetInterruptHandler(IO_PD4_DefaultInterruptHandler);
    IO_PA6_SetInterruptHandler(IO_PA6_DefaultInterruptHandler);
    IO_PD3_SetInterruptHandler(IO_PD3_DefaultInterruptHandler);
    IO_PD2_SetInterruptHandler(IO_PD2_DefaultInterruptHandler);
    IO_PD5_SetInterruptHandler(IO_PD5_DefaultInterruptHandler);
    RXD_SetInterruptHandler(RXD_DefaultInterruptHandler);
    TXD_SetInterruptHandler(TXD_DefaultInterruptHandler);
    IO_PD6_SetInterruptHandler(IO_PD6_DefaultInterruptHandler);
    IO_PD1_SetInterruptHandler(IO_PD1_DefaultInterruptHandler);
    IO_PD7_SetInterruptHandler(IO_PD7_DefaultInterruptHandler);
    IO_PF0_SetInterruptHandler(IO_PF0_DefaultInterruptHandler);
    IO_PF1_SetInterruptHandler(IO_PF1_DefaultInterruptHandler);
    IO_PA7_SetInterruptHandler(IO_PA7_DefaultInterruptHandler);
    VHOLD_SetInterruptHandler(VHOLD_DefaultInterruptHandler);
    POW_SW_SetInterruptHandler(POW_SW_DefaultInterruptHandler);
    ALT_SW_SetInterruptHandler(ALT_SW_DefaultInterruptHandler);
    SEL_CAL_SetInterruptHandler(SEL_CAL_DefaultInterruptHandler);
    SEL_RANGE_SetInterruptHandler(SEL_RANGE_DefaultInterruptHandler);
    LCD_DO_SetInterruptHandler(LCD_DO_DefaultInterruptHandler);
    LCD_RS_SetInterruptHandler(LCD_RS_DefaultInterruptHandler);
    LCD_SCK_SetInterruptHandler(LCD_SCK_DefaultInterruptHandler);
    LCD_CS_SetInterruptHandler(LCD_CS_DefaultInterruptHandler);
}

/**
  Allows selecting an interrupt handler for IO_PD4 at application runtime
*/
void IO_PD4_SetInterruptHandler(void (* interruptHandler)(void)) 
{
    IO_PD4_InterruptHandler = interruptHandler;
}

void IO_PD4_DefaultInterruptHandler(void)
{
    // add your IO_PD4 interrupt custom code
    // or set custom function using IO_PD4_SetInterruptHandler()
}
/**
  Allows selecting an interrupt handler for IO_PA6 at application runtime
*/
void IO_PA6_SetInterruptHandler(void (* interruptHandler)(void)) 
{
    IO_PA6_InterruptHandler = interruptHandler;
}

void IO_PA6_DefaultInterruptHandler(void)
{
    // add your IO_PA6 interrupt custom code
    // or set custom function using IO_PA6_SetInterruptHandler()
}
/**
  Allows selecting an interrupt handler for IO_PD3 at application runtime
*/
void IO_PD3_SetInterruptHandler(void (* interruptHandler)(void)) 
{
    IO_PD3_InterruptHandler = interruptHandler;
}

void IO_PD3_DefaultInterruptHandler(void)
{
    // add your IO_PD3 interrupt custom code
    // or set custom function using IO_PD3_SetInterruptHandler()
}
/**
  Allows selecting an interrupt handler for IO_PD2 at application runtime
*/
void IO_PD2_SetInterruptHandler(void (* interruptHandler)(void)) 
{
    IO_PD2_InterruptHandler = interruptHandler;
}

void IO_PD2_DefaultInterruptHandler(void)
{
    // add your IO_PD2 interrupt custom code
    // or set custom function using IO_PD2_SetInterruptHandler()
}
/**
  Allows selecting an interrupt handler for IO_PD5 at application runtime
*/
void IO_PD5_SetInterruptHandler(void (* interruptHandler)(void)) 
{
    IO_PD5_InterruptHandler = interruptHandler;
}

void IO_PD5_DefaultInterruptHandler(void)
{
    // add your IO_PD5 interrupt custom code
    // or set custom function using IO_PD5_SetInterruptHandler()
}
/**
  Allows selecting an interrupt handler for RXD at application runtime
*/
void RXD_SetInterruptHandler(void (* interruptHandler)(void)) 
{
    RXD_InterruptHandler = interruptHandler;
}

void RXD_DefaultInterruptHandler(void)
{
    // add your RXD interrupt custom code
    // or set custom function using RXD_SetInterruptHandler()
}
/**
  Allows selecting an interrupt handler for TXD at application runtime
*/
void TXD_SetInterruptHandler(void (* interruptHandler)(void)) 
{
    TXD_InterruptHandler = interruptHandler;
}

void TXD_DefaultInterruptHandler(void)
{
    // add your TXD interrupt custom code
    // or set custom function using TXD_SetInterruptHandler()
}
/**
  Allows selecting an interrupt handler for IO_PD6 at application runtime
*/
void IO_PD6_SetInterruptHandler(void (* interruptHandler)(void)) 
{
    IO_PD6_InterruptHandler = interruptHandler;
}

void IO_PD6_DefaultInterruptHandler(void)
{
    // add your IO_PD6 interrupt custom code
    // or set custom function using IO_PD6_SetInterruptHandler()
}
/**
  Allows selecting an interrupt handler for IO_PD1 at application runtime
*/
void IO_PD1_SetInterruptHandler(void (* interruptHandler)(void)) 
{
    IO_PD1_InterruptHandler = interruptHandler;
}

void IO_PD1_DefaultInterruptHandler(void)
{
    // add your IO_PD1 interrupt custom code
    // or set custom function using IO_PD1_SetInterruptHandler()
}
/**
  Allows selecting an interrupt handler for IO_PD7 at application runtime
*/
void IO_PD7_SetInterruptHandler(void (* interruptHandler)(void)) 
{
    IO_PD7_InterruptHandler = interruptHandler;
}

void IO_PD7_DefaultInterruptHandler(void)
{
    // add your IO_PD7 interrupt custom code
    // or set custom function using IO_PD7_SetInterruptHandler()
}
/**
  Allows selecting an interrupt handler for IO_PF0 at application runtime
*/
void IO_PF0_SetInterruptHandler(void (* interruptHandler)(void)) 
{
    IO_PF0_InterruptHandler = interruptHandler;
}

void IO_PF0_DefaultInterruptHandler(void)
{
    // add your IO_PF0 interrupt custom code
    // or set custom function using IO_PF0_SetInterruptHandler()
}
/**
  Allows selecting an interrupt handler for IO_PF1 at application runtime
*/
void IO_PF1_SetInterruptHandler(void (* interruptHandler)(void)) 
{
    IO_PF1_InterruptHandler = interruptHandler;
}

void IO_PF1_DefaultInterruptHandler(void)
{
    // add your IO_PF1 interrupt custom code
    // or set custom function using IO_PF1_SetInterruptHandler()
}
/**
  Allows selecting an interrupt handler for IO_PA7 at application runtime
*/
void IO_PA7_SetInterruptHandler(void (* interruptHandler)(void)) 
{
    IO_PA7_InterruptHandler = interruptHandler;
}

void IO_PA7_DefaultInterruptHandler(void)
{
    // add your IO_PA7 interrupt custom code
    // or set custom function using IO_PA7_SetInterruptHandler()
}
/**
  Allows selecting an interrupt handler for VHOLD at application runtime
*/
void VHOLD_SetInterruptHandler(void (* interruptHandler)(void)) 
{
    VHOLD_InterruptHandler = interruptHandler;
}

void VHOLD_DefaultInterruptHandler(void)
{
    // add your VHOLD interrupt custom code
    // or set custom function using VHOLD_SetInterruptHandler()
}
/**
  Allows selecting an interrupt handler for POW_SW at application runtime
*/
void POW_SW_SetInterruptHandler(void (* interruptHandler)(void)) 
{
    POW_SW_InterruptHandler = interruptHandler;
}

void POW_SW_DefaultInterruptHandler(void)
{
    // add your POW_SW interrupt custom code
    // or set custom function using POW_SW_SetInterruptHandler()
}
/**
  Allows selecting an interrupt handler for ALT_SW at application runtime
*/
void ALT_SW_SetInterruptHandler(void (* interruptHandler)(void)) 
{
    ALT_SW_InterruptHandler = interruptHandler;
}

void ALT_SW_DefaultInterruptHandler(void)
{
    // add your ALT_SW interrupt custom code
    // or set custom function using ALT_SW_SetInterruptHandler()
}
/**
  Allows selecting an interrupt handler for SEL_CAL at application runtime
*/
void SEL_CAL_SetInterruptHandler(void (* interruptHandler)(void)) 
{
    SEL_CAL_InterruptHandler = interruptHandler;
}

void SEL_CAL_DefaultInterruptHandler(void)
{
    // add your SEL_CAL interrupt custom code
    // or set custom function using SEL_CAL_SetInterruptHandler()
}
/**
  Allows selecting an interrupt handler for SEL_RANGE at application runtime
*/
void SEL_RANGE_SetInterruptHandler(void (* interruptHandler)(void)) 
{
    SEL_RANGE_InterruptHandler = interruptHandler;
}

void SEL_RANGE_DefaultInterruptHandler(void)
{
    // add your SEL_RANGE interrupt custom code
    // or set custom function using SEL_RANGE_SetInterruptHandler()
}
/**
  Allows selecting an interrupt handler for LCD_DO at application runtime
*/
void LCD_DO_SetInterruptHandler(void (* interruptHandler)(void)) 
{
    LCD_DO_InterruptHandler = interruptHandler;
}

void LCD_DO_DefaultInterruptHandler(void)
{
    // add your LCD_DO interrupt custom code
    // or set custom function using LCD_DO_SetInterruptHandler()
}
/**
  Allows selecting an interrupt handler for LCD_RS at application runtime
*/
void LCD_RS_SetInterruptHandler(void (* interruptHandler)(void)) 
{
    LCD_RS_InterruptHandler = interruptHandler;
}

void LCD_RS_DefaultInterruptHandler(void)
{
    // add your LCD_RS interrupt custom code
    // or set custom function using LCD_RS_SetInterruptHandler()
}
/**
  Allows selecting an interrupt handler for LCD_SCK at application runtime
*/
void LCD_SCK_SetInterruptHandler(void (* interruptHandler)(void)) 
{
    LCD_SCK_InterruptHandler = interruptHandler;
}

void LCD_SCK_DefaultInterruptHandler(void)
{
    // add your LCD_SCK interrupt custom code
    // or set custom function using LCD_SCK_SetInterruptHandler()
}
/**
  Allows selecting an interrupt handler for LCD_CS at application runtime
*/
void LCD_CS_SetInterruptHandler(void (* interruptHandler)(void)) 
{
    LCD_CS_InterruptHandler = interruptHandler;
}

void LCD_CS_DefaultInterruptHandler(void)
{
    // add your LCD_CS interrupt custom code
    // or set custom function using LCD_CS_SetInterruptHandler()
}
ISR(PORTA_PORT_vect)
{ 
    // Call the interrupt handler for the callback registered at runtime
    if(VPORTA.INTFLAGS & PORT_INT6_bm)
    {
       IO_PA6_InterruptHandler(); 
    }
    if(VPORTA.INTFLAGS & PORT_INT1_bm)
    {
       RXD_InterruptHandler(); 
    }
    if(VPORTA.INTFLAGS & PORT_INT0_bm)
    {
       TXD_InterruptHandler(); 
    }
    if(VPORTA.INTFLAGS & PORT_INT7_bm)
    {
       IO_PA7_InterruptHandler(); 
    }
    if(VPORTA.INTFLAGS & PORT_INT2_bm)
    {
       VHOLD_InterruptHandler(); 
    }
    if(VPORTA.INTFLAGS & PORT_INT3_bm)
    {
       POW_SW_InterruptHandler(); 
    }
    if(VPORTA.INTFLAGS & PORT_INT4_bm)
    {
       SEL_CAL_InterruptHandler(); 
    }
    if(VPORTA.INTFLAGS & PORT_INT5_bm)
    {
       SEL_RANGE_InterruptHandler(); 
    }
    /* Clear interrupt flags */
    VPORTA.INTFLAGS = 0xff;
}

ISR(PORTC_PORT_vect)
{ 
    // Call the interrupt handler for the callback registered at runtime
    if(VPORTC.INTFLAGS & PORT_INT0_bm)
    {
       LCD_DO_InterruptHandler(); 
    }
    if(VPORTC.INTFLAGS & PORT_INT1_bm)
    {
       LCD_RS_InterruptHandler(); 
    }
    if(VPORTC.INTFLAGS & PORT_INT2_bm)
    {
       LCD_SCK_InterruptHandler(); 
    }
    if(VPORTC.INTFLAGS & PORT_INT3_bm)
    {
       LCD_CS_InterruptHandler(); 
    }
    /* Clear interrupt flags */
    VPORTC.INTFLAGS = 0xff;
}

ISR(PORTD_PORT_vect)
{ 
    // Call the interrupt handler for the callback registered at runtime
    if(VPORTD.INTFLAGS & PORT_INT4_bm)
    {
       IO_PD4_InterruptHandler(); 
    }
    if(VPORTD.INTFLAGS & PORT_INT3_bm)
    {
       IO_PD3_InterruptHandler(); 
    }
    if(VPORTD.INTFLAGS & PORT_INT2_bm)
    {
       IO_PD2_InterruptHandler(); 
    }
    if(VPORTD.INTFLAGS & PORT_INT5_bm)
    {
       IO_PD5_InterruptHandler(); 
    }
    if(VPORTD.INTFLAGS & PORT_INT6_bm)
    {
       IO_PD6_InterruptHandler(); 
    }
    if(VPORTD.INTFLAGS & PORT_INT1_bm)
    {
       IO_PD1_InterruptHandler(); 
    }
    if(VPORTD.INTFLAGS & PORT_INT7_bm)
    {
       IO_PD7_InterruptHandler(); 
    }
    /* Clear interrupt flags */
    VPORTD.INTFLAGS = 0xff;
}

ISR(PORTF_PORT_vect)
{ 
    // Call the interrupt handler for the callback registered at runtime
    if(VPORTF.INTFLAGS & PORT_INT0_bm)
    {
       IO_PF0_InterruptHandler(); 
    }
    if(VPORTF.INTFLAGS & PORT_INT1_bm)
    {
       IO_PF1_InterruptHandler(); 
    }
    if(VPORTF.INTFLAGS & PORT_INT6_bm)
    {
       ALT_SW_InterruptHandler(); 
    }
    /* Clear interrupt flags */
    VPORTF.INTFLAGS = 0xff;
}

/**
 End of File
*/