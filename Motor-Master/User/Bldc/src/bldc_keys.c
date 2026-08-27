/* Copyright Statement:
*
* This software/firmware and related documentation ("AutoChips Software") are
* protected under relevant copyright laws. The information contained herein is
* confidential and proprietary to AutoChips Inc. and/or its licensors. Without
* the prior written permission of AutoChips inc. and/or its licensors, any
* reproduction, modification, use or disclosure of AutoChips Software, and
* information contained herein, in whole or in part, shall be strictly
* prohibited.
*
* AutoChips Inc. (C) 2020. All rights reserved.
*
* BY OPENING THIS FILE, RECEIVER HEREBY UNEQUIVOCALLY ACKNOWLEDGES AND AGREES
* THAT THE SOFTWARE/FIRMWARE AND ITS DOCUMENTATIONS ("AUTOCHIPS SOFTWARE")
* RECEIVED FROM AUTOCHIPS AND/OR ITS REPRESENTATIVES ARE PROVIDED TO RECEIVER
* ON AN "AS-IS" BASIS ONLY. AUTOCHIPS EXPRESSLY DISCLAIMS ANY AND ALL
* WARRANTIES, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE IMPLIED
* WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE OR
* NONINFRINGEMENT. NEITHER DOES AUTOCHIPS PROVIDE ANY WARRANTY WHATSOEVER WITH
* RESPECT TO THE SOFTWARE OF ANY THIRD PARTY WHICH MAY BE USED BY,
* INCORPORATED IN, OR SUPPLIED WITH THE AUTOCHIPS SOFTWARE, AND RECEIVER AGREES
* TO LOOK ONLY TO SUCH THIRD PARTY FOR ANY WARRANTY CLAIM RELATING THERETO.
* RECEIVER EXPRESSLY ACKNOWLEDGES THAT IT IS RECEIVER'S SOLE RESPONSIBILITY TO
* OBTAIN FROM ANY THIRD PARTY ALL PROPER LICENSES CONTAINED IN AUTOCHIPS
* SOFTWARE. AUTOCHIPS SHALL ALSO NOT BE RESPONSIBLE FOR ANY AUTOCHIPS SOFTWARE
* RELEASES MADE TO RECEIVER'S SPECIFICATION OR TO CONFORM TO A PARTICULAR
* STANDARD OR OPEN FORUM. RECEIVER'S SOLE AND EXCLUSIVE REMEDY AND AUTOCHIPS'S
* ENTIRE AND CUMULATIVE LIABILITY WITH RESPECT TO THE AUTOCHIPS SOFTWARE
* RELEASED HEREUNDER WILL BE, AT AUTOCHIPS'S OPTION, TO REVISE OR REPLACE THE
* AUTOCHIPS SOFTWARE AT ISSUE, OR REFUND ANY SOFTWARE LICENSE FEES OR SERVICE
* CHARGE PAID BY RECEIVER TO AUTOCHIPS FOR SUCH AUTOCHIPS SOFTWARE AT ISSUE.
*/

/*!
* @file bldc_keys.c
*
* @brief This file provides keys control functions.
*
*/

/* ===========================================  Includes  =========================================== */
#include "gpio_drv.h"
#include "bldc_keys.h"
#include "bldc_app.h"
#include "bldc_ui_uart.h"
#include "CAN_Sample.h"

/* ============================================  Define  ============================================ */
#define FILTER_WINDOW_SIZE 100
uint16_t adc_buffer[FILTER_WINDOW_SIZE];
uint8_t buffer_index = 0;
uint8_t buffer_count = 0;
/* ===========================================  Typedef  ============================================ */

/* ==========================================  Variables  =========================================== */
MC_STATUS g_mcStatus = POWER_ON;            /*!< define motor operation status */
MC_STATUS g_mcBufStatus = TEMPORARY_BUFFER; /*!< define motor operation buffer status */

uint16_t P_AdcValue = 0;
uint16_t T_AdcValue = 0;

/*!< BLDC control mode */
typedef enum {
    AUTO_MODE,     
    MANUAL_MODE    
} ControlMode_t;

ControlMode_t currentMode = AUTO_MODE;

/* ====================================  Functions declaration  ===================================== */
uint16_t filter_adc(uint16_t raw_adc) 
{
    adc_buffer[buffer_index] = raw_adc;
    buffer_index = (buffer_index + 1) % FILTER_WINDOW_SIZE;

    if (buffer_count < FILTER_WINDOW_SIZE) {
        buffer_count++;
    }

    uint16_t filtered_value;
    if (buffer_count == 1) {
        filtered_value = raw_adc;  
    } else {
        uint32_t sum = 0;
        for (int i = 0; i < buffer_count; i++) {
            sum += adc_buffer[i];
        }
        uint16_t average = (uint16_t)(sum / buffer_count);
        filtered_value = (raw_adc + average) / 2;  
    }
    return filtered_value;
}
/* ======================================  Functions define  ======================================== */
/*!
* @brief Get the response of pressing each key on the control board.
*        The keys action are judged by the ADC value:
*        when ADC value is in [ 0, START_STOP_MAX ], it corresponds to the Start / Stop key;
*        when ADC value is in [ FORWARD_REVERSE_MIN, FORWARD_REVERSE_MAX ], it corresponds to the Forward / Reverse key;
*        when ADC value is in [ FAST_MIN, FAST_MAX ], it corresponds to the Fast key;
*        when ADC value is in [ SLOW_MIN, SLOW_MAX ], it corresponds to the Slow key.
*
* @param[in] none
* @return none
*/
void MC_Keys_Read(void)
{
    int32_t keyAdcValue = 0;

    keyAdcValue = g_ADCRegularBuffer[1];

    if ((keyAdcValue > SUSPEND_MIN) && (!s_keyStartPressed))
    {
        s_keyStartPressed = 1;
        s_keyCmdCount = 0;
    }
    else if ((keyAdcValue < START_STOP_MAX) && s_keyStartPressed)
    {
        s_keyCmdCount++;
        if (s_keyCmdCount > CONFIRM_COUNT)
        {
            s_keyStartPressed = 0;
            if (Get_McStatus() == IDLE)
            {
                PushIn_McBufStatus(START);
            }
            else
            {
                PushIn_McBufStatus(STOP);
            }
            s_keyCmdCount = 0;
        }
    }
    else if ((keyAdcValue > SUSPEND_MIN) && (!s_keyDirPressed))
    {
        s_keyDirPressed = 1;
        s_keyCmdCount = 0;
    }
    else if (((keyAdcValue > FORWARD_REVERSE_MIN) && (keyAdcValue < FORWARD_REVERSE_MAX)) && (s_keyDirPressed))
    {
        s_keyCmdCount++;
        if (s_keyCmdCount > CONFIRM_COUNT)
        {
            s_keyDirPressed = 0;

            if (pBldcVarsCfg->motorDir == 1)
            {
                pBldcVarsCfg->motorDir = -1;
            }
            else
            {
                pBldcVarsCfg->motorDir = 1;
            }
//            g_bldc_speedCmd.speedTarget = MATH_Abs(g_bldc_speedCmd.speedTarget) * pBldcVarsCfg->motorDir;

            s_keyCmdCount = 0;
        }
    }
    else if ((keyAdcValue > SUSPEND_MIN) && (!s_keyUpPressed))
    {
        s_keyUpPressed = 1;
        s_keyCmdCount = 0;
    }
    else if (((keyAdcValue > FAST_MIN) && (keyAdcValue < FAST_MAX)) && (s_keyUpPressed))
    {
        s_keyCmdCount++;
        if (s_keyCmdCount > CONFIRM_COUNT)
        {
            s_keyUpPressed = 0;
            g_bldc_speedCmd.speedTarget += (pBldcVarsCfg->motorDir * SPEED_CHANGE_STEP);
            s_keyCmdCount = 0;
        }
    }
    else if ((keyAdcValue > SUSPEND_MIN) && (!s_keyDownPressed))
    {
        s_keyDownPressed = 1;
        s_keyCmdCount = 0;
    }
    else if (((keyAdcValue > SLOW_MIN) && (keyAdcValue < SLOW_MAX)) && (s_keyDownPressed))
    {
        s_keyCmdCount++;
        if (s_keyCmdCount > CONFIRM_COUNT)
        {
            s_keyDownPressed = 0;
            g_bldc_speedCmd.speedTarget -= (pBldcVarsCfg->motorDir * SPEED_CHANGE_STEP);
            s_keyCmdCount = 0;
        }
    }
    else
    {
        /* do nothing */
    }
}

/*!
* @brief Get the main status of motor control right now.
*
* @param[in] none
* @return MC_STATUS: current motor control main status
*/
MC_STATUS Get_McStatus(void)
{
    return g_mcStatus;
}

/*!
* @brief Set the main status of motor control right now.
*
* @param[in] MC_STATUS: status to beset
* @return none
*/
void Set_McStatus(MC_STATUS status)
{
    g_mcStatus = status;
}

/*!
* @brief Push the buffer status in motor control main status buffer.
*
* @param[in] MC_STATUS: statusBuffer to store
* @return none
*/
void PushIn_McBufStatus(MC_STATUS statusBuffer)
{
    if (g_mcBufStatus == TEMPORARY_BUFFER)
    {
        g_mcBufStatus = statusBuffer;
    }
}

/*!
* @brief Pull out buffer status to refresh motor control main status.
*
* @param[in] none
* @return none
*/
void PullOut_McBufStatus(void)
{
    if (g_mcBufStatus != TEMPORARY_BUFFER)
    {
        g_mcStatus = g_mcBufStatus;
        g_mcBufStatus = TEMPORARY_BUFFER;
    }
}

/*!
 * @brief Read the IO input level for one pin.
 *
 * @param[in] base: GPIO base pointer (GPIOA, GPIOB, GPIOC, etc.)
 * @param[in] pin: The pin number to be read
 * @return Pin value read:
 *            - 0: corresponding pin is low
 *            - 1: corresponding pin is high
 */
gpio_level_type_t GPIO_ReadPin(const GPIO_Type * const base, gpio_channel_type_t pin)
{
    return (gpio_level_type_t)((base->PIDR >> pin) & 1U);
}



/*!
* @brief PD1--Manual/Auto mode switching
				 PD0--Forced start switch
*
* @param[in] none
* @return none
*/
void keys_control(void)
{
		uint8_t key0_value = 1;
		key0_value = GPIO_ReadPin(GPIOD,GPIO_PIN_0);
		
		uint8_t key1_value = 1;
		key1_value = GPIO_ReadPin(GPIOD,GPIO_PIN_1);
	
		if ((key1_value) && (!s_keyStartPressed))
		{
				currentMode = AUTO_MODE;
				s_keyStartPressed = 1;
				s_keyCmdCount = 0;
				printf("Start in AUTO Mode\n");
				Auto_Flag = 1;
		}
		else if ((key1_value == 0) && s_keyStartPressed)
		{
        s_keyCmdCount++;
        if (s_keyCmdCount > CONFIRM_COUNT)
        {
						currentMode = MANUAL_MODE; 
						printf("Switched to Manual Mode\n");
						PushIn_McBufStatus(STOP);
						s_keyStartPressed = 0;
						s_keyCmdCount = 0;
				}
    }
		
		if (currentMode == AUTO_MODE)
		{
//				P_AdcValue = filter_adc(g_ADCRegularBuffer[1]);
				if (P_AdcValue < 1590)
				{
						s_adcCmdCount++;
						if (s_adcCmdCount > ATUO_COUNT)
						{
//								if (Auto_Flag && (Get_McStatus() == IDLE))
								if (Auto_Flag)
								{
										g_bldc_speedCmd.speedTarget = 18108;
										PushIn_McBufStatus(START);
										printf("auto_start\r\n");
//										GPIO_DRV_WritePin(GPIOE, 5U, 0);
										Auto_Flag = 0;
								}
								s_adcCmdCount = 0;
						}
				}
				else if (P_AdcValue > 1875)
				{
						s_adcCmdCount++;
						if (s_adcCmdCount > ATUO_COUNT)
						{
								if(!Auto_Flag)
								{
										PushIn_McBufStatus(STOP);
										printf("auto_stop\r\n");
//										GPIO_DRV_WritePin(GPIOE, 5U, 1);
										Auto_Flag = 1;
								}
								s_adcCmdCount = 0;
						}
				}
		}
		else if(currentMode == MANUAL_MODE)
		{
				if((key0_value) && (!Manual_Flag))
				{
						PushIn_McBufStatus(STOP);
						Manual_Flag = 1;
						s_keyCmdCount = 0;
				}
				else if ((key0_value == 0) && Manual_Flag)
				{
					  s_keyCmdCount++;
						if (s_keyCmdCount > CONFIRM_COUNT)
						{
								if (Get_McStatus() == IDLE)
								{
										g_bldc_speedCmd.speedTarget = 18108;
										PushIn_McBufStatus(START);
										printf("manual_start\r\n");
										Manual_Flag = 0;
										s_keyCmdCount = 0;
								}
						}
				}
		}
}


void temp_protect(void)
{
		static uint8_t temp_fault_flag = 0;
		static uint8_t power_on_start = 1;
		if(power_on_start == 1)
		{
			if(g_timerOutFlag >1)
			{
				printf("power_on = 0,keys_control start\r\n");
				power_on_start = 0;
			}
		}
		
//		T_AdcValue = g_ADCRegularBuffer[0];

		if(!temp_fault_flag)
		{
			if(T_AdcValue>TEMP_ADC_UPPER_THRESHOLD || T_AdcValue <TEMP_ADC_LOWER_THRESHOLD)
			{
				t_adcCmdCount++;
				if(t_adcCmdCount > ATUO_COUNT)
				{
					temp_fault_flag = 1;
					PushIn_McBufStatus(STOP);
					printf("temp_over\r\n");
					t_adcCmdCount = 0;
				}
			}
			else
			{
				t_adcCmdCount = 0;
			}
		}
		else
		{
			if (T_AdcValue < (TEMP_ADC_UPPER_THRESHOLD - TEMP_HYSTERESIS) && 
            T_AdcValue > (TEMP_ADC_LOWER_THRESHOLD + TEMP_HYSTERESIS)) {
						temp_fault_flag = 0; 
						Auto_Flag = 0;
							
						P_AdcValue = filter_adc(g_ADCRegularBuffer[1]);
						if(1730 < P_AdcValue && P_AdcValue < 2130)
						{
							c_adcCmdCount++;
							if (c_adcCmdCount > ATUO_COUNT)
							{
								if (Get_McStatus() == IDLE)
								{
									g_bldc_speedCmd.speedTarget = 18108;
									PushIn_McBufStatus(START);
									printf("temp_normal_start\r\n");
									c_adcCmdCount = 0;
								}
							}
						}
        }
		}
		
		if(!temp_fault_flag)
		{
			if(!power_on_start)
			{
				keys_control();
			}
		}
}
/* =============================================  EOF  ============================================== */
