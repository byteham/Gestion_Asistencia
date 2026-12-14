# Sistema de Gestión de Asistencia Docente

Proyecto de la materia **Estructura de Datos** (ESPE). Implementado en C++ usando una lista doblemente enlazada propia (`ListaDoble.h`).

## Estructura

| Archivo | Contenido |
|---|---|
| `main.cpp` | Punto de entrada |
| `Menu.h` / `Menu.cpp` | Menú de consola |
| `Sistema.h` / `Sistema.cpp` | Lógica del sistema de asistencia |
| `Entidades.h` | Entidades del dominio |
| `ListaDoble.h` | Lista doblemente enlazada genérica |
| `Utilidades.h` / `Utilidades.cpp` | Funciones auxiliares |
| `pruebas/Pruebas.cpp` | Pruebas |

## Compilar

```bash
g++ -std=c++17 main.cpp Menu.cpp Sistema.cpp Utilidades.cpp -o programa
g++ -std=c++17 -I. pruebas/Pruebas.cpp Sistema.cpp Utilidades.cpp -o pruebas/pruebas
```

## Versiones

- **Primer parcial**: versión inicial (este commit).
- **Segundo parcial**: en desarrollo.
