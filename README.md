# Implementación de Socket TCP Seguro

Una implementación robusta desde cero del protocolo TCP en C++ con algoritmos de control de congestión, manejo de mensajes concurrentes y transmisión confiable de datos, construida sobre UDP. Incluye una aplicación de ejemplo que demuestra el uso de la implementación.

## Tabla de Contenidos

- [Características](#características)
- [Arquitectura](#arquitectura)
- [Requisitos](#requisitos)
- [Compilación](#compilación)
- [Uso](#uso)
- [Detalles Técnicos](#detalles-técnicos)
- [Estructura del Proyecto](#estructura-del-proyecto)
- [Highlights de Implementación](#highlights-de-implementación)
- [Testing](#testing)
- [Limitaciones Conocidas y Mejoras Futuras](#limitaciones-conocidas-y-mejoras-futuras)
- [Depuración y Solución de Problemas](#depuración-y-solución-de-problemas)
- [Referencias](#referencias)
- [Licencia](#licencia)

## Características

### Implementación del Protocolo Principal
- **Establecimiento de Conexión**: Handshake SYN/SYN-ACK
- **Entrega Confiable**: Confirmaciones acumulativas y retransmisión
- **Control de Flujo**: Advertencia de ventana del receptor
- **Control de Congestión**: Máquina de estados de tres estados (Slow Start → Congestion Avoidance → Fast Recovery), estilo TCP Reno
- **Simulación de Pérdida de Paquetes**: Probabilidad de pérdida del 5% para testing realista

### Highlights de Arquitectura
- **Patrón State**: Separación clara entre estados de socket y entre estados de congestión
- **Procesamiento Concurrente**: Threads separados para envío, recepción y procesamiento de ACKs
- **Colas Thread-Safe**: Colas de mensajes protegidas con mutex para comunicación entre threads
- **Seguridad de Memoria**: Uso exclusivo de smart pointers de C++ (`unique_ptr`, `shared_ptr`)

### Aplicación de Chat
- Mensajería bidireccional en tiempo real
- Interfaz de terminal limpia con gestión adecuada del prompt
- Modelo cliente-servidor con múltiples conexiones simultáneas
- Puerto del servidor y parámetros de conexión del cliente personalizables

## Arquitectura

```
SecureSocket (API Pública)
    └── State (Base Abstracta)
            ├── Initialized (Estado inicial, maneja bind/connect/listen)
            ├── Listening (Servidor aceptando conexiones)
            └── Connected (Abstracta, para conexiones activas)
                    ├── Client (Conexión saliente)
                    └── Server (Conexión entrante del listener)

Sistema de Control de Congestión
    ├── CongestionController (Coordinador principal)
    ├── CongestionState (Base abstracta)
    │   ├── SlowStart (Fase de crecimiento exponencial)
    │   ├── CongestionAvoidance (Fase de crecimiento lineal)
    │   └── FastRecovery (Fase de recuperación de pérdidas)
    └── RTTCalculator (Cálculo adaptativo de timeout)

Sistema de Mensajes
    ├── Message (Header fijo + payload variable)
    ├── MessageQueue (Cola thread-safe)
    └── DataStream (Buffer de bytes ordenado para entrega en orden)
```

### Modelo de Threading

Cada socket `Connected` ejecuta tres threads daemon:

1. **Thread Sender**: Lee de la cola de salida y envía mensajes vía UDP
2. **Thread Processor**: Maneja ACKs y datos entrantes, actualiza ventana de congestión
3. **Thread Receiver** (Solo Cliente): Filtra paquetes entrantes para esta conexión

## Requisitos

### Requisitos del Sistema
- macOS o Linux (sistema compatible con POSIX)
- C++23 o posterior
- Librería estándar de C++ (sin dependencias externas)

### Requisitos de Compilación
- `g++` o `clang`
- `make` (opcional, para makefile)

## Compilación

### Usando g++ directamente

```bash
cd sockets
g++ -std=c++23 -pthread -Iinclude -o secure_socket app/main.cpp src/secure_socket.cpp src/state/*.cpp src/message/*.cpp src/stream/*.cpp src/congestion/*.cpp
```

### Usando Makefile (si está disponible)

```bash
make
```

## Uso

### Inicio Rápido

1. **Iniciar el Servidor** (Terminal 1)
   ```bash
   ./secure_socket
   # Seleccionar: 0
   # Puerto en el que escuchar: 5555
   ```

2. **Iniciar el Cliente** (Terminal 2)
   ```bash
   ./secure_socket
   # Seleccionar: 1
   # IP del servidor: 127.0.0.1
   # Puerto del servidor: 5555
   ```

3. **Enviar Mensajes**
   - Escribir en cualquier terminal y presionar Enter
   - Los mensajes aparecen en la otra terminal con identificación del remitente

## Detalles Técnicos

### Formato de Header TCP

```
struct header {
    uint32_t sequence_number;      // 4 bytes
    uint32_t ack_number;           // 4 bytes
    uint16_t flags;                // SYN, ACK, FIN, etc.
    uint16_t receive_window;       // Control de flujo
    uint16_t checksum;             // Validación opcional
    uint16_t urgent_pointer;       // Para datos urgentes
    // ... payload sigue
};
```

### Máquina de Estados de Control de Congestión

```
         [Slow Start]
              |
              | (ssthresh alcanzado o pérdida detectada)
              v
      [Congestion Avoidance]
              |
              | (3 ACKs duplicados o timeout)
              v
       [Fast Recovery]
              |
              | (ACK nuevo recibido)
              v
      [Congestion Avoidance]
```

### Estimación de RTT

Utiliza el algoritmo de Karn con media móvil exponencial:
- Muestrea RTT en cada transmisión exitosa
- Ignora mediciones de RTT de segmentos retransmitidos
- Calcula RTO = SRTT + 4 * RTTVAR
- Valores de timeout adaptativo previenen retransmisión prematura

### Ordenamiento de Mensajes y Buffering

- **DataStream**: Paquetes fuera de orden almacenados en estructura de árbol
- **Expected Sequence Number**: Rastrea la secuencia más alta recibida en orden
- **Reensamblaje**: Gaps detectados automáticamente y disparan ACKs duplicados
- **Control de Flujo**: Receptor anuncia tamaño de ventana para prevenir overflow

## Estructura del Proyecto

```
sockets/
├── README.md                           # Este archivo
├── app/
│   └── main.cpp                        # Aplicación CLI interactiva
├── include/
│   └── secure_socket/
│       ├── secure_socket.h             # API pública
│       ├── state/                      # Posibles estados del socket
│       ├── message/
│       ├── congestion/                 # Control de congestión
│       └── stream/                     # Buffer de entrega ordenada
├── src/                                # Implementación
└── docs/
    └── architecture.md                 # Documentación de diseño detallado
```

## Highlights de Implementación

### 1. Manejo de Protocolo con Estados

El **Patrón State** encapsula la lógica del protocolo en cada etapa:
- `Initialized`: Esperando operaciones bind/connect/listen
- `Listening`: Lado servidor, aceptando nuevas conexiones
- `Connected` (Client/Server): Comunicación bidireccional activa

### 2. Seguridad en Threading y Concurrencia

- **Colas de Mensajes**: Protegidas con mutex y semáforos para operaciones bloqueantes
- **Variables Atómicas**: Para flags de estado no bloqueantes (ej: `running`, valores de RTT)
- **Aislamiento por Conexión**: Cada conexión de cliente en el servidor tiene threads independientes
- **Sin Estado Global**: Totalmente reentrante, soporta clientes concurrentes ilimitados

### 3. Mecanismos de Entrega Confiable

- **ACKs Acumulativos**: Confirman todos los bytes recibidos en orden
- **Detección de ACK Duplicado**: Dispara retransmisión rápida después de 3 duplicados
- **Retransmisión Basada en Timeout**: Backoff exponencial en paquetes perdidos
- **Wraparound de Número de Secuencia**: Soporta espacio de secuencia completo de 32-bit

## Testing

### Testing Manual

1. **Conexión Única**
   ```bash
   # Terminal 1
   ./secure_socket
   0
   8888
   
   # Terminal 2
   ./secure_socket
   1
   127.0.0.1
   8888
   ```

2. **Simular Pérdida de Paquetes**
   - Editar `src/state/connected.cpp` línea ~40: `if (!message.has_value() || dist(gen) < 0.05)`
   - Aumentar `0.05` (5% de pérdida) a valores más altos para testear robustez

3. **Monitorear Desempeño**
   - Agregar logs de timing en threads sender/processor
   - Observar crecimiento de ventana de congestión en slow start vs. congestion avoidance
   - Verificar latencia de ACK bajo diferentes condiciones de red

### Testing de Carga

- Enviar mensajes grandes (>65KB) para testear fragmentación
- Ciclos rápidos de envío/recepción para estressar coordinación de threads
- Delays de red vía `tc` (Linux) o Network Link Conditioner (macOS)

## Limitaciones Conocidas y Mejoras Futuras

### Limitaciones Actuales

1. **Sin Validación de Checksum**: Asume enlace UDP confiable (usar con cuidado en redes reales)
2. **MTU Fijo**: Codificado a 1500 bytes, sin descubrimiento de MTU de ruta
3. **Opciones Limitadas**: Sin opciones TCP (SACK, timestamp, window scaling)
4. **Un Socket por Puerto**: No se pueden bindear múltiples sockets al mismo puerto local
5. **Cierre Graceful**: Sin handshake cuádruple FIN/FIN-ACK

### Mejoras Planeadas

- [ ] Implementar handshake TCP adecuado (SYN, SYN-ACK, ACK)
- [ ] Agregar cálculo y validación de checksum
- [ ] Implementar terminación de conexión graceful (flag FIN)
- [ ] Soportar Selective Acknowledgment (SACK) para recuperación más rápida
- [ ] Descubrimiento dinámico de MTU
- [ ] Algoritmo de Nagle para coalescencia de paquetes pequeños
- [ ] Mecanismo de keep-alive
- [ ] Tests unitarios con Google Test framework
- [ ] Benchmarks de desempeño (throughput, latencia, recuperación de pérdidas)
- [ ] Modo de logging/debugging extendido

## Depuración y Solución de Problemas

### Salida de Debug

Agregar a `src/state/connected.cpp` para logging detallado:

```cpp
#define DEBUG 1
#ifdef DEBUG
    cerr << "[" << this << "] Sent: seq=" << seq_num 
         << " size=" << bytes.size() << endl;
#endif
```

## Referencias

Esta implementación se basa en gran medida en la excelente descripción de TCP y protocolos de red que se encuentra en _Computer Networking: A Top-Down Approach_ de Kurose & Ross.

## Licencia

Este proyecto se proporciona tal cual con propósitos educativos. Siéntete libre de usar, modificar y distribuir.
