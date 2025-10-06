# Proyecto de Comunicación Cliente-Servidor en C

Este proyecto implementa una comunicación entre un **servidor** y múltiples **clientes** usando colas de mensajes (System V).  

## 📁 Archivos del proyecto

- `servidor.c` → Contiene la lógica del servidor.
- `cliente.c` → Contiene la lógica del cliente.

---

## ⚙️ Requisitos

Asegúrate de tener instalado un compilador de C (por ejemplo, `gcc`):

```bash
sudo apt update
sudo apt install build-essential
```

## 🧩 Compilación

Para compilar ambos programas, ejecuta los siguientes comandos desde la terminal dentro del directorio del proyecto:

```bash
gcc servidor.c -o servidor
gcc cliente.c -o cliente
```

Esto generará dos ejecutables:

- `servidor`
- `cliente`

## 🚀 Ejecución

Primero, debes iniciar el servidor:

```bash
./servidor
```

En otra terminal (o en varias si quieres múltiples clientes), ejecuta el cliente pasando como argumento el nombre del usuario.
Por ejemplo:

```bash
./cliente Manco
```

El parámetro `Manco` representa el nombre del usuario conectado al servidor.

Puedes cambiarlo por cualquier otro nombre, por ejemplo:

```bash
./cliente Laura
./cliente Juanjo
```
