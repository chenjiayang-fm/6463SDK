/**************************************************************************************************************
 * altobeam iot ADC file 
 *
 * Copyright (c) 2018, altobeam.inc   All rights reserved.
 * Permission is hereby granted for use on Altobeam IOT 6431 only,
 * in which case ,it is free to  redistribute it and/or modify
 *
*****************************************************************************************************************/
/*
 * adc.h
 *
 *  Created on: 2018-11-23
 *      Author: NANXIAOFENG
 */

#ifndef ADC_H_
#define ADC_H_

#include"type.h"

void HAL_ADC_Init(u8 measure_pin_idx);
void HAL_ADC_Enable(void);
void HAL_ADC_Disable(void);
/* Return mV [0-9V] */
uint32 HAL_ADC_read();
/* Return MeasCode Value */
uint32 HAL_ADC_read_Raw_Value();

#endif /* ADC_H_ */
