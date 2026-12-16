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
void EXTI0_1_IRQHandler(void)  //pins 0 and 1 share this
{
  HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_0); // HAL clears flag, calls callback
}

void HAL_GPIO_EXTI_Falling_Callback(uint16_t GPIO_Pin) //runs on press
{
  if (GPIO_Pin == GPIO_PIN_0)
  {
    HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_6); //Red LED ON/OFF
  }
}

int main(void)
 {
    HAL_Init();              // 1. start HAL
    SystemClock_Config();    // 2. run CPU at 48 MHz
 
    __HAL_RCC_GPIOA_CLK_ENABLE(); 

    GPIO_InitTypeDef gpio = {0};

    gpio.Pin = GPIO_PIN_5 | GPIO_PIN_6; // Onboard LED + Red LED       
    gpio.Mode = GPIO_MODE_OUTPUT_PP; 
    gpio.Pull = GPIO_NOPULL;          
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOA, &gpio);      // function call
    
    gpio.Pin = GPIO_PIN_0;      
    gpio.Mode = GPIO_MODE_IT_FALLING; //interrupt on falling edge
    gpio.Pull = GPIO_PULLUP;          
    HAL_GPIO_Init(GPIOA, &gpio);  

    HAL_NVIC_SetPriority(EXTI0_1_IRQn, 1, 0);  //priority 1

    HAL_NVIC_EnableIRQ(EXTI0_1_IRQn);  //switch it ON   
        
    while (1)                // 3. forever loop
    {
      HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_5);  //Onboard LED on and off
      HAL_Delay(1000);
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
 