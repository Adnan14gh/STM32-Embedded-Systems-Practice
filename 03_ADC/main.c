/* ================= PART A : includes & declarations ================= */
 #include <stdio.h>
 #include <stdint.h>
 #include <string.h>
 #include <stm32c0xx_hal.h>     // HAL for the STM32C0 family

 void SystemClock_Config(void);
 void Error_Handler(void);
 
 void osSystickHandler(void)    // 1 ms hook - keep it empty 
 { 

 } 
 
 /* ================= PART B : CODE ================= */
 
UART_HandleTypeDef huart2;    //UART2 Handle
ADC_HandleTypeDef hadc1;      //ADC Handle

void UART2_Init(void)
{
  __HAL_RCC_GPIOA_CLK_ENABLE();  //Clock for PA2 (Tx) and PA3 (Rx)
  __HAL_RCC_USART2_CLK_ENABLE(); //Clock for USART2

  GPIO_InitTypeDef gpio = {0}; 

  gpio.Pin       = GPIO_PIN_2 | GPIO_PIN_3; // Tx and Rx       
  gpio.Mode      = GPIO_MODE_AF_PP;        // Uart pin - Alternate Function
  gpio.Pull      = GPIO_NOPULL;          
  gpio.Speed     = GPIO_SPEED_FREQ_LOW; 
  gpio.Alternate = GPIO_AF1_USART2;        //which peripheral

  HAL_GPIO_Init(GPIOA, &gpio);      // function call

  huart2.Instance          = USART2;
  huart2.Init.BaudRate     = 115200;
  huart2.Init.WordLength   = UART_WORDLENGTH_8B; //8
  huart2.Init.Parity       = UART_PARITY_NONE;       //N
  huart2.Init.StopBits     = UART_STOPBITS_1;      //1
  huart2.Init.Mode         = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl    = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
}
 
int _write(int file, char *ptr, int len)
{
  HAL_UART_Transmit(&huart2, (uint8_t *)ptr, len, 100);
  return len;
}

void ADC1_Init(void)
{
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_ADC_CLK_ENABLE();

  GPIO_InitTypeDef gpio = {0}; 
  gpio.Pin       = GPIO_PIN_1;       
  gpio.Mode      = GPIO_MODE_ANALOG;        
  gpio.Pull      = GPIO_NOPULL;          
  HAL_GPIO_Init(GPIOA, &gpio); 

  hadc1.Instance                   = ADC1;
  hadc1.Init.ClockPrescaler        = ADC_CLOCK_SYNC_PCLK_DIV2;
  hadc1.Init.Resolution            = ADC_RESOLUTION_12B;      //0 to 4095
  hadc1.Init.DataAlign             = ADC_DATAALIGN_RIGHT;
  hadc1.Init.ScanConvMode          = ADC_SCAN_DISABLE;       //one channel
  hadc1.Init.EOCSelection          = ADC_EOC_SINGLE_CONV;
  hadc1.Init.LowPowerAutoWait      = DISABLE;
  hadc1.Init.ContinuousConvMode    = DISABLE;               //one reading per start
  hadc1.Init.NbrOfConversion       = 1;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConv      = ADC_SOFTWARE_START;   //we start it in code
  hadc1.Init.ExternalTrigConvEdge  = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc1.Init.DMAContinuousRequests = DISABLE;
  hadc1.Init.Overrun               = ADC_OVR_DATA_OVERWRITTEN;
  hadc1.Init.SamplingTimeCommon1   = ADC_SAMPLETIME_39CYCLES_5;
  hadc1.Init.OversamplingMode      = DISABLE;
  hadc1.Init.TriggerFrequencyMode  = ADC_TRIGGER_FREQ_HIGH;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }  

  ADC_ChannelConfTypeDef ch = {0};
  ch.Channel = ADC_CHANNEL_1;   //PA1
  ch.Rank    = ADC_REGULAR_RANK_1;
  ch.SamplingTime = ADC_SAMPLINGTIME_COMMON_1;
  if (HAL_ADC_ConfigChannel(&hadc1, &ch) != HAL_OK)
  {
    Error_Handler();
  }

}

uint32_t readADC(void)
{
  HAL_ADC_Start(&hadc1);                  //start ADC
  HAL_ADC_PollForConversion(&hadc1, 10);  // Wait for max 10ms
  uint32_t raw = HAL_ADC_GetValue(&hadc1); // Read
  HAL_ADC_Stop(&hadc1);                    // Stop
  return raw;
}


 int main(void)
 {
    HAL_Init();              // 1. start HAL
    SystemClock_Config();    // 2. run CPU at 48 MHz
    UART2_Init();
    ADC1_Init();
    setvbuf(stdout, NULL, _IONBF, 0);

    uint32_t lastPrint = 0;

    while (1)                // 3. forever loop
    {
      if (HAL_GetTick() - lastPrint >= 200)  // 5 readings per second
      {
        lastPrint = HAL_GetTick();

        uint32_t raw = readADC();
        uint16_t mv = raw * 3300 / 4095;  //to millivolts

        printf("Raw: %4lu   |   Voltage: %4lu mV\r\n", raw, mv);
      }
    }
 }
 
 
 /* ================= PART C : system code ============== */
 void SystemClock_Config(void)
 {
    RCC_OscInitTypeDef osc = {0};
    RCC_ClkInitTypeDef clk = {0};
 
    osc.OscillatorType = RCC_OSCILLATORTYPE_HSI;          // internal oscillator
    osc.HSIState = RCC_HSI_ON;
    osc.HSIDiv = RCC_HSI_DIV1;                            // no division -> 48 MHz
    osc.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
    if (HAL_RCC_OscConfig(&osc) != HAL_OK) Error_Handler();

    clk.ClockType      = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_PCLK1;
    clk.SYSCLKSource   = RCC_SYSCLKSOURCE_HSI;
    clk.SYSCLKDivider  = RCC_SYSCLK_DIV1;
    clk.AHBCLKDivider  = RCC_HCLK_DIV1;
    clk.APB1CLKDivider = RCC_APB1_DIV1;
    if (HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_1) != HAL_OK) Error_Handler();
 }
 
 void Error_Handler(void)
 {
    __disable_irq();     // stop interrupts
    while (1) { }        // something failed: stop here safely
 }
 