/**********************************************************************************************
 *
 * Module: ADC
 *
 * File Name: ADC.h
 *
 * Description: Header file for the TM4C123GH6PM ADC driver
 *
 * Author: Sharaf
 *
 ***********************************************************************************************/

#ifndef ADC_H_
#define ADC_H_

#include "std_types.h"
//#include "Common_Macros.h"


void ADC_Init(void);
void ADC_StartConv(void);
uint16 ADC_Read(void);


#endif /* ADC_H_ */
