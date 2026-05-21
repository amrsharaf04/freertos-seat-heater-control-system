/* Kernel includes. */
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "event_groups.h"

/* MCAL includes. */
#include "uart0.h"
#include "gpio.h"
#include "GPTM.h"
#include "MCAL/ADC/adc.h"
#include "tm4c123gh6pm_registers.h"


/* Definitions for the  Event Flags bits in the event group  */
#define mainDRIVER_INTERRUPT_BIT (1UL << 0UL)    /* Event bit 0, which is set by a SW1 Interrupt. */
#define mainPASSENGER_INTERRUPT_BIT (1UL << 1UL) /* Event bit 1, which is set by a SW2 Interrupt. */

#define mainDISABLED_INTENSITY_BIT (1UL << 0UL) /* Event bit 0 */
#define mainLOW_INTENSITY_BIT (1UL << 1UL)      /* Event bit 0 */
#define mainMEDIUM_INTENSITY_BIT (1UL << 2UL)   /* Event bit 1 */
#define mainHIGH_INTENSITY_BIT (1UL << 3UL)     /* Event bit 2 */

#define BUFFER_SIZE 300


/* Definitions for TaskIds*/
typedef enum
{
    DriverTask,
    PassengerTask

} TaskID;

/* Definitions for Level of Heating */
typedef enum
{
    OFF,
    LOW,
    MEDIUM,
    HIGH
} HeatingLevel_t;

typedef struct
{
    HeatingLevel_t xCurrentLevel;
    uint16 usCurrentTemp;
    uint8 *pcCurrentSeat;
    uint8 *pcHeatIntensity;
} SeatTyeInfo;

SeatTyeInfo SeatInfo[2];

typedef struct
{
    uint32 FailureTimeStamp;
    uint8 *pcCurrentSeat;
    HeatingLevel_t xCurrentLevel;
} DiagonsticsType;

DiagonsticsType Diagonstics[BUFFER_SIZE];
uint16_t usCounter = 0;


/* The HW setup function */
static void prvSetupHardware(void);

/* FreeRTOS tasks */
void vLevelSettingTempTask(void *pvParameters);
void vTempReadingTask(void *pvParameters);
void vControlTask(void *pvParameters);
void vHeatingElementTask(void *pvParameters);
void vDisplaytask(void *pvParameters);
void vRunTimeMeasurementsTask(void *pvParameters);
void vDiagonsticsTask(void *pvParameters);


/* Task RunTimeMeasurements */
uint32 ullTasksOutTime[9];
uint32 ullTasksInTime[9];
uint32 ullTasksExecutionTime[9];
uint32 ullTasksTotalTime[9];
uint32 ullResourceLocktimeIn[5]={0};
uint32 ullResourceLocktimeOut[5]={0};

/* Used to hold the handle of tasks */
TaskHandle_t xLevelSettingTempTaskHandle;
TaskHandle_t xControlTaskHandle;
TaskHandle_t xDriverTempReadingTaskHandle;
TaskHandle_t xPassengerTempReadingTaskHandle;
TaskHandle_t xHeatingElementTaskHandle;
TaskHandle_t xDisplaytaskHandle;
TaskHandle_t xRunTimeMeasurementsTaskHandle;
TaskHandle_t xDiagnosticsTaskHandle;

/* EventGroup Handle */
EventGroupHandle_t xButtonEvent;
EventGroupHandle_t xHeatingEvent;

/* CountingSemaphore Handle */
SemaphoreHandle_t xDisplayToTempTaskSync;
SemaphoreHandle_t xTempToDiagonsticsTaskSync;
SemaphoreHandle_t xSeatTemperatureBinarySem;

/* Mutex Handle*/
SemaphoreHandle_t xUARTMutex;

/*Share Resource*/
TaskID xCurrentTaskID;

/* Global Variables */
uint8 ucDriverSeatTemperature = 0;
uint8 ucPassengerSeatTemperature = 0;

int main()
{

    /* Setup the hardware for use with the Tiva C board. */
    prvSetupHardware();

    /* Create EventGroup */
    xButtonEvent = xEventGroupCreate();
    xHeatingEvent = xEventGroupCreate();

    /* Create Semaphores */
    xDisplayToTempTaskSync = xSemaphoreCreateCounting(1, 1);
    xTempToDiagonsticsTaskSync = xSemaphoreCreateBinary();
    xSeatTemperatureBinarySem = xSemaphoreCreateBinary();
    xSemaphoreGive(xSeatTemperatureBinarySem);

    /* Create Mutex */
    xUARTMutex = xSemaphoreCreateMutex();

    /* Create Tasks here */
    xTaskCreate(vLevelSettingTempTask, "Driver Seat Buttons", configMINIMAL_STACK_SIZE, NULL, 3, &xLevelSettingTempTaskHandle);

    xTaskCreate(vHeatingElementTask, "Heating Element Task", configMINIMAL_STACK_SIZE, NULL, 3, &xHeatingElementTaskHandle);

    xTaskCreate(vTempReadingTask, "Driver Seat Temperature Sensor", configMINIMAL_STACK_SIZE, (void *)DriverTask, 2, &xDriverTempReadingTaskHandle);

    xTaskCreate(vTempReadingTask, "Passenger Seat Temperature Sensor", configMINIMAL_STACK_SIZE, (void *)PassengerTask, 2, &xPassengerTempReadingTaskHandle);

    xTaskCreate(vControlTask, "Control Task", configMINIMAL_STACK_SIZE, NULL, 2, &xControlTaskHandle);

    xTaskCreate(vDisplaytask, "Display Task", configMINIMAL_STACK_SIZE, NULL, 1, &xDisplaytaskHandle);

    xTaskCreate(vRunTimeMeasurementsTask, "Run time Measurements",configMINIMAL_STACK_SIZE, NULL, 1, &xRunTimeMeasurementsTaskHandle);

    xTaskCreate(vDiagonsticsTask, "Diagnostics Task", configMINIMAL_STACK_SIZE, NULL, 1, &xDiagnosticsTaskHandle);


    vTaskSetApplicationTaskTag( xLevelSettingTempTaskHandle,    ( TaskHookFunction_t ) 1 );
    vTaskSetApplicationTaskTag( xHeatingElementTaskHandle,      ( TaskHookFunction_t ) 2 );
    vTaskSetApplicationTaskTag( xDriverTempReadingTaskHandle,   ( TaskHookFunction_t ) 3 );
    vTaskSetApplicationTaskTag( xPassengerTempReadingTaskHandle,( TaskHookFunction_t ) 4 );
    vTaskSetApplicationTaskTag( xControlTaskHandle,             ( TaskHookFunction_t ) 5 );
    vTaskSetApplicationTaskTag( xDisplaytaskHandle,             ( TaskHookFunction_t ) 6 );
    vTaskSetApplicationTaskTag( xRunTimeMeasurementsTaskHandle, ( TaskHookFunction_t ) 7 );
    vTaskSetApplicationTaskTag( xDiagnosticsTaskHandle,         ( TaskHookFunction_t ) 8 );


    /* Now all the tasks have been started - start the scheduler.

    NOTE : Tasks run in system mode and the scheduler runs in Supervisor mode.
    The processor MUST be in supervisor mode when vTaskStartScheduler is
    called.  The demo applications included in the FreeRTOS.org download switch
    to supervisor mode prior to main being called.  If you are not using one of
    these demo application projects then ensure Supervisor mode is used here. */
    vTaskStartScheduler();

    /* Should never reach here!  If you do then there was not enough heap
    available for the idle task to be created. */
    for (;;)
        ;
}

static void prvSetupHardware(void)
{
    /* Place here any needed HW initialization such as GPIO, UART, etc.  */
    UART0_Init();
    GPIO_BuiltinButtonsLedsInit();
    GPIO_SW1EdgeTriggeredInterruptInit();
    GPIO_SW2EdgeTriggeredInterruptInit();
    GPTM_WTimer0Init();
    ADC_Init();
    GPIO_ExternalLedsInit();
}

/* Task to handle button presses and adjust heating levels */
void vLevelSettingTempTask(void *pvParameters)
{
    EventBits_t xBitsToWaitFor = (mainDRIVER_INTERRUPT_BIT | mainPASSENGER_INTERRUPT_BIT);
    EventBits_t xEventGroupValue;
    HeatingLevel_t xDriverPrevLevel = OFF;
    HeatingLevel_t xPassengerPrevLevel = OFF;
    for (;;)
    {
        /* Block to wait for event bits to become set within the event group. */
        xEventGroupValue = xEventGroupWaitBits(xButtonEvent,   /* The event group to read. */
                                               xBitsToWaitFor, /* Bits to test. */
                                               pdTRUE,         /* Clear bits on exit if the unblock condition is met. */
                                               pdFALSE,        /* Don't wait for all bits. */
                                               portMAX_DELAY); /* Don't time out. */

        if ((xEventGroupValue & mainDRIVER_INTERRUPT_BIT) != 0)
        {
            if(xDriverPrevLevel == HIGH)
            {
                xDriverPrevLevel = OFF;
            }
            else
            {
                xDriverPrevLevel += 1;
            }

            SeatInfo[DriverTask].xCurrentLevel = xDriverPrevLevel;

        }
        else if ((xEventGroupValue & mainPASSENGER_INTERRUPT_BIT) != 0)
        {
            if(xPassengerPrevLevel == HIGH)
            {
                xPassengerPrevLevel = OFF;
            }
            else
            {
                xPassengerPrevLevel += 1;
            }

            SeatInfo[PassengerTask].xCurrentLevel = xPassengerPrevLevel;

        }
    }
}

/* Read the Temperature input for both tasks driver and passenger */
void vTempReadingTask(void *pvParameters)
{
    TaskID xxGetTaskID = (TaskID)pvParameters;
    TickType_t xPreviousWakeTime = xTaskGetTickCount();
    TickType_t xPeriodicity = pdMS_TO_TICKS(40 + (xxGetTaskID * 20));

    for (;;)
    {
        vTaskDelayUntil(&xPreviousWakeTime, xPeriodicity);
        ADC_StartConv();
        ullResourceLocktimeIn[0] = GPTM_WTimer0Read();
        xSemaphoreTake(xSeatTemperatureBinarySem, portMAX_DELAY);
        if (xSemaphoreTake(xDisplayToTempTaskSync, portMAX_DELAY) == pdTRUE)
        {
            xCurrentTaskID = xxGetTaskID;
            if(xxGetTaskID == DriverTask)
            {
                SeatInfo[xxGetTaskID].pcCurrentSeat = "Driver";

                if (ucDriverSeatTemperature < 5 || ucDriverSeatTemperature >= 40)
                {
                    GPIO_RedLedOn();
                    Diagonstics[usCounter].FailureTimeStamp = GPTM_WTimer0Read();
                    Diagonstics[usCounter].pcCurrentSeat = SeatInfo[DriverTask].pcCurrentSeat;
                    Diagonstics[usCounter].xCurrentLevel = SeatInfo[DriverTask].xCurrentLevel;
                    ullResourceLocktimeOut[DriverTask] = GPTM_WTimer0Read();
                    xSemaphoreGive(xTempToDiagonsticsTaskSync);
                }
                else
                {
                    SeatInfo[DriverTask].usCurrentTemp = ucDriverSeatTemperature;
                    ullResourceLocktimeOut[DriverTask] = GPTM_WTimer0Read();
                }
            }
            else if(xxGetTaskID == PassengerTask)
            {
                SeatInfo[xxGetTaskID].pcCurrentSeat = "Passenger";
                if (ucPassengerSeatTemperature < 5 || ucPassengerSeatTemperature >= 40)
                {
                    GPIO_RedLedOn();
                    Diagonstics[usCounter].FailureTimeStamp = GPTM_WTimer0Read();
                    Diagonstics[usCounter].pcCurrentSeat = SeatInfo[PassengerTask].pcCurrentSeat;
                    Diagonstics[usCounter].xCurrentLevel = SeatInfo[PassengerTask].xCurrentLevel;
                    ullResourceLocktimeOut[PassengerTask] = GPTM_WTimer0Read();
                    xSemaphoreGive(xTempToDiagonsticsTaskSync);
                }
                else
                {
                    SeatInfo[PassengerTask].usCurrentTemp = ucPassengerSeatTemperature;
                    ullResourceLocktimeOut[PassengerTask] = GPTM_WTimer0Read();
                }
            }
            else
            {

            }

        }
        xSemaphoreGive(xSeatTemperatureBinarySem);
    }
}


/* Task to adjust heating intensity based on temperature difference */
void vHeatingElementTask(void *pvParameters)
{
    TaskID xxGetTaskID;
    EventBits_t xBitsToWaitFor = (mainDISABLED_INTENSITY_BIT | mainLOW_INTENSITY_BIT | mainMEDIUM_INTENSITY_BIT | mainHIGH_INTENSITY_BIT);
    EventBits_t xEventGroupValue;
    for (;;)
    {
        /* Block to wait for event bits to become set within the event group. */
        xEventGroupValue = xEventGroupWaitBits(xHeatingEvent,  /* The event group to read. */
                                               xBitsToWaitFor, /* Bits to test. */
                                               pdTRUE,         /* Clear bits on exit if the unblock condition is met. */
                                               pdFALSE,        /* Don't wait for all bits. */
                                               portMAX_DELAY); /* Don't time out. */
        xxGetTaskID = xCurrentTaskID;
        if(xxGetTaskID == DriverTask)
        {
            if ((xEventGroupValue & mainDISABLED_INTENSITY_BIT) != 0)
            {
                SeatInfo[xxGetTaskID].pcHeatIntensity = "DISABLED";
                GPIO_GreenLedOff();
                GPIO_BlueLedOff();
                GPIO_RedLedOff();
            }
            else if ((xEventGroupValue & mainLOW_INTENSITY_BIT) != 0)
            {
                SeatInfo[xxGetTaskID].pcHeatIntensity = "LOW";
                GPIO_GreenLedOn();
                GPIO_BlueLedOff();
                GPIO_RedLedOff();
            }
            else if ((xEventGroupValue & mainMEDIUM_INTENSITY_BIT) != 0)
            {
                SeatInfo[xxGetTaskID].pcHeatIntensity = "MEDIUM";
                GPIO_GreenLedOff();
                GPIO_BlueLedOn();
                GPIO_RedLedOff();
            }

            else if ((xEventGroupValue & mainHIGH_INTENSITY_BIT) != 0)
            {
                SeatInfo[xxGetTaskID].pcHeatIntensity = "HIGH";
                GPIO_GreenLedOn();
                GPIO_BlueLedOn();
                GPIO_RedLedOff();
            }
        }
        else if(xxGetTaskID == PassengerTask)
        {
            if ((xEventGroupValue & mainDISABLED_INTENSITY_BIT) != 0)
            {
                SeatInfo[xxGetTaskID].pcHeatIntensity = "DISABLED";
                GPIO_ExternalGreenLedOff();
                GPIO_ExternalBlueLedOff();
                GPIO_ExternalRedLedOff();
            }
            else if ((xEventGroupValue & mainLOW_INTENSITY_BIT) != 0)
            {
                SeatInfo[xxGetTaskID].pcHeatIntensity = "LOW";
                GPIO_ExternalGreenLedOn();
                GPIO_ExternalBlueLedOff();
                GPIO_ExternalRedLedOff();
            }
            else if ((xEventGroupValue & mainMEDIUM_INTENSITY_BIT) != 0)
            {
                SeatInfo[xxGetTaskID].pcHeatIntensity = "MEDIUM";
                GPIO_ExternalGreenLedOff();
                GPIO_ExternalBlueLedOn();
                GPIO_ExternalRedLedOff();
            }

            else if ((xEventGroupValue & mainHIGH_INTENSITY_BIT) != 0)
            {
                SeatInfo[xxGetTaskID].pcHeatIntensity = "HIGH";
                GPIO_ExternalGreenLedOn();
                GPIO_ExternalBlueLedOn();
                GPIO_ExternalRedLedOff();
            }
        }
        else
        {

        }
    }
}

/* Task to control heating elements based on desired temperature */
void vControlTask(void *pvParameters)
{
    TaskID xxGetTaskID;
    TickType_t xPreviousWakeTime = xTaskGetTickCount();
    TickType_t xPeriodicity = pdMS_TO_TICKS(50);
    uint16 usDesired_Temp;
    sint16 sTemp_Difference;
    for (;;)
    {
        vTaskDelayUntil(&xPreviousWakeTime, xPeriodicity);
        xxGetTaskID = xCurrentTaskID;
        usDesired_Temp = 20 + (SeatInfo[xxGetTaskID].xCurrentLevel * 5);
        sTemp_Difference = usDesired_Temp - SeatInfo[xxGetTaskID].usCurrentTemp;

        if (SeatInfo[xxGetTaskID].usCurrentTemp >= usDesired_Temp || SeatInfo[xxGetTaskID].xCurrentLevel == OFF)
        {
            xEventGroupSetBits(xHeatingEvent, mainDISABLED_INTENSITY_BIT);
        }
        else
        {
            if (sTemp_Difference >= 10)
            {
                xEventGroupSetBits(xHeatingEvent, mainHIGH_INTENSITY_BIT);
            }
            else if (sTemp_Difference >= 5 && sTemp_Difference < 10)
            {
                xEventGroupSetBits(xHeatingEvent, mainMEDIUM_INTENSITY_BIT);
            }
            else if (sTemp_Difference >= 1 && sTemp_Difference < 5)
            {
                xEventGroupSetBits(xHeatingEvent, mainLOW_INTENSITY_BIT);
            }
        }
    }
}

void vDisplaytask(void *pvParameters)
{
    TaskID xGetTaskID;
    TickType_t xPreviousWakeTime = xTaskGetTickCount();
    TickType_t xPeriodicity = pdMS_TO_TICKS(80);
    for (;;)
    {
        vTaskDelayUntil(&xPreviousWakeTime, xPeriodicity);
        xGetTaskID = xCurrentTaskID;
        ullResourceLocktimeIn[2] = GPTM_WTimer0Read();
        if (xSemaphoreTake(xUARTMutex, portMAX_DELAY) == pdTRUE)
        {
            UART0_SendString("--------------------------------------------------\r\n");
            UART0_SendString("\r\nSeat:\t");
            UART0_SendString(SeatInfo[xGetTaskID].pcCurrentSeat);
            UART0_SendString("\r\nCurrent Temperature:\t");
            UART0_SendInteger(SeatInfo[xGetTaskID].usCurrentTemp);
            UART0_SendString("\r\nHeating level:\t");
            UART0_SendInteger(SeatInfo[xGetTaskID].xCurrentLevel);
            UART0_SendString("\r\nHeating Intensity:\t");
            UART0_SendString(SeatInfo[xGetTaskID].pcHeatIntensity);
            UART0_SendString("\r\n");

            ullResourceLocktimeOut[2] = GPTM_WTimer0Read();
            xSemaphoreGive(xUARTMutex);
        }
        xSemaphoreGive(xDisplayToTempTaskSync);
    }
}

void vRunTimeMeasurementsTask(void *pvParameters)
{

    TickType_t xPreviousWakeTime = xTaskGetTickCount();
    TickType_t xPeriodicity = pdMS_TO_TICKS(450);
    for (;;)
    {
        uint8 ucCounter, ucCPU_Load;
        uint32 ullTotalTasksTime = 0;
        vTaskDelayUntil(&xPreviousWakeTime, xPeriodicity);

        for(ucCounter = 1; ucCounter < 9; ucCounter++)
        {
            ullTotalTasksTime += ullTasksTotalTime[ucCounter];
        }
        ucCPU_Load = (ullTotalTasksTime * 100) /  GPTM_WTimer0Read();

        ullResourceLocktimeIn[3] = GPTM_WTimer0Read();
        if(xSemaphoreTake(xUARTMutex,portMAX_DELAY) == pdTRUE)
        {
            taskENTER_CRITICAL();
            UART0_SendString("------------------------------------------------------------\r\n");
            UART0_SendString("LevelSettingTempTask execution time:\t");
            UART0_SendInteger(ullTasksExecutionTime[1] / 10);
            UART0_SendString(" msec \r\n");

            UART0_SendString("HeatingElementTask execution time:\t");
            UART0_SendInteger(ullTasksExecutionTime[2] / 10);
            UART0_SendString(" msec \r\n");

            UART0_SendString("DriverTempReadingTask execution time:\t");
            UART0_SendInteger(ullTasksExecutionTime[3] / 10);
            UART0_SendString(" msec\r\n");
            UART0_SendString("Resource Lock Time:\t");
            UART0_SendInteger((ullResourceLocktimeOut[0] - ullResourceLocktimeIn[0]) / 10);
            UART0_SendString(" msec\r\n");

            UART0_SendString("PassengerTempReadingTask execution time:\t");
            UART0_SendInteger(ullTasksExecutionTime[4] / 10);
            UART0_SendString(" msec\r\n");
            UART0_SendString("Resource Lock Time:\t");
            UART0_SendInteger((ullResourceLocktimeOut[1] - ullResourceLocktimeIn[1]) / 10);
            UART0_SendString(" msec\r\n");

            UART0_SendString("ControlTask execution time:\t");
            UART0_SendInteger(ullTasksExecutionTime[5] / 10);
            UART0_SendString(" msec \r\n");

            UART0_SendString("Displaytask execution time:\t");
            UART0_SendInteger(ullTasksExecutionTime[6] / 10);
            UART0_SendString(" msec\r\n");
            UART0_SendString("Resource Lock Time:\t");
            UART0_SendInteger((ullResourceLocktimeOut[2] - ullResourceLocktimeIn[2]) / 10);
            UART0_SendString(" msec\r\n");

            UART0_SendString("RunTimeMeasurementsTask execution time:\t");
            UART0_SendInteger(ullTasksExecutionTime[7] / 10);
            UART0_SendString(" msec\r\n");
            UART0_SendString("Resource Lock Time:\t");
            UART0_SendInteger((ullResourceLocktimeOut[3] - ullResourceLocktimeIn[3]) / 10);
            UART0_SendString(" msec\r\n");

            UART0_SendString("DiagnosticsTask execution time:\t");
            UART0_SendInteger(ullTasksExecutionTime[8] / 10);
            UART0_SendString(" msec\r\n");
            UART0_SendString("Resource Lock Time:\t");
            UART0_SendInteger((ullResourceLocktimeOut[4] - ullResourceLocktimeIn[4]) / 10);
            UART0_SendString(" msec\r\n");

            UART0_SendString("CPU Load is ");
            UART0_SendInteger(ucCPU_Load);
            UART0_SendString("% \r\n");
            UART0_SendString("------------------------------------------------------------\r\n");

            ullResourceLocktimeOut[3] = GPTM_WTimer0Read();
            xSemaphoreGive(xUARTMutex);
            taskEXIT_CRITICAL();

        }
    }

}

void vDiagonsticsTask(void *pvParameters)
{
    for (;;)
    {
        ullResourceLocktimeIn[4] = GPTM_WTimer0Read();
        if (xSemaphoreTake(xTempToDiagonsticsTaskSync, portMAX_DELAY))
        {
            if (usCounter == BUFFER_SIZE - 1)
            {
                usCounter = 0;
            }
            else
            {

                if(xSemaphoreTake(xUARTMutex,portMAX_DELAY) == pdTRUE)
                {
                    UART0_SendString("------------------------------------------------------------\r\n");
                    UART0_SendString("\r\nFailure Time Stamp(ms):\t");
                    UART0_SendInteger(Diagonstics[usCounter].FailureTimeStamp);
                    UART0_SendString("\r\nSeat:\t");
                    UART0_SendString(Diagonstics[usCounter].pcCurrentSeat);
                    UART0_SendString("\r\nHeating Level:\t");
                    UART0_SendInteger(Diagonstics[usCounter].xCurrentLevel);
                    UART0_SendString("\r\n");
                    xSemaphoreGive(xUARTMutex);
                }
                usCounter++;
            }
            ullResourceLocktimeOut[4] = GPTM_WTimer0Read();
        }
    }
}

void GPIOPortF_Handler(void)
{
    BaseType_t pxHigherPriorityTaskWoken = pdFALSE;
    if(GPIO_PORTF_RIS_REG & (1<<0))           /* PF0 handler code Driver - Seat SW2 */
    {
        xEventGroupSetBitsFromISR(xButtonEvent, mainDRIVER_INTERRUPT_BIT,&pxHigherPriorityTaskWoken);
        GPIO_PORTF_ICR_REG   |= (1<<0);       /* Clear Trigger flag for PF0 (Interrupt Flag) */
    }
    else if(GPIO_PORTF_RIS_REG & (1<<4))      /* PF0 handler code Passenger - Seat SW1 */
    {
        xEventGroupSetBitsFromISR(xButtonEvent, mainPASSENGER_INTERRUPT_BIT,&pxHigherPriorityTaskWoken);
        GPIO_PORTF_ICR_REG   |= (1<<4);       /* Clear Trigger flag for PF4 (Interrupt Flag) */
    }
}

void ADC0_Sequence0Handler(void)
{
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    xSemaphoreTakeFromISR(xSeatTemperatureBinarySem, &xHigherPriorityTaskWoken);

    ucDriverSeatTemperature = ADC_Read() * 45 / 4095;
    ucPassengerSeatTemperature = ADC_Read() * 45 / 4095;

    xSemaphoreGiveFromISR(xSeatTemperatureBinarySem, &xHigherPriorityTaskWoken);
    ADC0_ADCISC_REG |= (1<<0);
    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}

/*-----------------------------------------------------------*/
