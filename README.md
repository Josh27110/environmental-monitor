# Monitor Ambiental

Sistema embebido con ESP32 que mide temperatura, humedad y nivel de gas, activa una alarma visual, detecta fallas del sensor y envía las lecturas a un servidor que las guarda y las muestra en un panel web.

```
DHT22 + sensor de gas → ESP32 ──HTTPS POST──> Servidor Node.js + SQLite → Panel web
                          └──> Página local (red WiFi)
```

## Especificaciones

### Hardware

| Componente | Conexión |
|---|---|
| Placa ESP32 con LED RGB integrado (`RGB_BUILTIN`, p. ej. ESP32-S3 DevKit) | — |
| Sensor de temperatura y humedad DHT22 | Datos → GPIO 12 |
| Sensor de gas con salida analógica | Salida → GPIO 4 |

> **Precaución:** el GPIO no tolera 5 V. Si el módulo de gas se alimenta con 5 V, verifica que su salida no supere 3.3 V (usa un divisor de voltaje si es necesario).

### Funcionamiento del firmware

| Tarea | Intervalo |
|---|---|
| Lectura de sensores | 2 s |
| Envío al servidor | 10 s |
| Actualización del LED | 500 ms |

- **Índice de gas:** el voltaje de 450 mV a 1750 mV se convierte a una escala de 0 a 100. Es un índice relativo, no ppm; ajusta esos valores según tu sensor.
- **Alarma de temperatura:** se activa a 27.0 °C o más y se desactiva a 26.0 °C o menos (histéresis de 1 °C).
- **Alarma de gas:** se activa con un índice de 80 o más.
- **Falla de sensor:** si el DHT22 no responde, `sensorOK` pasa a `false`. El servidor guarda la temperatura y la humedad como vacías, pero conserva el nivel de gas.
- **Modo demo:** con `useFakeData = true` se generan datos aleatorios sin sensores.

| LED | Significado |
|---|---|
| Verde fijo | Todo normal |
| Rojo parpadeante | Alarma activa |
| Amarillo fijo | Falla del sensor DHT22 (tiene prioridad sobre la alarma) |

### Página local del ESP32

| Ruta | Respuesta |
|---|---|
| `/` | Panel con gráficas en tiempo real |
| `/data` | Lectura actual en JSON |
| `/hello` | Texto de prueba |

### API del servidor

| Método y ruta | Descripción |
|---|---|
| `GET /` | Panel web |
| `GET /health` | Estado del servidor |
| `POST /api/readings` | Guarda una lectura (requiere el encabezado `x-api-key`) |
| `GET /api/readings/latest` | Última lectura |
| `GET /api/readings?limit=N` | Últimas lecturas (100 por defecto, máximo 1000) |

Cuerpo de `POST /api/readings`:

```json
{
  "temperature_c": 24.5,
  "humidity_pct": 60,
  "gas_level": 12,
  "sensor_ok": true,
  "alarm_active": false
}
```

Rangos válidos: temperatura de -40 a 80, humedad de 0 a 100 y gas entero de 0 a 100. Si `sensor_ok` es `false`, la temperatura y la humedad se ignoran.

### Base de datos (SQLite)

- `device`: nombre, hash SHA-256 de la clave API, ubicación y fecha de registro.
- `reading`: dispositivo, fecha y hora (UTC), temperatura, humedad, gas, estado del sensor y alarma.

### Estructura del proyecto

```
firmware/task8_sensor_fault/
  task8_sensor_fault.ino   Programa principal
  index.h                  Página local del ESP32
  secrets.h                Credenciales (no se sube a Git)
server/
  index.js                 API y servidor web
  db.js, schema.sql        Base de datos
  seed-device.js           Registra un dispositivo y genera su clave API
  check.js                 Muestra las últimas 10 lecturas
  public/index.html        Panel web
```

## Instalación

### Requisitos

- [Node.js](https://nodejs.org/) 22 o superior
- [Arduino IDE](https://www.arduino.cc/en/software) con el paquete de placas **esp32** de Espressif
- Librerías de Arduino: **DHT sensor library** y **Adafruit Unified Sensor** (de Adafruit)
- Una red WiFi de 2.4 GHz

### 1. Clonar el repositorio

```bash
git clone <URL-del-repositorio>
cd environmental-monitor
```

### 2. Servidor

```bash
cd server
npm install
node seed-device.js esp32-01 "Laboratorio"
npm start
```

`seed-device.js` muestra la clave API **una sola vez**; cópiala para el paso 3. Cada nombre de dispositivo debe ser único.

El panel queda disponible en `http://localhost:3000`.

| Variable de entorno | Valor por defecto |
|---|---|
| `PORT` | `3000` |
| `DB_PATH` | `server/data/monitor.db` |

El firmware envía los datos por **HTTPS** y el servidor solo ofrece HTTP. Para que el ESP32 pueda enviar lecturas, publica el servidor en un hosting con HTTPS o usa un túnel HTTPS hacia el puerto 3000. Si lo despliegas en un hosting, ejecuta `seed-device.js` allí (sobre la misma base de datos) y asegúrate de que el disco sea persistente.

### 3. Firmware

1. Crea el archivo `firmware/task8_sensor_fault/secrets.h`:

   ```cpp
   const char* ssid     = "NOMBRE_DE_TU_WIFI";
   const char* password = "CONTRASEÑA_DE_TU_WIFI";

   const char* SERVER_URL = "https://tu-servidor.example.com/api/readings";
   const char* API_KEY    = "CLAVE_GENERADA_EN_EL_PASO_2";
   ```

2. Abre `task8_sensor_fault.ino` en Arduino IDE.
3. Selecciona tu placa y puerto, y sube el programa.
4. Abre el Monitor Serie a **115200 baudios**. Verás la IP del ESP32 (ábrela en el navegador para ver la página local) y `POST -> 201` cuando el envío funcione.

### 4. Verificación

Desde la carpeta `server`:

```bash
node check.js
```

## Solución de problemas

| Síntoma | Causa probable |
|---|---|
| Solo aparecen puntos en el Monitor Serie | WiFi incorrecto o red de 5 GHz |
| `Sensor read failed` / LED amarillo | Revisa el cableado del DHT22 (GPIO 12) |
| `POST -> 401` | `API_KEY` incorrecta o dispositivo no registrado en esa base de datos |
| `POST -> 400` | Lectura fuera de rango |
| `POST` con código negativo | `SERVER_URL` inaccesible o sin HTTPS |
| Panel: "Sin datos recientes" | No ha llegado ninguna lectura en los últimos 30 s |

Las gráficas de ambos paneles cargan Chart.js desde internet.

## Notas de seguridad

- Nunca subas `secrets.h` a Git.
- El firmware cifra la conexión, pero **no verifica el certificado** del servidor (`setInsecure()`).
- Las rutas `GET` de la API son públicas: cualquiera con la URL puede ver las lecturas.
