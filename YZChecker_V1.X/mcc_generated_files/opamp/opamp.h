/**
 * OPAMP Generated Driver API Header File
 * 
 * @file opamp.h
 * 
 * @defgroup opamp OPAMP
 * 
 * @brief This file contains API prototypes and other data types for the OPAMP module.
 *
 * @version OPAMP Driver Version v1.0.1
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

#ifndef OPAMP_H_INCLUDED
#define OPAMP_H_INCLUDED

#include "../system/utils/compiler.h"
#include <stdbool.h>

#define OPAMP_TIMEBASE_VALUE (19)

/**
 * @ingroup opamp
 * @brief Initializes the OPAMP module. This is called only once before calling other OPAMP APIs.
 * @param None.
 * @return None.
 */
void OPAMP_Initialize(void);

/**
 * @ingroup opamp
 * @brief Enables the OPAMP system.
 * @param None.
 * @return None.
 */
void OPAMP_EnableSystem(void);

/**
 * @ingroup opamp
 * @brief Disables the OPAMP system.
 * @param None.
 * @return None.
 */
void OPAMP_DisableSystem(void);
        
//OP0 Cascaded Inverting PGA APIs

/**
 * @ingroup opamp
 * @brief Sets the bottom resistor connection of the OP0 internal resistor ladder.
 * @param value - Desired bottom resistor connection. For the available bottom resistor connections, refer to the OPAMP_MUXBOT_t enum in the device header file.
 * @return None.
 */
void OPAMP_SetOP0BottomResMux(OPAMP_OP0RESMUX_MUXBOT_t value);

/**
 * @ingroup opamp
 * @brief Sets the R1 and R2 values of the OP0 internal resistor ladder.
 * @param value - Desired resistor selection. For the available resistor values, refer to the OPAMP_MUXWIP_t enum in the device header file.
 * @return None.
 */
void OPAMP_SetOP0WiperResMux(OPAMP_OP0RESMUX_MUXWIP_t value);

/**
 * @ingroup opamp
 * @brief Sets the OP0 settle time. 
 * @param settleTime - Desired settle time of 0 to 127 ??s
 * @return None.
 */
void OPAMP_SetOP0SettleTime(uint8_t settleTime);

/**
 * @ingroup opamp
 * @brief Checks if the OP0 settling time is finished.
 * @param None.
 * @retval True - The allowed settling time is finished
 * @retval False - OP0 is still waiting for settling related to enabling or configuration changes
 */
bool OPAMP_IsOP0Settled(void);

/**
 * @ingroup opamp
 * @brief Sets the OP0 offset calibration. 
 * @param calValue - Desired input offset calibration value
 * @return None.
 */
void OPAMP_SetOP0OffsetCalibration(uint8_t calValue);

//OP1 Cascaded Inverting PGA APIs

/**
 * @ingroup opamp
 * @brief Sets the R1 and R2 values of the OP1 internal resistor ladder.
 * @param value - Desired resistor selection. For the available resistor values, refer to the OPAMP_MUXWIP_t enum in the device header file.
 * @return None.
 */
void OPAMP_SetOP1WiperResMux(OPAMP_OP1RESMUX_MUXWIP_t value);

/**
 * @ingroup opamp
 * @brief Sets the OP1 settle time.
 * @param settleTime - Desired settle time of 0 to 127 ??s
 * @return None.
 */
void OPAMP_SetOP1SettleTime(uint8_t settleTime);

/**
 * @ingroup opamp
 * @brief Checks if the OP1 settling time is finished.
 * @param None.
 * @retval True - The allowed settling time is finished
 * @retval False - OP1 is still waiting for settling related to enabling or configuration changes
 */
bool OPAMP_IsOP1Settled(void);

/**
 * @ingroup opamp
 * @brief Sets the OP1 offset calibration.
 * @param calValue - Desired input offset calibration value
 * @return None.
 */
void OPAMP_SetOP1OffsetCalibration(uint8_t calValue);
        
#endif /* OPAMP_H_INCLUDED */
