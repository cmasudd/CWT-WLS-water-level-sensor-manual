# CWT-WLS Water Level Sensor Arduino Project

Este proyecto contiene la documentación y el código para leer los datos de un sensor de nivel de agua CWT-WLS utilizando una placa Arduino.

## Hardware Necesario

*   Placa Arduino (cualquier modelo)
*   Sensor de nivel de agua CWT-WLS
*   Fuente de alimentación para el sensor
*   Módulo conversor RS485 a TTL si se utiliza la comunicación Modbus.

## Cableado

La conexión del sensor depende del tipo de salida que se esté utilizando.

### Para salida RS485

*   **Rojo**: V+ (Alimentación)
*   **Negro**: GND (Tierra)
*   **Azul**: A+ (RS485)
*   **Blanco**: B- (RS485)

Conecte los pines A+ y B- a un módulo conversor de RS485 a TTL, y luego conecte los pines del conversor a los pines seriales (RX, TX) de su Arduino.

## Cálculo de la Salida Analógica

El sensor puede proporcionar una salida en corriente (4-20mA) o en voltaje (0-5V/0-10V). El cálculo para obtener el nivel de agua es el siguiente:

### Salida de Corriente (4-20mA)

```
valor_medido = ((NIVEL_max - NIVEL_min) / (MA_max - MA_min)) * (valor_salida - 4)
```

**Ejemplo:**
Para un rango de 0 a 10 metros y una salida de 12mA:
`valor_medido = ((10 - 0) / (20 - 4)) * (12 - 4) = 5 metros`

### Salida de Voltaje (0-5V / 0-10V)

```
valor_medido = ((NIVEL_max - NIVEL_min) / (V_max - V_min)) * valor_salida
```

**Ejemplo:**
Para un rango de 0 a 10 metros, con una salida de 0-10V y un valor medido de 5V:
`valor_medido = ((10 - 0) / (10 - 0)) * 5 = 5 metros`

## Código Arduino

El archivo `waterleve.ino` está actualmente vacío. Se debe implementar el código para leer el sensor.

*   **Para salida analógica (voltaje):** Se puede usar una entrada analógica del Arduino (`analogRead()`) y luego aplicar la fórmula de conversión de voltaje.
*   **Para salida RS485:** Se necesita una librería para comunicación Modbus (como `ModbusMaster.h`) para solicitar los datos al sensor a través del puerto serie.

## Autor

*   **Alejandro Rebolledo**
*   **Correo:** arebolledo@udd.cl

## Licencia

Este proyecto se distribuye bajo la licencia Creative Commons Attribution-NonCommercial 4.0 International. Para ver una copia de esta licencia, visite [https://creativecommons.org/licenses/by-nc/4.0/](https://creativecommons.org/licenses/by-nc/4.0/).

## Descargo de Responsabilidad

El código y la documentación de este repositorio se proporcionan "tal cual", sin garantía de ningún tipo, expresa o implícita, incluidas, entre otras, las garantías de comerciabilidad, idoneidad para un propósito particular y no infracción. En ningún caso los autores o titulares de los derechos de autor serán responsables de ninguna reclamación, daño u otra responsabilidad, ya sea en una acción de contrato, agravio o de otro tipo, que surja de, fuera de o en conexión con el software o el uso u otras operaciones en el software. Usted utiliza el código y la información bajo su propio riesgo.
