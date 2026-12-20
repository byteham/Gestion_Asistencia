<div align="center">

# 🎓 Sistema de Gestión de Asistencia Docente

**Control de ingreso y salida de docentes por NRC y franja horaria, desarrollado en C++ con estructuras de datos propias: lista doblemente enlazada, árbol AVL, tabla hash y grafo con Dijkstra.**

![C++](https://img.shields.io/badge/C%2B%2B-17-00599C?style=for-the-badge&logo=cplusplus&logoColor=white)
![Consola](https://img.shields.io/badge/Interfaz-Consola%20%2B%20raylib-4D4D4D?style=for-the-badge&logo=windowsterminal&logoColor=white)
![Pruebas](https://img.shields.io/badge/Pruebas-540%20%E2%9C%94-2EA44F?style=for-the-badge)
![Sin STL](https://img.shields.io/badge/Contenedores%20STL-ninguno-blueviolet?style=for-the-badge)
![ESPE](https://img.shields.io/badge/ESPE-Estructura%20de%20Datos-006633?style=for-the-badge)

[Características](#-características) •
[Estructuras de datos](#-estructuras-de-datos) •
[Arquitectura](#%EF%B8%8F-arquitectura) •
[Instalar raylib](#-instalar-raylib) •
[Compilar y ejecutar](#%EF%B8%8F-compilar-y-ejecutar) •
[Pruebas](#-pruebas) •
[Autor](#-autor)

</div>

---

## 📖 Descripción

Aplicación de consola que permite a una institución educativa **registrar la asistencia de sus docentes** a cada clase. El administrador gestiona docentes, cursos (NRC), horarios y el bloque del campus donde se dicta cada NRC; el docente solo ingresa su cédula al llegar y al salir, y el sistema identifica automáticamente la clase que le corresponde, la franja horaria y si llegó **puntual**, **atrasado**, si estuvo **ausente** o si se fue **sin registrar la salida**.

Además, el sistema:

- busca docentes en un **árbol binario de búsqueda balanceado (AVL)**,
- consulta la asistencia de cada docente con una **tabla hash**,
- calcula la **ruta más corta** desde el lugar donde está el docente hasta el bloque de la próxima clase con **Dijkstra** sobre un **grafo** del campus,
- y dibuja el árbol y el grafo en una **ventana gráfica con raylib**.

Toda la información se guarda en archivos de texto y en memoria se usa **solo memoria dinámica (`new`/`delete`) y punteros**, sin arreglos estáticos ni contenedores de la STL.

> Proyecto académico de la asignatura **Estructura de Datos** — Universidad de las Fuerzas Armadas **ESPE**.

## ✨ Características

### 👨‍🏫 Docente
- **Registrar ingreso** con la cédula: el sistema ubica el NRC según el día y la hora actuales.
- **Registrar salida** con tolerancia: desde 10 minutos antes hasta 10 minutos después del fin de la franja.
- **Ruta a mi próxima clase**: pregunta dónde está el docente y calcula la ruta desde ahí, por ejemplo `DCCO -> Bloque B -> Bloque D: 7 min`.
- Estado automático: `PUNTUAL` (hasta 10 min después del inicio), `ATRASO`, `AUSENTE` (la clase terminó sin ingreso; no cuenta fines de semana ni feriados) o `SIN SALIDA`.

### 🔎 Búsqueda y consultas
- **Buscar docente por cédula** en el árbol AVL, mostrando las comparaciones realizadas y el camino recorrido.
- **Consultar la asistencia de un docente** con la tabla hash: todos sus registros y el resumen de clases, puntuales, atrasos, ausencias, sin salida y **% de puntualidad**.
- **Consultar si una fecha es feriado**.
- **Ver el árbol** y **ver el grafo / ruta** en una ventana gráfica redimensionable.

### 🛠️ Administrador
- **Gestión de docentes**: buscar, insertar, eliminar e imprimir.
- **Gestión de NRC**: buscar, insertar (con su bloque del campus), eliminar e imprimir.
- **Asignar docente a un NRC** y **agregar horarios**, con **detección de cruces de horario**.
- **Asignar feriado**: declara un día sin clases por decreto de la universidad y lo guarda en `feriados.txt`.
- **Reporte de asistencia** del más antiguo al más reciente o al revés.
- **Ver la tabla hash** (cédulas por índice y colisiones).
- **Cargar datos de ejemplo** y **formatear información**.

### 📅 Controles de fecha y hora
- La fecha y hora vienen del sistema; la opción **Simular fecha y hora** permite probar cualquier momento y **todas las validaciones se aplican igual** a la hora simulada (están en `Sistema`, no en el menú). Lo que se hace durante la simulación es **temporal**: al volver a la hora real se recuperan los datos.
- Se rechazan **sábados, domingos y feriados**: `Error: es sabado, no hay clases`, `Error: es feriado (25/12 Navidad)`.
- **Feriados de Ecuador** en `feriados.txt`, editables (fijos cada año o solo de un año, como Carnaval y Viernes Santo).
- **Bandera `activo`** en cada registro: `true` al ingresar, `false` al salir. Si pasa el fin de la franja + 10 min sin salida, el registro se cierra como **SIN SALIDA**.

### 🔒 Validaciones y robustez
- Validación de **cédula ecuatoriana** (provincia y dígito verificador), NRC de 4 a 6 dígitos, nombres, fechas `dd/mm/aaaa` y horas `HH:MM`.
- Cada dato inválido se vuelve a pedir con un mensaje claro que explica el error.
- Al cargar los archivos, las líneas corruptas se ignoran y se reportan: **el programa nunca se cae**. Los archivos del primer parcial se siguen leyendo.

### 🖥️ Consola
- Banner **ESPE** en arte ASCII, menús dentro de marcos y agrupados por secciones (ASISTENCIA, BÚSQUEDA Y CONSULTAS, SISTEMA).
- Fecha, hora y estado del día (`Dia laborable`, `Fin de semana: no hay clases`, `Feriado: Navidad`).
- **Colores ANSI** (verde éxito, rojo error, cian títulos) con la constante `USAR_COLORES` para desactivarlos.
- Solo caracteres ASCII, para que se vea bien en la terminal de VS Code y en cmd.

```
  +================================================================+
  |              CONTROL DE ASISTENCIA DOCENTE - ESPE              |
  |                    Lunes 09/11/2026  07:05                     |
  |                         Dia laborable                          |
  +================================================================+
  +-- ASISTENCIA --------------------------------------------------+
  |  [1]  Registrar ingreso                                        |
  |  [2]  Registrar salida                                         |
  |  [3]  Ruta a mi proxima clase (Dijkstra)                       |
  +-- BUSQUEDA Y CONSULTAS ----------------------------------------+
  |  [4]  Buscar docente por cedula (arbol binario)                |
  |  [5]  Consultar asistencia de un docente (tabla hash)          |
  |  [6]  Consultar si una fecha es feriado                        |
  |  [7]  Ver arbol grafico                                        |
  |  [8]  Ver grafo / ruta grafica                                 |
  +-- SISTEMA -----------------------------------------------------+
  |  [9]  Menu de administrador                                    |
  |  [10] Simular fecha y hora (para pruebas)                      |
  |  [0]  Salir                                                    |
  +================================================================+
```

### 🕒 Franjas horarias

| Franja | Horario | | Franja | Horario |
|:---:|:---:|---|:---:|:---:|
| 1 | 07:00 – 09:00 | | 5 | 15:00 – 17:00 |
| 2 | 09:00 – 11:00 | | 6 | 17:00 – 19:00 |
| 3 | 11:00 – 13:00 | | 7 | 19:00 – 21:00 |
| 4 | 13:00 – 15:00 | | | |

Las clases van de **lunes a viernes**. Ejemplo con la franja 07:00 – 09:00:

| Momento | Ingreso | Salida |
|---|---|---|
| 07:00 – 07:10 | `PUNTUAL` | — |
| 07:11 – 08:49 | `ATRASO` | Rechazada: "entre 08:50 y 09:10" |
| 08:50 – 09:10 | Rechazado (horario de salida) | ✅ Aceptada |
| desde 09:11 | — | Rechazada; el registro queda `SIN SALIDA` |

## 🧱 Estructuras de datos

Reglas de diseño del segundo parcial:

- **No hay clases para las estructuras** (ni `Arbol`, ni `Grafo`, ni `TablaHash`, ni `Feriados`): todo su comportamiento son **atributos y métodos de `Sistema`**, y sus pantallas son métodos de `Menu`.
- Las únicas clases nuevas son los **nodos** (`NodoArbol`, `NodoHash`, `Vertice`, `Arista`), declaradas en `Entidades.h`: solo datos, punteros, constructor y getters/setters.
- **Sin arreglos estáticos ni contenedores de la STL**; todo con `new`/`delete`, y todo se libera en el destructor de `Sistema`. La única memoria en bloque son las cubetas de la tabla hash (`new NodoHash*[31]` / `delete[]`).
- **Sin `struct`** en todo el proyecto.

### 1. Lista doblemente enlazada — `ListaDoble<T>` (primer parcial)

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

Es **dueña** de los datos: guarda los docentes, cursos, horarios, registros de asistencia, feriados y avisos de carga. El árbol y la tabla hash **solo apuntan** a esos datos, así nada se libera dos veces.

| Operación | Complejidad |
|---|:---:|
| `insertarFinal(T*)` / `eliminar(Nodo<T>*)` | **O(1)** |
| Recorrido desde `getCabeza()` o `getCola()` | **O(n)** |

### 2. Árbol binario de búsqueda AVL — **para BUSCAR** docentes por cédula

- `NodoArbol`: `Docente* docente`, `izquierdo`, `derecho` y `altura`.
- Métodos recursivos de `Sistema`: `insertarEnArbol`, `buscarEnArbol`, `eliminarDelArbol` (hoja, un hijo y dos hijos con el sucesor inorden), `liberarArbol`, `alturaArbol`.
- Se **balancea como AVL** con rotaciones simples y dobles, así la altura se mantiene en O(log n): con 100 docentes la altura no pasa de 9.
- `Sistema::obtenerDocente` busca en el árbol, por lo que **cada ingreso y salida busca al docente en el árbol**.

| Operación | Complejidad |
|---|:---:|
| Buscar / insertar / eliminar | **O(log n)** |

### 3. Tabla hash — **para CONSULTAS** de asistencia por cédula

- 31 cubetas (número primo) con **encadenamiento**: cada cubeta es una cadena de `NodoHash` (`RegistroAsistencia* registro`, `NodoHash* siguiente`).
- Función hash de Horner: `h = (h * 37 + digito) % 31` para cada dígito de la cédula.
- La consulta recorre **solo la cubeta** de la cédula, descarta las colisiones (otras cédulas en el mismo índice) y arma el resumen.

| Operación | Complejidad |
|---|:---:|
| Insertar | **O(1)** |
| Consultar / eliminar | **O(1 + α)** (α = registros por cubeta) |

### 4. Grafo del campus — **rutas con Dijkstra**

- Lista enlazada de `Vertice` (nombre, coordenadas `x, y`, distancia, anterior, visitado) y, en cada vértice, su lista de `Arista` (destino, minutos). **Sin matrices.**
- No dirigido: cada camino crea dos aristas; los pesos son minutos a pie.
- **Dijkstra a mano**: en cada vuelta se recorre la lista de vértices y se toma el no visitado con menor distancia (sin `priority_queue`); el camino se reconstruye con los punteros `anterior`.

| Operación | Complejidad |
|---|:---:|
| Dijkstra (búsqueda lineal del mínimo) | **O(V² + E)** |

### 5. Gráficos con raylib

| Árbol AVL con el camino de búsqueda | Grafo del campus con la ruta de Dijkstra |
|:---:|:---:|
| <img src="docs/captura_arbol.png" alt="Árbol AVL de docentes" width="100%"> | <img src="docs/captura_grafo.png" alt="Grafo del campus" width="100%"> |

La ventana es **redimensionable** (todo se dibuja relativo a su ancho y alto). **ESC** o cerrarla regresa al menú.

## 🏗️ Arquitectura

| Clase / módulo | Responsabilidad |
|---|---|
| `Menu` | Interfaz de consola: muestra opciones, pide datos y presenta resultados. Dibuja banner, marcos y mensajes con color. |
| `Sistema` | Lógica del negocio, persistencia y **todas las estructuras** (árbol, hash, grafo, feriados). No imprime ni lee del teclado. |
| `Docente`, `Curso`, `Horario`, `RegistroAsistencia` | Entidades del sistema (`Curso` tiene su `bloque`; `RegistroAsistencia` su bandera `activo`). |
| `NodoArbol`, `NodoHash`, `Vertice`, `Arista` | Nodos de las estructuras: solo datos y punteros. |
| `ListaDoble<T>` / `Nodo<T>` | Lista doblemente enlazada genérica. |
| `Utilidades` (namespace) | Validaciones, franjas, formato de horas, reloj, lectura por teclado y colores ANSI. |
| `Graficos` (namespace) | Dibujo del árbol y del grafo con raylib (no incluye `windows.h`). |

### Diagramas

- [Diagrama de clases del segundo parcial](docs/diagrama_clases_parcial2.md) (Mermaid).
- [Diagramas de flujo del segundo parcial](docs/diagrama_flujo_parcial2.md): registrar ingreso, registrar salida con tolerancia, buscar en el árbol, consultar en el hash y Dijkstra.
- Diagrama de clases del primer parcial:

<p align="center">
  <img src="docs/diagrama_clases.png" alt="Diagrama de clases del primer parcial" width="100%">
</p>

### 📂 Estructura del repositorio

```
Gestion_Asistencia/
├── main.cpp                       # Punto de entrada
├── Menu.h / Menu.cpp              # Menu de consola
├── Sistema.h / Sistema.cpp        # Logica, persistencia, arbol, hash, grafo y feriados
├── Entidades.h                    # Entidades y clases de nodo
├── ListaDoble.h                   # ListaDoble<T> y Nodo<T>
├── Utilidades.h / Utilidades.cpp  # Validaciones, reloj, teclado y colores
├── Graficos.h / Graficos.cpp      # Dibujo con raylib
├── feriados.txt                   # Feriados de Ecuador (editable)
├── campus.txt                     # Mapa del campus (editable)
├── .vscode/tasks.json             # Tareas para compilar y ejecutar
├── pruebas/
│   └── Pruebas.cpp                # Pruebas unitarias (sin raylib)
└── docs/
    ├── diagrama_clases_parcial2.md
    ├── diagrama_flujo_parcial2.md
    ├── captura_arbol.png / captura_grafo.png
    └── diagrama_clases.png
```

### 💾 Formato de los archivos

Una línea por dato, con campos separados por `|`. Las líneas que empiezan con `#` son comentarios.

```text
datos_asistencia.txt
  D|cedula|nombres|apellidos                                 docente
  C|nrc|materia|cedulaDocente|bloque  ('-' si no hay)        curso
  H|nrc|dia(1-5)|franja(1-7)                                 horario de un curso
  R|fecha|nrc|cedula|franja|ingreso|salida|estado|activo     asistencia (minutos, '-' si no hay; activo 1/0)
  U|fecha|minutos                                            ultima revision de ausencias

feriados.txt
  dd/mm|Nombre               se repite todos los anios        (25/12|Navidad)
  dd/mm/aaaa|Nombre          solo ese anio                    (16/02/2026|Carnaval)

campus.txt
  N|Nombre|x|y               lugar (x, y entre 0 y 1: posicion relativa en la ventana)
  A|Origen|Destino|minutos   camino a pie entre dos lugares (no dirigido)
```

Si `feriados.txt` o `campus.txt` no existen, el programa los crea con los valores por defecto.

## 📦 Instalar raylib

El programa necesita **raylib** para las ventanas gráficas (las pruebas no lo necesitan). Hay dos formas en Windows:

**Opción A — instalador oficial** (la que usa `.vscode/tasks.json`):

1. Descargar el instalador de Windows desde [raylib.com](https://www.raylib.com/) e instalarlo en `C:\raylib`.
2. Queda la librería en `C:\raylib\raylib\src` (`raylib.h` y `libraylib.a`).

**Opción B — MSYS2** (con el g++ de MSYS2 MINGW64), en la terminal *MSYS2 MINGW64*:

```bash
pacman -S mingw-w64-x86_64-raylib
```

Con la opción B se pueden quitar los argumentos `-I` y `-L` del comando de compilación.

## ⚙️ Compilar y ejecutar

**Requisitos:** g++ con soporte para **C++17** (MinGW-w64 de MSYS2) y raylib.

### Desde VS Code

- **Ctrl+Shift+B** → tarea *Compilar programa* (genera `asistencia.exe`).
- *Terminal > Run Task* → *Ejecutar programa*, *Compilar pruebas* o *Ejecutar pruebas*.

### Desde la terminal

```bash
# Clonar el repositorio
git clone https://github.com/byteham/Gestion_Asistencia.git
cd Gestion_Asistencia

# Compilar el programa (raylib instalado en C:/raylib)
g++ -std=c++17 main.cpp Menu.cpp Sistema.cpp Utilidades.cpp Graficos.cpp -o asistencia.exe -IC:/raylib/raylib/src -LC:/raylib/raylib/src -lraylib -lopengl32 -lgdi32 -lwinmm

# Ejecutar
asistencia.exe
```

> 💡 **Para probar rápido:** en el menú de administrador (**[9]**) usa **[8] Cargar datos de ejemplo**. Luego en el menú principal usa **[10] Simular fecha y hora** con un lunes laborable, por ejemplo `09/11/2026` a las `07:05`, y registra el ingreso con la cédula `1710034065`. Al terminar, vuelve a la hora real para recuperar tus datos.

## 🧪 Pruebas

El proyecto incluye un mini marco de pruebas propio (sin librerías externas) que verifica `ListaDoble`, `Utilidades`, las entidades y todas las operaciones de `Sistema`:

- rechazo de sábado, domingo y 25/12; salida a fin−11 (rechaza), fin−10 y fin+10 (acepta) y fin+11 (rechaza, queda SIN SALIDA); bandera `activo`;
- árbol: insertar, buscar existente e inexistente, eliminar hoja / con un hijo / con dos hijos, propiedad AVL;
- hash: consultar, colisiones, eliminar;
- ausencias automáticas, feriados asignados por la universidad y simulación sin tocar los datos reales;
- Dijkstra: distancia y camino esperados en un grafo pequeño y en el campus;
- **memoria**: un contador de `new`/`delete` comprueba que al destruir el `Sistema` no queda memoria sin liberar.

```bash
g++ -std=c++17 -static -I. pruebas/Pruebas.cpp Sistema.cpp Utilidades.cpp -o pruebas/pruebas.exe
pruebas\pruebas.exe
```

```
==========================================
  Verificaciones: 540   Correctas: 540   Fallidas: 0
==========================================
```

`-static` hace que todas las reservas de memoria pasen por el contador de las pruebas. El programa termina con código `0` si todo pasa y `1` si alguna verificación falla.

## 🗺️ Versiones

- [x] **Primer parcial**: gestión de docentes, NRC y horarios, registro de asistencia, reportes, persistencia y pruebas.
- [x] **Segundo parcial**: controles de fecha y hora (feriados, fines de semana, tolerancia de salida), árbol AVL de búsqueda, tabla hash de consultas, grafo del campus con Dijkstra, gráficos con raylib y rediseño del menú.

## 👤 Autor

**Etham** — [@byteham](https://github.com/byteham)

Estudiante de la Universidad de las Fuerzas Armadas ESPE · Tercer semestre · Estructura de Datos

---

<div align="center">
<sub>Hecho con ☕ y punteros en C++</sub>
</div>
