/* ================= PART A : includes & declarations ================= */
 #include <stdio.h>
 #include <stdint.h>
 #include <string.h>
 #include <stm32c0xx_hal.h>     // HAL for the STM32C0 family
 #define MPU_ADDR (0x68 << 1)

 void SystemClock_Config(void);
 void Error_Handler(void);
 
 void osSystickHandler(void)    // 1 ms hook - keep it empty 
 { 

 } 
 
 /* ================= PART B : CODE ================= */

 UART_HandleTypeDef huart2;  
 I2C_HandleTypeDef hi2c1;
 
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

int _write(int file, char *ptr, int len)
{
  HAL_UART_Transmit(&huart2, (uint8_t *)ptr, len, 100);
  return len;
}

void I2C1_Init(void)
{
  __HAL_RCC_GPIOB_CLK_ENABLE();  //PB8, PB9
  __HAL_RCC_I2C1_CLK_ENABLE();  // Clock for I2C1

  GPIO_InitTypeDef gpio = {0}; 

  gpio.Pin       = GPIO_PIN_8 | GPIO_PIN_9;  // SCL, SDA        
  gpio.Mode      = GPIO_MODE_AF_OD;         // Open-drain, given to I2C
  gpio.Pull      = GPIO_NOPULL;          
  gpio.Speed     = GPIO_SPEED_FREQ_LOW; 
  gpio.Alternate = GPIO_AF6_I2C1;  

  HAL_GPIO_Init(GPIOB, &gpio); 

  hi2c1.Instance              = I2C1;
  hi2c1.Init.Timing           = 0xB0420F13;  //100 KHz at 48 MHz
  hi2c1.Init.OwnAddress1      = 0;
  hi2c1.Init.AddressingMode   = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode  = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2      = 0;
  hi2c1.Init.OwnAddress2Masks = I2C_OA2_NOMASK;
  hi2c1.Init.GeneralCallMode  = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode    = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }  

}

 int main(void)
 {
  HAL_Init(); // 1. start HAL
  SystemClock_Config(); // 2. run CPU at 48 MHz
  UART2_Init();
  I2C1_Init();

  setvbuf(stdout, NULL, _IONBF, 0);
 
  uint8_t id = 0;
  HAL_I2C_Mem_Read(&hi2c1, MPU_ADDR, 0x75, I2C_MEMADD_SIZE_8BIT, &id, 1, 100);
  printf("\r\nWHO_AM_I = 0x%02X\r\n", id);
 
  uint8_t wake = 0;
  HAL_I2C_Mem_Write(&hi2c1, MPU_ADDR, 0x6B, I2C_MEMADD_SIZE_8BIT, &wake, 1, 100);
  
  uint8_t data[6];
  uint32_t lastRead = 0;
  
  while (1) // 3. forever loop
  {
    if (HAL_GetTick() - lastRead >= 500)
    {
      lastRead = HAL_GetTick();
      HAL_I2C_Mem_Read(&hi2c1, MPU_ADDR, 0x3B, I2C_MEMADD_SIZE_8BIT, data, 6, 100);
      uint16_t ax = (data[0]<<8 | data[1]); // high Byte + Low Byte
      uint16_t ay = (data[2]<<8 | data[3]);
      uint16_t az = (data[4]<<8 | data[5]);
      printf("X : %5ld mg Y : %5ld mg Z : %5ld mg \r\n",
      (long)ax* 1000 / 16384,
      (long)ay* 1000 / 16384,
      (long)az* 1000 / 16384);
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