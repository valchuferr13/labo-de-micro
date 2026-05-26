# Reglas generales
- Clk comun para todos - systick
- Tener colas para averager
- Modo continuo: Envío cada 200ms un mensaje con los datos adquiridos promediados y
la altitud.
- Modo a demanda: se espera que contra comando se envíe un mensaje con los últimos
datos adquiridos promediados y la altitud.


# No olvidar:
- El sistema comenzará por defecto en modo continuo
- Modulo welcome: Cuando el sistema se energice, se debe enviar un mensaje inicial: “GPIO Iniciado \n”

# Modulos generales

## 1er modulo ADC_channel1
Entrada:
- Se toma 1 dato de s1 cada 20Hz --> 50ms

Salida:
- En s=0 se envía al acumulator


## 2do modulo ADC_channel2
Entrada:
- Se toma 1 dato de s2 cada 20Hz --> 50ms

Salida:
- En s=25ms se envía al acumulator

## 3er modulo - acumulator
Entrada:
- Dato
- Channel

"""Salida""":
- 2 listas

## 4to modulo - averager
Entrada:
- listas del acumulator

Salida:
- promedio de los 4 datos por canal

## 5to modulo - BMP280
Entrada:
- Adquisidor de datos

Salida:
- Altitud compensada por la temperatura (cada 200ms)

## 6to modulo - led_handler
Entrada:
- Modo continuo: El led permanece encendido durante 100ms, apagado durante 300ms.
- Modo a demanda: El led permanece encendido durante 500ms, apagado durante 400ms.


## 7mo modulo - send_data
Salida:
- Datos adquiridos promediados
- Altitud


## 8vo modulo - FSM
Entrada:


# Modulos de comunicacion

## I2C

## TX UART
- configurada en 8,N,1. 
- Un encabezado: carácter “$” (24h) (1 byte).
- Canal 1 analógico (2 bytes).
- Canal 2 analógico (2 bytes).
- Altitud (2 bytes)
- Finalizador: caracteres 0D0Ah (2 bytes)

Saluda:
- Ejemplo: 24 01 FF 02 AE 45 EA 0D 0A


## RX UART
- configurada en 8,N,1. 
- Un encabezado: carácter “$” (1 byte).
Modo (1 byte).
- ‘C’: Modo continuo.
- ‘D’: Modo a demanda.
- ‘P’: Solicitud de dato.
- Finalizador: caracteres 0D0Ah (2 bytes)

Salida:
- Modo





