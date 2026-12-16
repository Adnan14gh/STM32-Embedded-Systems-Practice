#include <stdio.h>
#include <string.h>
#include "stm32c0xx_hal.h"

void SystemClock_Config(void);
void Error_Handler(void);

/* ==========================================================================
 * PART 1 : BOARD SUPPORT (BSP) - the ONLY part that changes per board
 *========================================================================== */

/* ---- Pin names on NUCLEO-C031C6  ---- */
#define RUN_LED_PORT GPIOA
#define RUN_LED_PIN GPIO_PIN_5   /* D13: onboard green LED = running */
#define RELAY_PORT GPIOA
#define RELAY_PIN GPIO_PIN_7     /* D11: relay IN = machine power */
#define ALARM_LED_PORT GPIOA
#define ALARM_LED_PIN GPIO_PIN_9 /* D8 : red alarm LED */
#define RELAY_ON GPIO_PIN_SET    /* relay module is ACTIVE HIGH */
#define RELAY_OFF GPIO_PIN_RESET
#define ACK_BTN_PORT GPIOB
#define ACK_BTN_PIN GPIO_PIN_4   /* D5 : ACK button to GND */

UART_HandleTypeDef huart2;      /* PA2/PA3 -> Serial Monitor */
I2C_HandleTypeDef hi2c1;        /* PB8 = SCL, PB9 = SDA */

static void GPIO_Init(void)
{
 __HAL_RCC_GPIOA_CLK_ENABLE();
 __HAL_RCC_GPIOB_CLK_ENABLE();

 /* Safe levels FIRST: machine OFF, LEDs OFF. Then make them outputs. */
 HAL_GPIO_WritePin(RELAY_PORT, RELAY_PIN, RELAY_OFF);
 HAL_GPIO_WritePin(RUN_LED_PORT, RUN_LED_PIN, GPIO_PIN_RESET);
 HAL_GPIO_WritePin(ALARM_LED_PORT, ALARM_LED_PIN, GPIO_PIN_RESET);
 
 GPIO_InitTypeDef g = {0};
 g.Mode  = GPIO_MODE_OUTPUT_PP;
 g.Pull  = GPIO_NOPULL;
 g.Speed = GPIO_SPEED_FREQ_LOW;
 g.Pin   = RUN_LED_PIN | ALARM_LED_PIN | RELAY_PIN; /* all on port A */
 HAL_GPIO_Init(GPIOA, &g);
 
 g.Mode = GPIO_MODE_INPUT;
 g.Pull = GPIO_PULLUP; /* released = 1, pressed = 0 */
 g.Pin  = ACK_BTN_PIN;
 HAL_GPIO_Init(ACK_BTN_PORT, &g);
}

static void UART2_Init(void)
{
 __HAL_RCC_GPIOA_CLK_ENABLE();
 __HAL_RCC_USART2_CLK_ENABLE();
 
 GPIO_InitTypeDef g = {0};
 g.Pin       = GPIO_PIN_2 | GPIO_PIN_3;    /* PA2 = TX, PA3 = RX */
 g.Mode      = GPIO_MODE_AF_PP;
 g.Pull      = GPIO_NOPULL;
 g.Speed     = GPIO_SPEED_FREQ_LOW;
 g.Alternate = GPIO_AF1_USART2;            /* C031: USART2 = AF1 */
 HAL_GPIO_Init(GPIOA, &g);
 
 huart2.Instance            = USART2;
 huart2.Init.BaudRate       = 115200;
 huart2.Init.WordLength     = UART_WORDLENGTH_8B;
 huart2.Init.StopBits       = UART_STOPBITS_1;
 huart2.Init.Parity         = UART_PARITY_NONE;
 huart2.Init.Mode           = UART_MODE_TX_RX;
 huart2.Init.HwFlowCtl      = UART_HWCONTROL_NONE;
 huart2.Init.OverSampling   = UART_OVERSAMPLING_16;
 huart2.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
 huart2.Init.ClockPrescaler = UART_PRESCALER_DIV1;
 huart2.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
 if (HAL_UART_Init(&huart2) != HAL_OK)
    Error_Handler();
}

static void I2C1_Init(void)
{
 __HAL_RCC_GPIOB_CLK_ENABLE();
 __HAL_RCC_I2C1_CLK_ENABLE();
 
 GPIO_InitTypeDef g = {0};
 g.Pin       = GPIO_PIN_8 | GPIO_PIN_9; /* PB8 = SCL, PB9 = SDA */
 g.Mode      = GPIO_MODE_AF_OD; /* I2C is open-drain */
 g.Pull      = GPIO_PULLUP;
 g.Speed     = GPIO_SPEED_FREQ_LOW;
 g.Alternate = GPIO_AF6_I2C1; /* C031: I2C1 = AF6 */
 HAL_GPIO_Init(GPIOB, &g);
 
 hi2c1.Instance              = I2C1;
 hi2c1.Init.Timing           = 0xB0420F13; /* 100 kHz at 48 MHz */
 hi2c1.Init.OwnAddress1      = 0;
 hi2c1.Init.AddressingMode   = I2C_ADDRESSINGMODE_7BIT;
 hi2c1.Init.DualAddressMode  = I2C_DUALADDRESS_DISABLE;
 hi2c1.Init.OwnAddress2      = 0;
 hi2c1.Init.OwnAddress2Masks = I2C_OA2_NOMASK;
 hi2c1.Init.GeneralCallMode  = I2C_GENERALCALL_DISABLE;
 hi2c1.Init.NoStretchMode    = I2C_NOSTRETCH_DISABLE;
 if (HAL_I2C_Init(&hi2c1) != HAL_OK)
 Error_Handler();
}

/* Reset the I2C peripheral (used after a sensor wire problem) */
static void i2c_bus_reset(void)
{
 HAL_I2C_DeInit(&hi2c1);
 I2C1_Init();
}

/* printf() -> UART2 */
int _write(int file, char *ptr, int len)
{
 (void)file;
 HAL_UART_Transmit(&huart2, (uint8_t *)ptr, (uint16_t)len, 100);
 return len;
}

/* Read 'n' registers from an I2C device, starting at register 'reg'.
 * Step 1: send the register number (sets the device's register pointer).
 * Step 2: read the bytes. Works on every STM32 and in Wokwi. */
static HAL_StatusTypeDef i2c_read_regs(uint16_t dev, uint8_t reg, uint8_t *buf, uint16_t n)
{
 if (HAL_I2C_Master_Transmit(&hi2c1, dev, &reg, 1, 20) != HAL_OK)
    return HAL_ERROR;
 return HAL_I2C_Master_Receive(&hi2c1, dev, buf, n, 20);
}

/* ---- Accelerometer driver: MPU6050 (Wokwi) ----
 * On real hardware this block is replaced by the ADXL345 driver.
 * Both give the SAME two functions, so the application does not change. */
#define ACC_ADDR          (0x68 << 1)   /* MPU6050 I2C address (AD0 = GND) */
#define MPU_ACCEL_XOUT_H  0x3B          /* 6 bytes: X, Y, Z (high byte first) */
#define MPU_WHO_AM_I      0x75          /* always reads 0x68 */

static HAL_StatusTypeDef accel_init(void)
{
 uint8_t id = 0;
 if (i2c_read_regs(ACC_ADDR, MPU_WHO_AM_I, &id, 1) != HAL_OK)
    return HAL_ERROR;
 printf("Accelerometer: MPU6050, ID = 0x%02X\r\n", id);
 /* A real MPU6050 sleeps at power-up: you must write 0 to register 0x6B.
    Wokwi's MPU6050 starts awake, so the simulation skips this write. */
 return (id == 0x68) ? HAL_OK : HAL_ERROR;
}

/* Read X, Y, Z in milli-g (1000 mg = 1 g = gravity) */
static HAL_StatusTypeDef accel_read_mg(int32_t *x, int32_t *y, int32_t *z)
{
 uint8_t d[6];
 if (i2c_read_regs(ACC_ADDR, MPU_ACCEL_XOUT_H, d, 6) != HAL_OK)
    return HAL_ERROR;
 *x = (int16_t)((d[0] << 8) | d[1]) * 1000L / 16384; /* +-2 g range: */
 *y = (int16_t)((d[2] << 8) | d[3]) * 1000L / 16384; /* 16384 counts */
 *z = (int16_t)((d[4] << 8) | d[5]) * 1000L / 16384; /* = 1 g */
 return HAL_OK;
}

/* ==========================================================================
 * PART 2 : DRIVERS - same on every STM32 (they only use HAL)
 * ========================================================================== */

/* ---- LCD 16x2 with I2C backpack (PCF8574 chip) ----
 * PCF8574 bits: P0 = RS, P1 = RW, P2 = E, P3 = backlight, P4..P7 = D4..D7 */
#define LCD_ADDR (0x27 << 1) /* some modules use 0x3F */

static void lcd_write4(uint8_t data) /* data = D7..D4 + RS bit */
{
 uint8_t b;
 b = data | 0x0C; /* E = 1, backlight ON */
 HAL_I2C_Master_Transmit(&hi2c1, LCD_ADDR, &b, 1, 20);
 b = (data | 0x08) & (uint8_t)~0x04; /* E = 0 -> LCD reads it */
 HAL_I2C_Master_Transmit(&hi2c1, LCD_ADDR, &b, 1, 20);
}

static void lcd_send(uint8_t value, uint8_t rs) /* one byte = two halves */
{
 lcd_write4((value & 0xF0) | rs);
 lcd_write4((uint8_t)((value << 4) & 0xF0) | rs);
}

static void lcd_cmd(uint8_t cmd)
{
 lcd_send(cmd, 0);
 if (cmd <= 0x03)
    HAL_Delay(2);                  /* clear / home: 1.52 ms */
}

static void lcd_init(void)
{
 HAL_Delay(50);                    /* LCD power-up */
 lcd_write4(0x30); HAL_Delay(5);   /* datasheet reset steps */
 lcd_write4(0x30); HAL_Delay(1);
 lcd_write4(0x30); HAL_Delay(1);
 lcd_write4(0x20); HAL_Delay(1);  /* now 4-bit mode */
 lcd_cmd(0x28);                   /* 4-bit, 2 lines */
 lcd_cmd(0x0C);                   /* display ON, no cursor */
 lcd_cmd(0x06);                   /* cursor moves right */
 lcd_cmd(0x01);                   /* clear */
}

/* Write one full line (16 chars). Extra spaces erase old text. */
static void lcd_line(uint8_t row, const char *text)
{
 lcd_cmd(row == 0 ? 0x80 : 0xC0);
 for (int i = 0; i < 16; i++)
 {
  char ch = (*text != '\0') ? *text++ : ' ';
  lcd_send((uint8_t)ch, 1);
 }
}

/* ---- Button driver: returns 1 ONCE per press (30 ms debounce) ---- */
static int button_pressed(void)                 /* call every 10 ms */
{
 static uint8_t last = 1, stable = 1, count = 0;
 uint8_t now = (HAL_GPIO_ReadPin(ACK_BTN_PORT, ACK_BTN_PIN) == GPIO_PIN_SET) ? 1 : 0;

 if (now == last)
 {
  if (count < 3)
    count++;
 }
 else
 {
  last = now;
  count = 0;
 }

 if (count == 3 && now != stable)
 {
  stable = now;
  if (stable == 0)
    return 1;                                   /* new press */
 }
 return 0;
}

/* ---- Outputs ---- */
static void machine_power(int on) { HAL_GPIO_WritePin(RELAY_PORT, RELAY_PIN, on ? RELAY_ON : RELAY_OFF); }
static void run_led(int on) { HAL_GPIO_WritePin(RUN_LED_PORT, RUN_LED_PIN, on ? GPIO_PIN_SET : GPIO_PIN_RESET); }
static void alarm_led(int on) { HAL_GPIO_WritePin(ALARM_LED_PORT, ALARM_LED_PIN, on ? GPIO_PIN_SET : GPIO_PIN_RESET); }

/* ==========================================================================
 * PART 3 : APPLICATION - machine protection logic (state machine)
 *========================================================================== */

#define SAMPLE_MS   50U   /* read the sensor 20 times per second */
#define WARN_MG     300   /* vibration above this = WARNING */
#define TRIP_MG     600   /* vibration above this = danger */
#define HYST_MG     50    /* hysteresis: avoid flicker at the line */
#define TRIP_COUNT  8     /* trip filter (see trip_filter below) */

typedef enum { ST_RUN, ST_WARNING, ST_TRIPPED, ST_FAULT } State;
static const char *STATE_NAME[] = { "RUN", "WARNING", "TRIPPED", "FAULT" };

static State state = ST_FAULT;
static int32_t baseX, baseY, baseZ; /* "zero" reading at start */
static int32_t vib, peak;           /* vibration now / highest */
static int trip_filter;             /* counts danger samples */
static int readFails;               /* sensor errors in a row */

static void log_event(const char *text)
{
 uint32_t t = HAL_GetTick();
 printf("[%5lu.%03lu s] %s\r\n", t / 1000U, t % 1000U, text);
}

static void enter_state(State s)
{
 char text[48];
 snprintf(text, sizeof(text), "STATE: %s -> %s (vib %ld mg)",
          STATE_NAME[state], STATE_NAME[s], (long)vib);
 log_event(text);
 state = s;

 if (s == ST_RUN || s == ST_WARNING)
  machine_power(1);                       /* machine allowed to run */
 else
  machine_power(0);                       /* TRIPPED / FAULT -> stop */
}

/* Take 16 readings while the machine is quiet = the "zero" position. */
static HAL_StatusTypeDef calibrate(void)
{
 int32_t x, y, z, sx = 0, sy = 0, sz = 0;
 for (int i = 0; i < 16; i++)
 {
  if (accel_read_mg(&x, &y, &z) != HAL_OK)
    return HAL_ERROR;
 sx += x; sy += y; sz += z;
 HAL_Delay(10);
 }
 baseX = sx / 16; baseY = sy / 16; baseZ = sz / 16;
 printf("Calibrated zero: X=%ld Y=%ld Z=%ld mg\r\n", (long)baseX, (long)baseY, (long)baseZ);
 return HAL_OK;
}

static int32_t abs32(int32_t v) { return v < 0 ? -v : v; }

/* Every 50 ms: read sensor, compute vibration, decide the state */
static void task_sensor(void)
{
 int32_t x, y, z;

 if (state == ST_FAULT)                     /* try to recover 1x per s */
 {
  static int retry = 0;
  if (++retry < 20)
    return;
 retry = 0;
 i2c_bus_reset();
 if (accel_init() == HAL_OK && calibrate() == HAL_OK)
 {
  readFails = 0;
  log_event("Sensor is back - press ACK to restart");
  enter_state(ST_TRIPPED);                      /* still needs ACK */
 }
 return;
 }

 if (accel_read_mg(&x, &y, &z) != HAL_OK)
 {
  if (++readFails >= 3 && state != ST_FAULT)    /* 3 errors in a row */
  {
    log_event("ALARM: sensor not responding");
    enter_state(ST_FAULT);
  }
  return;
 }
 readFails = 0;

 /* Vibration index = how far we moved away from the calibrated zero */
 vib = abs32(x - baseX) + abs32(y - baseY) + abs32(z - baseZ);
 if (vib > peak)
  peak = vib;

 /* Trip filter: +2 for a danger sample, -1 for a safe one.
 One short knock does not trip; shaking that continues does. */
 if (vib >= TRIP_MG)
    trip_filter += 2;
 else if (trip_filter > 0)
    trip_filter -= 1;
 if (trip_filter > TRIP_COUNT)
    trip_filter = TRIP_COUNT;

 switch (state)
 {
  case ST_RUN:
  case ST_WARNING:
  if (trip_filter >= TRIP_COUNT)
  {
    log_event("ALARM: vibration too high - MACHINE STOPPED");
    enter_state(ST_TRIPPED);
  }
  else if (state == ST_RUN && vib >= WARN_MG)
    enter_state(ST_WARNING);
  else if (state == ST_WARNING && vib < WARN_MG - HYST_MG)
    enter_state(ST_RUN);
  break;

  case ST_TRIPPED:
  case ST_FAULT:
    break;              /* latched: wait for ACK */
 }
}

/* ACK button: restart only when it is SAFE */
static void task_button(void)
{
 if (!button_pressed())
  return;

 if (state != ST_TRIPPED)
 {
  log_event("ACK pressed - nothing to acknowledge");
  return;
 }
 if (vib >= WARN_MG)
 {
  log_event("ACK refused - vibration still high");
  return;
 }
 log_event("ACK accepted - machine restarted");
 peak = vib;
 trip_filter = 0;
 enter_state(ST_RUN);
}

/* Every 125 ms: LEDs blink depending on the state */
static void task_leds(void)
{
 static uint8_t blink = 0;
 blink++;

 switch (state)
 {
 case ST_RUN:     run_led(1);         alarm_led(0);                break;
 case ST_WARNING: run_led(1);         alarm_led((blink & 4) != 0); break; /* slow */
 case ST_TRIPPED: run_led(0);         alarm_led(blink & 1);        break; /* fast */
 case ST_FAULT:   run_led(blink & 1); alarm_led(1);                break;
 }
}

/* Every 250 ms: update the LCD */
static void task_display(void)
{
 static const char *LINE2[] = { "Status: RUNNING",
                                "Status: WARNING!",
                                "TRIP! Press ACK",
                                "SENSOR FAULT!" };
 char line[24];
 snprintf(line, sizeof(line), "Vib%5ld Pk%5ld", (long)vib, (long)peak);
 lcd_line(0, line);
 lcd_line(1, LINE2[state]);
}

/* Every 1000 ms: one CSV line for Excel / plotting */
static void task_log(void)
{
 printf("%lu,%ld,%ld,%s\r\n", HAL_GetTick(), (long)vib, (long)peak, STATE_NAME[state]);
}

/*==========================================================================
 * MAIN
 *========================================================================== */
int main(void)
{
 HAL_Init();
 SystemClock_Config();
 GPIO_Init();
 UART2_Init();
 I2C1_Init();
 setvbuf(stdout, NULL, _IONBF, 0);

 printf("\r\n=== INDUSTRIAL MACHINE MONITOR v1.0 ===\r\n");
 lcd_init();
 lcd_line(0, "Machine Monitor");
 lcd_line(1, "Calibrating...");

 if (accel_init() != HAL_OK || calibrate() != HAL_OK)
 {
    log_event("ALARM: sensor not found - machine stays OFF");
    state = ST_FAULT;
 }
 else
 {
    state = ST_RUN;
    machine_power(1);
    log_event("Machine started (state RUN)");
 }
 printf("time_ms,vib_mg,peak_mg,state\r\n"); /* CSV header */

 uint32_t tBtn = 0, tSensor = 0, tLed = 0, tLcd = 0, tLog = 0;
 while (1)
 {
    uint32_t now = HAL_GetTick();
    if (now - tBtn >= 10) { tBtn = now; task_button(); }
    if (now - tSensor >= SAMPLE_MS) { tSensor = now; task_sensor(); }
    if (now - tLed >= 125) { tLed = now; task_leds(); }
    if (now - tLcd >= 250) { tLcd = now; task_display(); }
    if (now - tLog >= 1000) { tLog = now; task_log(); }
 }
}

/*==========================================================================
 * CLOCK + ERROR HANDLER
 *========================================================================== */
void SystemClock_Config(void)
{
 RCC_OscInitTypeDef osc = {0};
 RCC_ClkInitTypeDef clk = {0};

 osc.OscillatorType      = RCC_OSCILLATORTYPE_HSI; /* internal 48 MHz */
 osc.HSIState            = RCC_HSI_ON;
 osc.HSIDiv              = RCC_HSI_DIV1;
 osc.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
 if (HAL_RCC_OscConfig(&osc) != HAL_OK)
    Error_Handler();

 clk.ClockType      = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_PCLK1;
 clk.SYSCLKSource   = RCC_SYSCLKSOURCE_HSI;
 clk.SYSCLKDivider  = RCC_SYSCLK_DIV1;
 clk.AHBCLKDivider  = RCC_HCLK_DIV1;
 clk.APB1CLKDivider = RCC_APB1_DIV1;
 if (HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_1) != HAL_OK)
    Error_Handler();
}

void Error_Handler(void)
{
 __disable_irq();
 while (1)
 {
 }
}