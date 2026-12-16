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

 TIM_HandleTypeDef htim3; //TIM3 Handle

 int main(void)
 {
    HAL_Init();              // 1. start HAL
    SystemClock_Config();    // 2. run CPU at 48 MHz

    __HAL_RCC_GPIOA_CLK_ENABLE();   
    __HAL_RCC_TIM3_CLK_ENABLE();  
    
    GPIO_InitTypeDef gpio = {0};    

    gpio.Pin = GPIO_PIN_6;     
    gpio.Mode = GPIO_MODE_AF_PP;  
    gpio.Pull = GPIO_NOPULL;          
    gpio.Speed = GPIO_SPEED_FREQ_LOW; 
    gpio.Alternate = GPIO_AF1_TIM3; //PA6 = TIM3 CH1
    HAL_GPIO_Init(GPIOA, &gpio); 

    htim3.Instance = TIM3;
    htim3.Init.Prescaler = 48 - 1; //1 count = 1 ms
    htim3.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim3.Init.Period = 1000 - 1;  //1000 counts = 1 sec
    htim3.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    htim3.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;

    if (HAL_TIM_PWM_Init(&htim3) != HAL_OK)
    {
      Error_Handler();
    }

    TIM_OC_InitTypeDef oc = {0};
    oc.OCMode = TIM_OCMODE_PWM1;  // HIGH While counter < pulse
    oc.Pulse = 250;  //25% duty
    oc.OCPolarity = TIM_OCPOLARITY_HIGH;
    oc.OCFastMode = TIM_OCFAST_DISABLE;

    if (HAL_TIM_PWM_ConfigChannel(&htim3, &oc, TIM_CHANNEL_1) != HAL_OK)
    {
      Error_Handler();
    }

    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);  //Start PWM

    int duty = 0;
    int step = 10;
    uint32_t lastStep = 0;     

    while (1)                // 3. forever loop
    {
      if(HAL_GetTick() - lastStep >=20)  //every 20ms
      {
        lastStep = HAL_GetTick();
        duty += step;
        if (duty >= 1000)
        {
          step = -10;  // Top -> Go Down
        }

        if (duty <= 0)
        {
          step = 10;   //bottom -> Go up
        }
        __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, duty);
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
 