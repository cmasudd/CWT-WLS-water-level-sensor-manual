# CWT-WLS Water Level Sensor - ESP32 Modbus Project

Este proyecto contiene la documentación y un código de ejemplo para leer un sensor de nivel de agua CWT-WLS con salida RS485 (Modbus RTU) utilizando un microcontrolador ESP32.

## Hardware Necesario

*   **Placa de desarrollo ESP32.**
*   **Sensor de nivel de agua CWT-WLS** (con salida RS485).
*   **Módulo conversor de TTL a RS485** (ej. MAX485).
*   Fuente de alimentación para el sensor y el ESP32.
*   Cables para las conexiones.

## Librerías Requeridas

Este código utiliza la librería `ModbusMaster` para la comunicación. Puedes instalarla desde el **Gestor de Librerías** del IDE de Arduino:
1.  Ve a `Herramientas` > `Manejar Librerías...`
2.  Busca `ModbusMaster` (de `4-20ma`).
3.  Haz clic en `Instalar`.

También se usa `SoftwareSerial` para crear un puerto serie por software, aunque en el ESP32 podrías adaptarlo para usar uno de los puertos HardwareSerial si lo prefieres.

## Cableado (ESP32 con conversor RS485)

La comunicación se establece entre el ESP32 y el sensor a través del conversor RS485.

1.  **Conexión Sensor a Conversor RS485:**
    *   **Azul (A+)** del sensor -> Pin **A** del conversor.
    *   **Blanco (B-)** del sensor -> Pin **B** del conversor.

2.  **Conexión Conversor RS485 a ESP32:**
    *   `RO` (Receiver Output) -> `GPIO 27` (RX del ESP32).
    *   `DI` (Driver Input) -> `GPIO 26` (TX del ESP32).
    *   `DE` (Driver Enable) y `RE` (Receiver Enable) -> `GPIO 14`. (Estos dos pines del conversor se puentean y se controlan con un solo pin del ESP32).
    *   `VCC` -> `3.3V` o `5V` (según tu módulo).
    *   `GND` -> `GND`.

3.  **Alimentación del Sensor:**
    *   **Rojo (V+)** -> Fuente de alimentación positiva.
    *   **Negro (GND)** -> Tierra (común con el ESP32).

```
+-----------+        +-----------------+        +---------------+
|   SENSOR  |        |     CONVERSOR   |        |     ESP32     |
| (CWT-WLS) |        |      RS485      |        |               |
|           |        |                 |        |               |
|    A+ o R+ <------> B/A               |        |               |
|    B- o R- <------> A/B               |        |               |
|           |        |                 |        |               |
|           |        |      RO <--------------> GPIO 27 (RX2) |
|           |        |      DI <--------------> GPIO 26 (TX2) |
|           |        |   DE & RE (puenteados) -> GPIO 14     |
|           |        |                 |        |               |
+-----------+        +-----------------+        +---------------+
```

## Explicación del Código (`waterleve.ino`)

El código proporcionado está diseñado para ser robusto y no bloqueante.

1.  **Configuración de Pines y Modbus:**
    *   Se definen los pines del ESP32 para la comunicación RS485 (`TX`, `RX` y el pin de control `DE/RE`).
    *   Se inicializa un puerto `SoftwareSerial` para comunicarse con el módulo RS485.
    *   Se configura el objeto `ModbusMaster` con la ID del esclavo (por defecto `1`).

2.  **Callbacks de Transmisión:**
    *   Las funciones `preTransmission` y `postTransmission` se encargan de conmutar el módulo RS485 entre modo de transmisión y recepción, activando y desactivando el pin `DE/RE`.

3.  **Lectura de Configuración:**
    *   Al iniciar, el código intenta leer los registros de configuración del sensor:
        *   `0x0003`: Para saber cuántos lugares decimales tiene el valor medido.
        *   `0x000B`: Para determinar el orden de los bytes (`endianness`) del valor flotante.
    *   Si no puede leer la configuración, lo reintenta periódicamente sin bloquear el resto del programa.

4.  **Lectura de Medidas:**
    *   Una vez cargada la configuración, el código lee el valor del nivel del agua cada segundo.
    *   Intenta leer el valor de dos formas:
        *   Como un entero de 16 bits (`int16`) desde el registro `0x0004` y lo escala usando los decimales leídos previamente.
        *   Como un número de punto flotante de 32 bits (`float32`) desde los registros `0x0016` y `0x0017`.
    *   El código incluye una función para decodificar correctamente el valor flotante, respetando el `endianness` del sensor.

5.  **Diagnósticos y Errores:**
    *   El programa imprime toda la información relevante en el Monitor Serie (a 115200 baudios), incluyendo los valores leídos, el estado de la conexión, y mensajes de error detallados en caso de fallo, lo que facilita enormemente la depuración.

## Cómo Usar

1.  **Conecta el hardware** como se describe en la sección de cableado.
2.  **Instala la librería `ModbusMaster`** en tu IDE de Arduino.
3.  **Abre el archivo `waterleve.ino`**.
4.  **Verifica los pines** (`RS485_TX_PIN`, `RS485_RX_PIN`, `RS485_DE_RE_PIN`) y ajústalos si usaste otros GPIOs en tu ESP32.
5.  **Sube el código** a tu placa ESP32.
6.  **Abre el Monitor Serie** y configúralo a **115200 baudios** para ver las lecturas del sensor y los mensajes de estado.

## Autor

*   **Alejandro Rebolledo**
*   **Correo:** arebolledo@udd.cl


## Licenciamiento propuesto — en revisión

El esquema descrito en
[`LICENCIAMIENTO_PROPUESTO.md`](LICENCIAMIENTO_PROPUESTO.md) es una **propuesta
en revisión**. Todavía no constituye una política institucional aprobada ni una
concesión definitiva de licencia. Debe ser validado por las unidades jurídica
y de transferencia tecnológica de la Universidad del Desarrollo antes de su
adopción.

El archivo [`LICENSE`](LICENSE) existente (CC BY-NC 4.0) no se modifica y sigue
vigente mientras la revisión no concluya.

Mientras esa revisión no termine, no debe asumirse que los logos, marcas,
código, documentación o datos de este repositorio pueden reutilizarse bajo las
licencias propuestas.

**Aviso de uso:** los diseños, prototipos, software y firmware de este proyecto
se proporcionan tal como están y sin garantía, conforme a la licencia
aplicable. Su publicación no constituye certificación de seguridad,
rendimiento ni idoneidad para un uso particular. Quien fabrique, modifique,
integre u opere estos materiales fuera de una actividad expresamente
supervisada por C+/UDD debe realizar su propia evaluación técnica, de
seguridad y regulatoria. Este aviso no agrega restricciones a los derechos
concedidos por la licencia abierta.
