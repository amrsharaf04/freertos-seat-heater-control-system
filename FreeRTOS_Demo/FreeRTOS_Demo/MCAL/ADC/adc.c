/**********************************************************************************************
 *
 * Module: ADC
 *
 * File Name: ADC.c
 *
 * Description: Source file for the TM4C123GH6PM ADC driver
 *
 * Author: Sharaf
 *
 ***********************************************************************************************/

#include "ADC.h"
#include "tm4c123gh6pm_registers.h"


void ADC_Init(void)
{
    /* Enable clock for ADC0 module */
    SYSCTL_RCGCADC_REG |= 0x01;
    while(!(SYSCTL_PRADC_REG & 0x01));

    ADC0_ADCACTSS_REG &= 0x00;                                      /* Disable sample sequencers */
    ADC0_ADCEMUX_REG &= 0x00;                                       /* Configure the event multiplexer to use processor trigger */
    ADC0_ADCSSPRI_REG = 0x00;                                       /* Set priority for sample sequencers */
    ADC0_ADCSSMUX0_REG = 0x83;                                      /* Set AIN3 (PE0) for first sample & AIN8 (PE5) for second sample */
    ADC0_ADCSSCTL0_REG = 0x60;                                      /* AIN3 Normal Sample and AIN8 End-of-sequence */
    ADC0_ADCIM_REG |= 0x01;                                         /* Enable interrupt for sample sequencer 0 */
    ADC0_ADCACTSS_REG |= 0x01;                                      /* Enable sample sequencer 0 */
    ADC0_ADCISC_REG = 0x01;                                         /* Clear interrupt status */
    NVIC_PRI3_REG = (NVIC_PRI3_REG & 0xFF1FFFFF) | (6 << 21);       /* Set NVIC priority for ADC0 interrupt */
    NVIC_EN0_REG |= (1 << 14);                                      /* Enable ADC0 interrupt in NVIC */
}

void ADC_StartConv(void)
{
    ADC0_ADCPSSI_REG|=1;
}

uint16 ADC_Read(void)
{
    return ADC0_ADCSSFIFO0_REG & 0x0FFF;
}
