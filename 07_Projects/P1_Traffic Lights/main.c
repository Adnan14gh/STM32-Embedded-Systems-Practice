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
 typedef enum { GREEN, YELLOW, RED } LightState;

 void setLights(GPIO_PinState red, GPIO_PinState yellow, GPIO_PinState green)
{
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_6, red);
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_7, yellow);
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, green);
}
 int main(void)
 {
    HAL_Init();              // 1. start HAL
    SystemClock_Config();    // 2. run CPU at 48 MHz

    //Step 1: Enable Clock for Port GPIO A
    __HAL_RCC_GPIOA_CLK_ENABLE();     
    
    //Step 2: Configure pin
    //Struct
    GPIO_InitTypeDef gpio = {0};    

    gpio.Pin = GPIO_PIN_6 | GPIO_PIN_7 | GPIO_PIN_8;            
    gpio.Mode = GPIO_MODE_OUTPUT_PP;  
    gpio.Pull = GPIO_NOPULL;          
    gpio.Speed = GPIO_SPEED_FREQ_LOW; 

    //Call HAL_GPIO_Init
    HAL_GPIO_Init(GPIOA, &gpio);

    LightState state = GREEN;
    uint32_t stateStart = HAL_GetTick();
    setLights(GPIO_PIN_RESET, GPIO_PIN_RESET, GPIO_PIN_SET);
       

    while (1)                // 3. forever loop
    {
      uint32_t now = HAL_GetTick();

      switch(state)
      {
        case GREEN:
          if(now - stateStart >= 5000)
          {
            state = YELLOW;
            stateStart = now;
            setLights(GPIO_PIN_RESET, GPIO_PIN_SET, GPIO_PIN_RESET);
          }
          break;

        case YELLOW:
          if(now -stateStart >= 2000)
          {
            state = RED;
            stateStart = now;
            setLights(GPIO_PIN_SET, GPIO_PIN_RESET, GPIO_PIN_RESET);
          }
          break;

        case RED:
          if(now - stateStart >= 5000)
          {
            state = GREEN;
            stateStart = now;
            setLights(GPIO_PIN_RESET, GPIO_PIN_RESET, GPIO_PIN_SET);
          }
          break;
        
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
 