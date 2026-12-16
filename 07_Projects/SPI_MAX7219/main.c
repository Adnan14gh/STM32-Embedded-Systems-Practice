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

////////////////// MAX7219 DRIVER ////////////////////
#define MAX_REG_DECODE 0x09
#define MAX_REG_INTENSITY 0x0A
#define MAX_REG_SCANLIMIT 0x0B
#define MAX_REG_SHUTDOWN 0x0C
#define MAX_REG_TEST 0x0F
 
void max7219_write(uint8_t reg, uint8_t data) // the ONLY function that uses SPI
{
 uint8_t frame[2] = { reg, data };
 CS_LOW();
 HAL_SPI_Transmit(&hspi1, frame, 2, 100);
 CS_HIGH();
}

void max7219_setLine(uint8_t line, uint8_t dots) // line 1-8, dots = 8 bits
{
 if (line < 1 || line > 8) return; // check input
 max7219_write(line, dots);
}
 
void max7219_clear(void)
{
 for (uint8_t line = 1; line <= 8; line++)
 max7219_setLine(line, 0x00);
}
 
void max7219_setBrightness(uint8_t level) // 0-15
{
 if (level > 15) level = 15;
 max7219_write(MAX_REG_INTENSITY, level);
}

void max7219_drawImage(const uint8_t img[8]) // 8 bytes = full picture
{
 for (uint8_t i = 0; i < 8; i++)
 max7219_setLine(i + 1, img[i]);
}

void max7219_init(void)
{
 max7219_write(MAX_REG_TEST, 0x00); // test mode OFF
 max7219_write(MAX_REG_DECODE, 0x00); // raw dots
 max7219_write(MAX_REG_SCANLIMIT, 0x07); // all 8 lines
 max7219_setBrightness(3);
 max7219_clear();
 max7219_write(MAX_REG_SHUTDOWN, 0x01); // wake up
}

const uint8_t SMILEY[8] = { 0x3C, 0x42, 0xA5, 0x81, 0xA5, 0x99, 0x42, 0x3C };
const uint8_t HEART[8] = { 0x00, 0x66, 0xFF, 0xFF, 0xFF, 0x7E, 0x3C, 0x18 };

int main(void)
{
 HAL_Init();
 SystemClock_Config();
 UART2_Init();
 SPI1_Init();
 setvbuf(stdout, NULL, _IONBF, 0);
 
 max7219_init();
 printf("\r\n=== MAX7219 Driver ===\r\n");
 
 uint32_t lastSwap = 0;
 uint8_t showHeart = 0;
 
 while (1)
 {
  if (HAL_GetTick() - lastSwap >= 1000) // swap picture every 1 s
  {
    lastSwap = HAL_GetTick();
    showHeart = !showHeart;
    if (showHeart) max7219_drawImage(HEART);
    else max7219_drawImage(SMILEY);
    printf("%s\r\n", showHeart ? "Heart" : "Smiley");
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