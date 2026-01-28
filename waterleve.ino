/*
  Código de ejemplo para leer un sensor de nivel de agua CWT-WLS con salida de voltaje (0-5V).

  Este código lee el valor de un pin analógico, lo convierte a voltaje y luego calcula
  el nivel de agua utilizando la fórmula de conversión especificada en la documentación.
*/

// --- CONFIGURACIÓN ---
// Pin analógico donde está conectado el sensor (ej. A0)
const int sensorPin = A0;

// Voltaje de referencia del Arduino (normalmente 5V o 3.3V)
const float voltajeReferencia = 5.0;

// Rango del sensor (en metros)
const float nivelMin = 0.0;
const float nivelMax = 10.0; // Cambiar a la altura máxima de tu sensor

// Rango de voltaje de salida del sensor
const float voltajeMin = 0.0;
const float voltajeMax = 5.0; // Cambiar a 10.0 si usas un sensor de 0-10V y un divisor de tensión

// --- FIN DE LA CONFIGURACIÓN ---

void setup() {
  // Iniciar la comunicación serial para mostrar los resultados
  Serial.begin(9600);
  Serial.println("Iniciando lectura del sensor de nivel de agua...");
}

void loop() {
  // 1. Leer el valor crudo del pin analógico (0-1023)
  int valorSensor = analogRead(sensorPin);

  // 2. Convertir el valor a voltaje
  // La lectura es de 10 bits (0-1023), la mapeamos al voltaje de referencia
  float voltajeSalida = (valorSensor * voltajeReferencia) / 1023.0;

  // 3. Calcular el nivel de agua
  // Usamos la fórmula: valor_medido = ((NIVEL_max - NIVEL_min) / (V_max - V_min)) * valor_salida
  float nivelAgua = ((nivelMax - nivelMin) / (voltajeMax - voltajeMin)) * voltajeSalida;

  // 4. Mostrar los resultados en el monitor serie
  Serial.print("Lectura Analógica: ");
  Serial.print(valorSensor);
  Serial.print("\t | Voltaje: ");
  Serial.print(voltajeSalida, 2); // Mostrar con 2 decimales
  Serial.print(" V");
  Serial.print("\t | Nivel de Agua: ");
  Serial.print(nivelAgua, 2); // Mostrar con 2 decimales
  Serial.println(" m");

  // Esperar un poco antes de la siguiente lectura
  delay(1000);
}
