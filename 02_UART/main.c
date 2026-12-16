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

void UART2_Init(void)
{
  __HAL_RCC_GPIOA_CLK_ENABLE();  //Clock for PA2 (Tx) and PA3 (Rx)
  __HAL_RCC_USART2_CLK_ENABLE(); //Clock for USART2

  GPIO_InitTypeDef gpio = {0}; 

    gpio.Pin = GPIO_PIN_2 | GPIO_PIN_3; // Tx and Rx       
    gpio.Mode = GPIO_MODE_AF_PP;        // Uart pin - Alternate Function
    gpio.Pull = GPIO_NOPULL;          
    gpio.Speed = GPIO_SPEED_FREQ_LOW; 
    gpio.Alternate = GPIO_AF1_USART2;  //which peripheral

    HAL_GPIO_Init(GPIOA, &gpio);      // function call

    huart2.Instance = USART2;
    huart2.Init.BaudRate = 115200;
    huart2.Init.WordLength = UART_WORDLENGTH_8B; //8
    huart2.Init.Parity = UART_PARITY_NONE;       //N
    huart2.Init.StopBits = UART_STOPBITS_1;      //1
    huart2.Init.Mode = UART_MODE_TX_RX;
    huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart2.Init.OverSampling = UART_OVERSAMPLING_16;
    if (HAL_UART_Init(&huart2) != HAL_OK)
    {
      Error_Handler();
    }

}

 int main(void)
 {
    HAL_Init();              // 1. start HAL
    SystemClock_Config();    // 2. run CPU at 48 MHz
 
    UART2_Init();
    char msg[] = "Hello World! \r\n";
    uint32_t lastSend = 0;
        
    while (1)                // 3. forever loop
    {
      if (HAL_GetTick() - lastSend >= 1000)  //every 1 sec
      {
        HAL_UART_Transmit(&huart2, (uint8_t *)msg, strlen(msg), 100);
        lastSend = HAL_GetTick();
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
 