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
 SPI_HandleTypeDef hspi1;
 
 void UART2_Init(void)
 {
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_USART2_CLK_ENABLE();
  
  GPIO_InitTypeDef gpio = {0};
  gpio.Pin       = GPIO_PIN_2 | GPIO_PIN_3;
  gpio.Mode      = GPIO_MODE_AF_PP;
  gpio.Pull      = GPIO_NOPULL;
  gpio.Speed     = GPIO_SPEED_FREQ_LOW;
  gpio.Alternate = GPIO_AF1_USART2;
  HAL_GPIO_Init(GPIOA, &gpio);
  
  huart2.Instance          = USART2;
  huart2.Init.BaudRate     = 115200;
  huart2.Init.WordLength   = UART_WORDLENGTH_8B;
  huart2.Init.Parity       = UART_PARITY_NONE;
  huart2.Init.StopBits     = UART_STOPBITS_1;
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

#define CS_LOW() HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET);
#define CS_HIGH() HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET);

void SPI1_Init(void)
{
 __HAL_RCC_GPIOA_CLK_ENABLE();
 __HAL_RCC_GPIOB_CLK_ENABLE();
 __HAL_RCC_SPI1_CLK_ENABLE();
 
 GPIO_InitTypeDef gpio = {0};
 gpio.Pin       = GPIO_PIN_3 | GPIO_PIN_5;    // SCK, MOSI
 gpio.Mode      = GPIO_MODE_AF_PP;
 gpio.Pull      = GPIO_NOPULL;
 gpio.Speed     = GPIO_SPEED_FREQ_HIGH; //Fast Signals
 gpio.Alternate = GPIO_AF0_SPI1;
 HAL_GPIO_Init(GPIOB, &gpio);
 
 //Chip Select , Idle = not selected
 CS_HIGH();
 GPIO_InitTypeDef cs = {0};
 gpio.Pin   = GPIO_PIN_4; 
 gpio.Mode  = GPIO_MODE_OUTPUT_PP;
 gpio.Pull  = GPIO_NOPULL;
 gpio.Speed = GPIO_SPEED_FREQ_LOW; 
 HAL_GPIO_Init(GPIOA, &cs);

 hspi1.Instance = SPI1;
 hspi1.Init.Mode              = SPI_MODE_MASTER; // STM32 is the boss
 hspi1.Init.Direction         = SPI_DIRECTION_2LINES;
 hspi1.Init.DataSize          = SPI_DATASIZE_8BIT; // 1 byte at a time
 hspi1.Init.CLKPolarity       = SPI_POLARITY_LOW; // Mode 0
 hspi1.Init.CLKPhase          = SPI_PHASE_1EDGE; // Mode 0
 hspi1.Init.NSS               = SPI_NSS_SOFT; // we drive CS ourselves
 hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_16; // 48 MHz / 16 = 3 MHz
 hspi1.Init.FirstBit          = SPI_FIRSTBIT_MSB;
 hspi1.Init.TIMode            = SPI_TIMODE_DISABLE;
 hspi1.Init.CRCCalculation    = SPI_CRCCALCULATION_DISABLE;
 hspi1.Init.CRCPolynomial     = 7;
 hspi1.Init.CRCLength         = SPI_CRC_LENGTH_DATASIZE;
 hspi1.Init.NSSPMode          = SPI_NSS_PULSE_DISABLE;

 if (HAL_SPI_Init(&hspi1) != HAL_OK)
 {
  Error_Handler();
 }
}

 int main(void)
 {
  HAL_Init(); // 1. start HAL
  SystemClock_Config(); // 2. run CPU at 48 MHz
  UART2_Init();
  SPI1_Init();
 
  setvbuf(stdout, NULL, _IONBF, 0);
 
 uint8_t frame[2];
 
 frame[0] = 0x0F; frame[1] = 0x00; // display test OFF
 CS_LOW(); HAL_SPI_Transmit(&hspi1, frame, 2, 100); CS_HIGH();

 frame[0] = 0x09; frame[1] = 0x00; // Nodecode (Raw Dots)
 CS_LOW(); HAL_SPI_Transmit(&hspi1, frame, 2, 100); CS_HIGH();
 
 frame[0] = 0x0B; frame[1] = 0x07; //use all 8 lines
 CS_LOW(); HAL_SPI_Transmit(&hspi1, frame, 2, 100); CS_HIGH();

 frame[0] = 0x0A; frame[1] = 0x03; //brightness 3 of 15
 CS_LOW(); HAL_SPI_Transmit(&hspi1, frame, 2, 100); CS_HIGH();

 frame[0] = 0x0C; frame[1] = 0x01; // Wake up (normal mode)
 CS_LOW(); HAL_SPI_Transmit(&hspi1, frame, 2, 100); CS_HIGH();
 
 frame[0] = 0x01; frame[1] = 0xFF; // line 1 -> all ON
 CS_LOW(); HAL_SPI_Transmit(&hspi1, frame, 2, 100); CS_HIGH();
 
 frame[0] = 0x08; frame[1] = 0x81; // line 8 -> two ends ON
 CS_LOW(); HAL_SPI_Transmit(&hspi1, frame, 2, 100); CS_HIGH();
 
 printf("7 Frames Send \r\n");

  while (1) // 3. forever loop
  {
    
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