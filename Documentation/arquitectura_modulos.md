# Arquitectura de Modulos

## Archivos del proyecto

```
Core/
├── Inc/
│   ├── main.h          → defines globales (LED_PIN, LED_GPIO_PORT)
│   ├── common_def.h    → tipos compartidos (Flag_Typedef, RxTypedef)
│   ├── adc_mod.h
│   ├── bmp280.h
│   ├── uart_mod.h
│   ├── protocol.h
│   └── led_handler.h
└── Src/
    ├── main.c              → FSM sistema + main loop
    ├── adc_mod.c           → ADC1 + TIM3 + DMA + promediado
    ├── bmp280.c            → I2C1 + sensor barometrico
    ├── uart_mod.c          → TX/RX UART + parser comandos
    ├── protocol.c          → armar trama de salida
    ├── led_handler.c       → parpadeo LED
    ├── stm32f1xx_it.c      → ISRs (SysTick, DMA1, USART1)
    └── stm32f1xx_hal_msp.c → configuracion baja de perifericos
```

---

## Conexion entre modulos

```
  [PA0] ──┐
  
           ├──► adc_mod ──► avg_ch0, avg_ch1 ──► main.c ──► protocol ──► uart_mod ──► [PA9 TX]
  [PA1] ──┘    (cada 200ms)   adc_data_ready
                                                     ▲
  [PB6/PB7] ──► bmp280 ──────────────────── altitude_cm
                (I2C1)

  [PA10 RX] ──► uart_mod ──► cmd_flag + cmd ──► main.c ──► cambia modo / envía dato

  main.c ──► led_handler ──► [PC13 LED]

  SysTick (1kHz) ──► tick_led ──► led_handler
  TIM3 (20Hz)    ──► ADC1    ──► DMA1 ──► adc_dma_buf ──► adc_mod (ISR)
```

---

## Modulos

### adc_mod.c
| | |
|---|---|
| **Entrada** | TIM3 dispara ADC cada 50ms (hardware, sin CPU) |
| **Salida** | `avg_ch0`, `avg_ch1` (promedio de 4 muestras), `adc_data_ready = TRUE` cada 200ms |
| **Como** | DMA circular de 8 elementos → ISR `HAL_ADC_ConvCpltCallback` promedia y setea flag |

### bmp280.c
| | |
|---|---|
| **Entrada** | `BMP280_StartMeasurement()` → escribe por I2C para disparar conversion |
| **Salida** | `altitude_cm` (int16, centimetros) via `BMP280_ReadData()` |
| **Como** | Forced mode: trigger → espera ~40ms → lee 6 bytes → compensacion Bosch → formula barometrica |

### uart_mod.c
| | |
|---|---|
| **Entrada RX** | Bytes desde PA10, trama `$ modo CR LF` |
| **Salida RX** | `cmd` ('C','D','P') + `cmd_flag = TRUE` |
| **Entrada TX** | `UART_LoadTxFrame(buf, 9)` desde main |
| **Salida TX** | 9 bytes por PA9 via `HAL_UART_Transmit_IT` |
| **Como** | Parser FSM de 4 estados para RX. TX no bloqueante con flag `tx_ready` |

### protocol.c
| | |
|---|---|
| **Entrada** | `ch0`, `ch1` (uint16), `alt_cm` (int16) |
| **Salida** | Buffer de 9 bytes: `24 CH0H CH0L CH1H CH1L ALTH ALTL 0D 0A` |
| **Como** | Empaquetado big-endian, sin logica adicional |

### led_handler.c
| | |
|---|---|
| **Entrada** | `LED_SetPattern(LED_CONTINUOUS o LED_DEMAND)` |
| **Salida** | PC13 toggle (activo bajo) |
| **Como** | `tick_led` decrementado en SysTick. `LED_Update()` en main loop alterna ON/OFF |
| **Tiempos** | CONTINUOUS: 100ms ON / 300ms OFF — DEMAND: 500ms ON / 400ms OFF |

### main.c
| | |
|---|---|
| **Entrada** | `adc_data_ready`, `cmd_flag + cmd` |
| **Salida** | Llama a `BMP280_StartMeasurement/ReadData`, `Protocol_BuildTxFrame`, `UART_LoadTxFrame`, `LED_SetPattern` |
| **FSM** | INIT → CONTINUOUS ↔ DEMAND |
| **Logica** | Si CONTINUOUS y `adc_data_ready`: arma y envia trama. Si DEMAND y cmd='P': envia trama |

### stm32f1xx_it.c
| | |
|---|---|
| `SysTick_Handler` | Llama `HAL_IncTick()` + decrementa `tick_led` |
| `DMA1_Channel1_IRQHandler` | Delega a `HAL_DMA_IRQHandler` → dispara `HAL_ADC_ConvCpltCallback` |
| `USART1_IRQHandler` | Delega a `HAL_UART_IRQHandler` → dispara callbacks TX/RX |

### stm32f1xx_hal_msp.c
Configura GPIO y relojes para cada periferico cuando HAL los inicializa:

| Periferico | Pines | Config |
|---|---|---|
| ADC1 | PA0, PA1 | Analog input |
| DMA1 Ch1 | — | Circular, halfword, periph→mem |
| TIM3 | — | Solo clock (TRGO interno) |
| I2C1 | PB6 SCL, PB7 SDA | AF Open-Drain |
| USART1 | PA9 TX, PA10 RX | AF Push-Pull / Input |

---

## Flujo en el main loop (cada 200ms)

```
1. LED_Update()           → parpadeo segun modo
2. cmd_flag?              → cambiar modo FSM / marcar envio
3. adc_data_ready?        → leer BMP280 + disparar siguiente medicion
4.   si CONTINUOUS        → Protocol_BuildTxFrame → UART_LoadTxFrame
5. send_on_demand?        → Protocol_BuildTxFrame → UART_LoadTxFrame
6. UART_TxProcess()       → envia si hay datos y TX libre
```

---

## Pines usados

| Pin | Funcion |
|---|---|
| PA0 | ADC CH0 - señal analogica 1 |
| PA1 | ADC CH1 - señal analogica 2 |
| PA9 | USART1 TX |
| PA10 | USART1 RX |
| PB6 | I2C1 SCL (pull-up 4.7k a 3.3V) |
| PB7 | I2C1 SDA (pull-up 4.7k a 3.3V) |
| PC13 | LED (activo bajo - LED integrado Bluepill) |
