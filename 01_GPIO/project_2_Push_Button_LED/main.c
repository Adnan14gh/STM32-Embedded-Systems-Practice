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
 
 /* ================= PART B : YOUR CODE (changes every experiment) ===== */
 int main(void)
 {
    HAL_Init();              // 1. start HAL
    SystemClock_Config();    // 2. run CPU at 48 MHz

    //Step 1: Enable Clock for Port GPIO A
    __HAL_RCC_GPIOA_CLK_ENABLE();     
    
    //Step 2: Configure pin
    //Struct LED
    GPIO_InitTypeDef gpio = {0};     
    gpio.Pin = GPIO_PIN_5;            //which pin
    gpio.Mode = GPIO_MODE_OUTPUT_PP;  //Led is output; mode is set to output (pp: push pull)
    gpio.Pull = GPIO_NOPULL;          //No Pull resistor required
    gpio.Speed = GPIO_SPEED_FREQ_LOW; //Low speed is enough for LED

    //Call HAL_GPIO_Init
    HAL_GPIO_Init(GPIOA, &gpio);

    //Struct Button    
    gpio.Pin = GPIO_PIN_0;            //which pin
    gpio.Mode = GPIO_MODE_INPUT;  //Button is Input; 
    gpio.Pull = GPIO_PULLUP;          //Pull Up resistor required

    //Call HAL_GPIO_Init
    HAL_GPIO_Init(GPIOA, &gpio);

    while (1)                // 3. forever loop
    {
      if (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0) == 0)
      {
        HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_SET); //LED ON
      }
      else{
        HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_RESET); //LED OFF
      }  
    }
 }
 
 
 /* ================= PART C : system code (don't change) ============== */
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
 