<div align="center">

# 🎓 Sistema de Gestión de Asistencia Docente

**Control de ingreso y salida de docentes por NRC y franja horaria, desarrollado en C++ con una lista doblemente enlazada propia.**

![C++](https://img.shields.io/badge/C%2B%2B-17-00599C?style=for-the-badge&logo=cplusplus&logoColor=white)
![Consola](https://img.shields.io/badge/Interfaz-Consola-4D4D4D?style=for-the-badge&logo=windowsterminal&logoColor=white)
![Pruebas](https://img.shields.io/badge/Pruebas-287%20%E2%9C%94-2EA44F?style=for-the-badge)
![Sin dependencias](https://img.shields.io/badge/Dependencias-ninguna-blueviolet?style=for-the-badge)
![ESPE](https://img.shields.io/badge/ESPE-Estructura%20de%20Datos-006633?style=for-the-badge)

[Características](#-características) •
[Estructuras de datos](#-estructuras-de-datos) •
[Arquitectura](#-arquitectura) •
[Compilar y ejecutar](#%EF%B8%8F-compilar-y-ejecutar) •
[Pruebas](#-pruebas) •
[Autor](#-autor)

</div>

---

## 📖 Descripción

Aplicación de consola que permite a una institución educativa **registrar la asistencia de sus docentes** a cada clase. El administrador gestiona docentes, cursos (NRC) y horarios; el docente solo ingresa su cédula al llegar y al salir, y el sistema identifica automáticamente la clase que le corresponde, la franja horaria y si llegó **puntual**, **atrasado** o si estuvo **ausente**.

Toda la información se guarda en un archivo de texto (`datos_asistencia.txt`) y se almacena en memoria con una **lista doblemente enlazada genérica implementada desde cero**, sin usar contenedores de la STL.

> Proyecto académico de la asignatura **Estructura de Datos** — Universidad de las Fuerzas Armadas **ESPE**.

## ✨ Características

### 👨‍🏫 Docente
- **Registrar ingreso** con la cédula: el sistema ubica el NRC según el día y la hora actuales.
- **Registrar salida** en los últimos 10 minutos de la franja.
- Estado automático: `PUNTUAL` (hasta 10 min después del inicio), `ATRASO` o `AUSENTE`.

### 🛠️ Administrador
- **Gestión de docentes**: buscar, insertar, eliminar e imprimir.
- **Gestión de NRC**: buscar, insertar, eliminar e imprimir.
- **Asignar docente a un NRC** y **agregar horarios**, con **detección de cruces de horario**.
- **Reporte de asistencia** ordenado del más antiguo al más reciente o al revés (gracias al recorrido en ambos sentidos de la lista doble).
- **Formatear información** y **cargar datos de ejemplo** para probar rápidamente.

### 🔒 Validaciones y robustez
- Validación de **cédula ecuatoriana** (provincia y dígito verificador), NRC de 4 a 6 dígitos, nombres, fechas `dd/mm/aaaa` y horas `HH:MM`.
- Cada dato inválido se vuelve a pedir con un mensaje claro que explica el error.
- Al cargar el archivo, las líneas corruptas se ignoran y se reportan: **el programa nunca se cae**.
- **Simulación de fecha y hora** para probar el registro de asistencia en cualquier momento.

### 🕒 Franjas horarias

| Franja | Horario | | Franja | Horario |
|:---:|:---:|---|:---:|:---:|
| 1 | 07:00 – 09:00 | | 5 | 15:00 – 17:00 |
| 2 | 09:00 – 11:00 | | 6 | 17:00 – 19:00 |
| 3 | 11:00 – 13:00 | | 7 | 19:00 – 21:00 |
| 4 | 13:00 – 15:00 | | | |

Las clases van de **lunes a sábado**.

## 🧱 Estructuras de datos

El núcleo del proyecto es una **lista doblemente enlazada genérica** (`ListaDoble.h`):

```
          cabeza                                   cola
            │                                        │
            ▼                                        ▼
         ┌──────┐      ┌──────┐      ┌──────┐     ┌──────┐
nullptr ◄┤ Nodo ├ ◄──► ┤ Nodo ├ ◄──► ┤ Nodo ├ ◄──►┤ Nodo ├► nullptr
         └──┬───┘      └──┬───┘      └──┬───┘     └──┬───┘
            ▼             ▼             ▼            ▼
          T* dato       T* dato       T* dato      T* dato
```

| Clase | Rol |
|---|---|
| `Nodo<T>` | Guarda un puntero al dato (`T*`) y los enlaces `siguiente` y `anterior`. Libera su dato al destruirse. |
| `ListaDoble<T>` | Mantiene `cabeza`, `cola` y `tamanio`. Es dueña de sus datos y no se puede copiar, evitando dobles liberaciones. |

| Operación | Complejidad |
|---|:---:|
| `insertarFinal(T*)` | **O(1)** |
| `eliminar(Nodo<T>*)` | **O(1)** |
| `obtenerTamanio()` / `estaVacia()` | **O(1)** |
| Búsqueda (recorrido desde `getCabeza()` o `getCola()`) | **O(n)** |
| `vaciar()` | **O(n)** |

La misma plantilla se reutiliza para guardar docentes, cursos, horarios de cada curso, registros de asistencia y avisos de carga.

## 🏗️ Arquitectura

| Clase | Responsabilidad |
|---|---|
| `Menu` | Interfaz de consola: muestra opciones, pide datos y presenta resultados. |
| `Sistema` | Lógica del negocio y persistencia en archivo. No imprime ni lee del teclado. |
| `Docente` | Cédula, nombres y apellidos. |
| `Curso` | NRC, materia, docente asignado y su lista de `Horario`. |
| `Horario` | Día (1 = lunes … 6 = sábado) y franja (1 … 7). |
| `RegistroAsistencia` | Fecha, NRC, docente, franja, hora de ingreso y de salida; el estado se deduce. |
| `ListaDoble<T>` / `Nodo<T>` | Estructura de datos genérica usada por todo el sistema. |
| `Utilidades` | Validaciones, cálculo de franjas, formato de horas, reloj y lectura por teclado. |

### Diagrama de clases

<p align="center">
  <img src="docs/diagrama_clases.png" alt="Diagrama de clases del Sistema de Gestión de Asistencia Docente" width="100%">
</p>

### 📂 Estructura del repositorio

```
gestion_asistencia/
├── main.cpp              # Punto de entrada
├── Menu.h / Menu.cpp     # Menú de consola
├── Sistema.h / Sistema.cpp   # Lógica y persistencia
├── Entidades.h           # Docente, Curso, Horario, RegistroAsistencia
├── ListaDoble.h          # ListaDoble<T> y Nodo<T>
├── Utilidades.h / Utilidades.cpp  # Validaciones y funciones auxiliares
├── pruebas/
│   └── Pruebas.cpp       # Pruebas unitarias
└── docs/
    └── diagrama_clases.png
```

### 💾 Formato del archivo de datos

Una línea por dato, con campos separados por `|`:

```text
D|cedula|nombres|apellidos                         → docente
C|nrc|materia|cedulaDocente (o '-')                → curso
H|nrc|dia(1-6)|franja(1-7)                         → horario de un curso
R|fecha|nrc|cedula|franja|ingreso|salida|estado    → asistencia (minutos, '-' si no hay)
```

## ⚙️ Compilar y ejecutar

**Requisitos:** un compilador con soporte para **C++17** (g++ / MinGW, clang o MSVC). No se necesitan librerías externas.

```bash
# Clonar el repositorio
git clone https://github.com/byteham/Gestion_Asistencia.git
cd Gestion_Asistencia

# Compilar el programa
g++ -std=c++17 main.cpp Menu.cpp Sistema.cpp Utilidades.cpp -o programa

# Ejecutar
./programa          # Linux / macOS
programa.exe        # Windows
```

> 💡 **Tip:** en el menú de administrador, la opción **[7] Cargar datos de ejemplo** crea docentes, cursos y horarios listos para probar. Luego usa **[4] Simular fecha y hora** en el menú principal para registrar asistencias en cualquier momento.

## 🧪 Pruebas

El proyecto incluye un mini marco de pruebas propio (sin librerías externas) que verifica `ListaDoble`, `Utilidades`, las entidades y todas las operaciones de `Sistema`.

```bash
g++ -std=c++17 -I. pruebas/Pruebas.cpp Sistema.cpp Utilidades.cpp -o pruebas/pruebas
./pruebas/pruebas           # Windows: pruebas\pruebas.exe
```

```
==========================================
  Verificaciones: 287   Correctas: 287   Fallidas: 0
==========================================
```

El programa termina con código `0` si todo pasa y `1` si alguna verificación falla.

## 🗺️ Versiones

- [x] **Primer parcial**: gestión de docentes, NRC y horarios, registro de asistencia, reportes, persistencia y pruebas.
- [ ] **Segundo parcial**: en desarrollo.

## 👤 Autor

**Etham** — [@byteham](https://github.com/byteham)

Estudiante de la Universidad de las Fuerzas Armadas ESPE · Tercer semestre · Estructura de Datos

---

<div align="center">
<sub>Hecho con ☕ y punteros en C++</sub>
</div>
