# Implementación de TCP
Una implementación desde cero del protocolo TCP en C++ con algoritmos de control de congestión, manejo de mensajes concurrentes y transmisión confiable de datos, construida sobre UDP. Incluye una aplicación de ejemplo similar a telnet que demuestra su uso.

La implementación tiene en cuenta los aspectos principales de TCP, menos el fin de conexiones. Es capaz de recuperarse cuando hay pérdida de paquetes o cuando llegan desordenados, tiene en cuenta la demora de los paquetes para saber cuánto esperar hasta un reenvío, implementa control de congestión al estilo TCP Reno y soporta conexiones cliente-servidor, donde un servidor puede tener más de un cliente concurrente.

### Nota: En progreso
El fin de conexiones no está implementado y los tests no siempre ejecutan correctamente. La aplicación sí funciona bien en pruebas manuales.

### Ejemplo de uso de la interfaz
Servidor:

```c++
SecureSocket skt;
skt.bind("0.0.0.0", 1234); // Asignarse una IP y puerto
skt.listen(); // Permitir que se conecten clientes

unique_ptr<SecureSocket> client = skt.accept(); // Esperar que llegue un cliente
vector<uint8_t> received = client->recieve(); // Obtener lo que nos mande el cliente
```

Cliente:

```c++
SecureSocket skt;
skt.bind("0.0.0.0", 0);
skt.connect("127.0.0.1", 1234); // Conectarse al servidor

skt.send("hola!", 6); // Especificar la cantidad de bytes
```

## Aplicación de ejemplo
La aplicación permite enviar mensajes de forma bidireccional en tiempo real. Para usarla, compilar el proyecto con `make` y correr el ejecutable resultante. Se pueden abrir conexiones en un puerto con `./app listen <puerto>` y se puede conectar a un servidor con `./app connect <ip> <puerto>`. Por ejemplo:

<img width="1280" height="774" alt="Ejemplo de uso" src="https://github.com/user-attachments/assets/7dcf613e-ebc0-4153-bd1f-07974d46d908" />

## Testing
Se incluye un conjunto básico de tests que verifican las funcionalidades principales de la implementación, con simulación de pérdida de paquetes y cargas grandes. Los tests se pueden compilar con `make tests`.

## Referencias
Esta implementación se basa en gran medida en la descripción de TCP y protocolos de red que se encuentra en _Computer Networking: A Top-Down Approach_ de Kurose & Ross.

## Uso de IA
Algunos tests y parte de la aplicación de muestra fueron escritos con Claude de Anthropic, que también ayudó a evaluar ideas y en algunos casos a hacer debugging. La implementación y el diseño son míos. 
