
/* ================= PART A : Includes & Declarations ================= */

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stm32c0xx_hal.h>

void SystemClock_Config(void);
void Error_Handler(void);
void UART2_Init(void);
void ADC1_Init(void);
void PWM_Init(void);
void PWM_Start(void);

void osSystickHandler(void)
{
}

/* ================= PART B : Handles ================= */

UART_HandleTypeDef huart2;
ADC_HandleTypeDef hadc1;
TIM_HandleTypeDef htim3;


/* ================= PART C : UART INITIALIZATION ================= */

void UART2_Init(void)
{
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_USART2_CLK_ENABLE();

    GPIO_InitTypeDef gpio = {0};

    gpio.Pin = GPIO_PIN_2 | GPIO_PIN_3;
    gpio.Mode = GPIO_MODE_AF_PP;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    gpio.Alternate = GPIO_AF1_USART2;

    HAL_GPIO_Init(GPIOA, &gpio);

    huart2.Instance = USART2;
    huart2.Init.BaudRate = 115200;
    huart2.Init.WordLength = UART_WORDLENGTH_8B;
    huart2.Init.StopBits = UART_STOPBITS_1;
    huart2.Init.Parity = UART_PARITY_NONE;
    huart2.Init.Mode = UART_MODE_TX_RX;
    huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart2.Init.OverSampling = UART_OVERSAMPLING_16;

    if (HAL_UART_Init(&huart2) != HAL_OK)
    {
        Error_Handler();
    }
}


/* ================= PART D : PRINTF REDIRECTION ================= */

int _write(int file, char *ptr, int len)
{
    HAL_UART_Transmit(&huart2, (uint8_t *)ptr, len, 100);
    return len;
}


/* ================= PART E : ADC INITIALIZATION ================= */

void ADC1_Init(void)
{
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_ADC_CLK_ENABLE();

    GPIO_InitTypeDef gpio = {0};

    gpio.Pin = GPIO_PIN_1;
    gpio.Mode = GPIO_MODE_ANALOG;
    gpio.Pull = GPIO_NOPULL;

    HAL_GPIO_Init(GPIOA, &gpio);

    hadc1.Instance = ADC1;
    hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV2;
    hadc1.Init.Resolution = ADC_RESOLUTION_12B;
    hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
    hadc1.Init.ScanConvMode = ADC_SCAN_DISABLE;
    hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
    hadc1.Init.LowPowerAutoWait = DISABLE;
    hadc1.Init.ContinuousConvMode = DISABLE;
    hadc1.Init.NbrOfConversion = 1;
    hadc1.Init.DiscontinuousConvMode = DISABLE;
    hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
    hadc1.Init.ExternalTrigConvEdge =
        ADC_EXTERNALTRIGCONVEDGE_NONE;
    hadc1.Init.DMAContinuousRequests = DISABLE;
    hadc1.Init.Overrun = ADC_OVR_DATA_OVERWRITTEN;
    hadc1.Init.SamplingTimeCommon1 = ADC_SAMPLETIME_39CYCLES_5;
    hadc1.Init.OversamplingMode = DISABLE;
    hadc1.Init.TriggerFrequencyMode = ADC_TRIGGER_FREQ_HIGH;

    if (HAL_ADC_Init(&hadc1) != HAL_OK)
    {
        Error_Handler();
    }

    ADC_ChannelConfTypeDef ch = {0};

    ch.Channel = ADC_CHANNEL_1;
    ch.Rank = ADC_REGULAR_RANK_1;
    ch.SamplingTime = ADC_SAMPLINGTIME_COMMON_1;

    if (HAL_ADC_ConfigChannel(&hadc1, &ch) != HAL_OK)
    {
        Error_Handler();
    }
}


/* ================= PART F : ADC READING ================= */

uint32_t readADC(void)
{
    HAL_ADC_Start(&hadc1);

    if (HAL_ADC_PollForConversion(&hadc1, 10) != HAL_OK)
    {
        HAL_ADC_Stop(&hadc1);
        return 0;
    }

    uint32_t raw = HAL_ADC_GetValue(&hadc1);

    HAL_ADC_Stop(&hadc1);

    return raw;
}


/* ================= PART G : PWM INITIALIZATION ================= */

void PWM_Init(void)
{
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_TIM3_CLK_ENABLE();

    GPIO_InitTypeDef gpio = {0};

    gpio.Pin = GPIO_PIN_6;
    gpio.Mode = GPIO_MODE_AF_PP;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    gpio.Alternate = GPIO_AF1_TIM3;

    HAL_GPIO_Init(GPIOA, &gpio);

    htim3.Instance = TIM3;

    htim3.Init.Prescaler = 48 - 1;
    htim3.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim3.Init.Period = 1000 - 1;
    htim3.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    htim3.Init.AutoReloadPreload =
        TIM_AUTORELOAD_PRELOAD_DISABLE;

    if (HAL_TIM_PWM_Init(&htim3) != HAL_OK)
    {
        Error_Handler();
    }

    TIM_OC_InitTypeDef oc = {0};

    oc.OCMode = TIM_OCMODE_PWM1;
    oc.Pulse = 0;   // Initially LED OFF
    oc.OCPolarity = TIM_OCPOLARITY_HIGH;
    oc.OCFastMode = TIM_OCFAST_DISABLE;

    if (HAL_TIM_PWM_ConfigChannel(&htim3, &oc,
                                  TIM_CHANNEL_1) != HAL_OK)
    {
        Error_Handler();
    }
}


/* ================= PART H : PWM START ================= */

void PWM_Start(void)
{
    if (HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1) != HAL_OK)
    {
        Error_Handler();
    }
}


/* ================= PART I : MAIN FUNCTION ================= */

int main(void)
{
    HAL_Init();

    SystemClock_Config();

    UART2_Init();

    ADC1_Init();

    PWM_Init();

    PWM_Start();

    setvbuf(stdout, NULL, _IONBF, 0);

    uint32_t lastPrint = 0;

    while (1)
    {
        if (HAL_GetTick() - lastPrint >= 200)
        {
            lastPrint = HAL_GetTick();

            // 1. Read ADC value
            uint32_t raw = readADC();

            // 2. Convert ADC into voltage
            uint32_t mv = (raw * 3300U) / 4095U;

            // 3. Calculate potentiometer percentage
            uint32_t percent = (raw * 100U) / 4095U;

            // 4. Convert ADC into PWM duty value
            uint32_t duty = (raw * 1000U) / 4095U;

            // 5. Update PWM brightness
            __HAL_TIM_SET_COMPARE(&htim3,
                                  TIM_CHANNEL_1,
                                  duty);

            // 6. Print values through UART
            printf("Raw: %4lu | Voltage: %4lu mV | "
                   "Knob: %3lu%% | PWM: %3lu%%\r\n",
                   (unsigned long)raw,
                   (unsigned long)mv,
                   (unsigned long)percent,
                   (unsigned long)percent);
        }
    }
}


/* ================= PART J : SYSTEM CLOCK ================= */

void SystemClock_Config(void)
{
    RCC_OscInitTypeDef osc = {0};
    RCC_ClkInitTypeDef clk = {0};

    osc.OscillatorType = RCC_OSCILLATORTYPE_HSI;
    osc.HSIState = RCC_HSI_ON;
    osc.HSIDiv = RCC_HSI_DIV1;
    osc.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;

    if (HAL_RCC_OscConfig(&osc) != HAL_OK)
        Error_Handler();

    clk.ClockType = RCC_CLOCKTYPE_HCLK |
                    RCC_CLOCKTYPE_SYSCLK |
                    RCC_CLOCKTYPE_PCLK1;

    clk.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
    clk.SYSCLKDivider = RCC_SYSCLK_DIV1;
    clk.AHBCLKDivider = RCC_HCLK_DIV1;
    clk.APB1CLKDivider = RCC_APB1_DIV1;

    if (HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_1) != HAL_OK)
        Error_Handler();
}


/* ================= PART K : ERROR HANDLER ================= */

void Error_Handler(void)
{
    __disable_irq();

    while (1)
    {
    }
}
