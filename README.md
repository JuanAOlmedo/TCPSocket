# Implementación de TCP

Una implementación desde cero del protocolo TCP en C++ con algoritmos de control de congestión, manejo de mensajes concurrentes y transmisión confiable de datos, construida sobre UDP. Incluye una aplicación de ejemplo similar a telnet que demuestra su uso.



## Aplicación de ejemplo
La aplicación permite enviar mensajes de forma bidireccional en tiempo real. 

<img width="400" height="246" alt="Screen Recording 2026-12-10 at 17 58 01" src="https://github.com/user-attachments/assets/aebdb285-6f1a-492d-904c-22ce9d983d63" />

## Testing

Se incluye un conjunto básico de tests de integración que verifican las funcionalidades principales de la implementación, con simulación de pérdida de paquetes y cargas grandes (> 64KB).

Los tests se pueden compilar con `make tests`.

## Limitaciones Actuales
Por ahora no hay un handshake que termine la conexión con FIN y FIN ACK.

## Referencias
Esta implementación se basa en gran medida en la descripción de TCP y protocolos de red que se encuentra en _Computer Networking: A Top-Down Approach_ de Kurose & Ross.

## Uso de IA
Algunos tests y parte de la aplicación de muestra fueron escritos con Claude de Anthropic, que también ayudó para evaluar ideas. La implementación y el diseño son míos. 
