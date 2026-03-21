# Implementación de TCP

Una implementación desde cero del protocolo TCP en C++ con algoritmos de control de congestión, manejo de mensajes concurrentes y transmisión confiable de datos, construida sobre UDP. Incluye una aplicación de ejemplo que demuestra el uso de la implementación.

## Tabla de Contenidos

- [Características](#características)
- [Arquitectura](#arquitectura)
- [Requisitos](#requisitos)
- [Compilación](#compilación)
- [Uso](#uso)
- [Estructura del Proyecto](#estructura-del-proyecto)
- [Highlights de Implementación](#highlights-de-implementación)
- [Testing](#testing)
- [Limitaciones Actuales](#limitaciones-actuales)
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

1. **Thread Processor**: Maneja ACKs y datos entrantes, actualiza ventana de congestión y gestiona el envío de mensajes escribiendo a una cola
2. **Thread Sender**: Lee de la cola de salida y envía mensajes vía UDP
3. **Thread Receiver** (Cliente): Toma y guarda paquetes en una cola
4. **Thread Receiver** (Servidor): Filtra paquetes y demultiplexa entre todas las conexiones existenes de ese puerto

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

## Estructura del Proyecto

```
sockets/
├── app/
│   └── main.cpp                        # Aplicación CLI interactiva
├── include/
│   └── secure_socket/
│       ├── secure_socket.h             # API pública
│       ├── state/                      # Posibles estados del socket
│       ├── message/                    # Estructura de mensajes y colas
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

Se incluye un conjunto básico de tests de integración que verifican las funcionalidades principales de la implementación, con simulación de pérdida de paquetes y cargas grandes (> 64KB).

Los tests se pueden compilar con:

```bash
make tests
```

## Limitaciones Actuales

1. **MTU Fijo**: Codificado a 1500 bytes, sin descubrimiento de MTU de ruta
2. **Opciones Limitadas**: Sin opciones TCP (SACK, timestamp, window scaling)
3. **Cierre Graceful**: Sin handshake cuádruple FIN/FIN-ACK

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

Esta implementación se basa en gran medida en la muy buena descripción de TCP y protocolos de red que se encuentra en _Computer Networking: A Top-Down Approach_ de Kurose & Ross.

## Licencia

Este proyecto se proporciona tal cual con propósitos educativos. Siéntete libre de usar, modificar y distribuir.
