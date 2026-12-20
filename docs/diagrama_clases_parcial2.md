# Diagrama de clases - Segundo parcial

Sistema de Gestion de Asistencia Docente - ESPE.

Reglas que respeta el diseno:

- **No hay clases nuevas para las estructuras** (no existe clase Arbol, Grafo,
  TablaHash ni Feriados). El arbol, la tabla hash, el grafo y los feriados son
  **atributos y metodos de `Sistema`**; sus pantallas son metodos de `Menu`.
- Las unicas clases nuevas son los **nodos**: `NodoArbol`, `NodoHash`, `Vertice`
  y `Arista`. Estan en `Entidades.h`, se crean con `new` y solo tienen datos,
  punteros, constructor y getters/setters. Toda la logica esta en `Sistema`.
- Sin `struct`, sin arreglos estaticos y sin contenedores de la STL. La unica
  memoria en bloque son las cubetas del hash: `new NodoHash*[TAMANIO_HASH]`.
- `Graficos` es un **namespace** de funciones libres (como `Utilidades`), no una
  clase. Solo lee los nodos mediante `getRaizArbol()` y `getVertices()`.

Leyenda: `+` publico, `-` privado. Lo marcado con `(nuevo)` se agrega en el
segundo parcial.

```mermaid
classDiagram
    direction TB

    class Menu {
        -Sistema sistema
        -bool horaSimulada
        -string fecha
        -int minutos
        -int dia
        -string ultimaCedulaBuscada (nuevo)
        -string ultimoDestino (nuevo)
        +Menu(string rutaArchivo)
        +void ejecutar()
        -void actualizarReloj()
        -void registrarMarca(bool esIngreso)
        -void simularFechaHora()
        -void menuAdministrador()
        -void menuDocentes()
        -void menuCursos()
        -void reporteAsistencia()
        -void dibujarBanner() (nuevo)
        -void dibujarMarco(string titulo) (nuevo)
        -void dibujarLinea(char relleno) (nuevo)
        -void dibujarTexto(string texto, color, bool centrado) (nuevo)
        -void dibujarSeccion(string nombre) (nuevo)
        -void dibujarOpcion(int numero, string texto) (nuevo)
        -void mostrarExito(string texto) (nuevo)
        -void mostrarError(string texto) (nuevo)
        -void mostrarAviso(string texto) (nuevo)
        -string estadoDelDia(color&) (nuevo)
        -string pedirBloque() (nuevo)
        -string pedirOrigen() (nuevo)
        -Docente* pedirDocente(string mensaje, string& cedula) (nuevo)
        -string pedirLugar(string titulo, string ninguno) (nuevo)
        -void buscarDocenteArbol() (nuevo)
        -void consultarAsistencia() (nuevo)
        -void mostrarConsulta() (nuevo)
        -void verTablaHash() (nuevo)
        -void consultarFeriado() (nuevo)
        -void asignarFeriado() (nuevo)
        -void rutaProximaClase() (nuevo)
        -void verArbolGrafico() (nuevo)
        -void verGrafoGrafico() (nuevo)
    }

    class Sistema {
        -string ruta
        -string rutaFeriados (nuevo)
        -string rutaCampus (nuevo)
        -string mensaje
        -ListaDoble~Docente~ docentes
        -ListaDoble~Curso~ cursos
        -ListaDoble~RegistroAsistencia~ registros
        -ListaDoble~string~ avisos
        -ListaDoble~string~ feriados (nuevo)
        -bool simulando (nuevo)
        -string revisionFecha (nuevo)
        -int revisionMinutos (nuevo)
        -NodoArbol* raizArbol (nuevo)
        -NodoHash** tablaHash (nuevo)
        -NodoHash* consulta (nuevo)
        -int consultaTotal (nuevo)
        -int consultaPuntuales (nuevo)
        -int consultaAtrasos (nuevo)
        -int consultaAusencias (nuevo)
        -int consultaSinSalida (nuevo)
        -Vertice* vertices (nuevo)
        -string origenDijkstra (nuevo)
        +Sistema(string ruta, string rutaFeriados, string rutaCampus)
        +~Sistema() (nuevo)
        +bool registrarDocente(cedula, nombres, apellidos)
        +bool eliminarDocente(cedula)
        +bool crearCurso(nrc, materia)
        +bool asignarBloque(nrc, bloque) (nuevo)
        +bool eliminarCurso(nrc)
        +bool asignarDocente(nrc, cedula)
        +bool agregarHorario(nrc, dia 1-5, franja)
        +bool registrarIngreso(cedula, dia, minutos, fecha)
        +bool registrarSalida(cedula, dia, minutos, fecha)
        +int cerrarRegistrosVencidos(fecha, minutos) (nuevo)
        +int cargarFeriados() (nuevo)
        +bool agregarFeriado(fecha, motivo) (nuevo)
        +bool esFeriado(fecha, string& nombre) (nuevo)
        +bool validarDiaLaborable(fecha, diaSemana) (nuevo)
        +Docente* buscarEnArbol(cedula, int& comparaciones) (nuevo)
        +string caminoEnArbol(cedula) (nuevo)
        +int alturaArbol(NodoArbol* nodo) (nuevo)
        +int contarNodosArbol(NodoArbol* nodo) (nuevo)
        +NodoArbol* getRaizArbol() (nuevo)
        +int funcionHash(cedula) (nuevo)
        +bool consultarAsistencia(cedula) (nuevo)
        +NodoHash* getConsulta() (nuevo)
        +double getPorcentajePuntualidad() (nuevo)
        +NodoHash* getCubeta(int indice) (nuevo)
        +int contarEnCubeta(int indice) (nuevo)
        +int contarColisiones(int indice) (nuevo)
        +string cedulasEnCubeta(int indice) (nuevo)
        +int cargarCampus() (nuevo)
        +Vertice* buscarVertice(nombre) (nuevo)
        +bool dijkstra(origen) (nuevo)
        +string caminoA(destino) (nuevo)
        +bool rutaProximaClase(cedula, dia, minutos, string& bloque, string origen, string fecha) (nuevo)
        +int registrarAusencias(desde, minutosDesde, hasta, minutosHasta) (nuevo)
        +int revisarAusencias(fecha, minutos) (nuevo)
        +bool iniciarSimulacion() (nuevo)
        +bool terminarSimulacion() (nuevo)
        +int contarVertices() (nuevo)
        +Vertice* getVertices() (nuevo)
        +const Docente* obtenerDocente(cedula) usa el arbol
        -Docente* buscarEnArbol(NodoArbol* nodo, cedula, int& comparaciones) (nuevo)
        -NodoArbol* insertarEnArbol(NodoArbol* nodo, Docente* docente) (nuevo)
        -NodoArbol* eliminarDelArbol(NodoArbol* nodo, cedula) (nuevo)
        -NodoArbol* rotarDerecha(NodoArbol* nodo) (nuevo)
        -NodoArbol* rotarIzquierda(NodoArbol* nodo) (nuevo)
        -NodoArbol* balancear(NodoArbol* nodo) (nuevo)
        -int altura(NodoArbol* nodo) (nuevo)
        -void actualizarAltura(NodoArbol* nodo) (nuevo)
        -int factorBalance(NodoArbol* nodo) (nuevo)
        -bool validarDocente(cedula) (nuevo)
        -RegistroAsistencia* buscarUltimoDelDia(cedula, fecha) (nuevo)
        -bool crearFeriadosPorDefecto() (nuevo)
        -void liberarArbol(NodoArbol* nodo) (nuevo)
        -void insertarEnHash(RegistroAsistencia* registro) (nuevo)
        -void eliminarDelHash(RegistroAsistencia* registro) (nuevo)
        -void liberarHash() (nuevo)
        -void liberarConsulta() (nuevo)
        -RegistroAsistencia* buscarRegistroActivo(cedula, fecha) (nuevo)
        +bool agregarArista(origen, destino, minutos) (nuevo)
        -Vertice* ubicarVertice(nombre) (nuevo)
        -Vertice* agregarVertice(nombre, x, y) (nuevo)
        -bool crearCampusPorDefecto() (nuevo)
        -bool procesarLineaCampus(linea) (nuevo)
        -void liberarGrafo() (nuevo)
    }

    class Docente {
        -string cedula_
        -string nombres_
        -string apellidos_
        +getCedula() string
    }

    class Curso {
        -string nrc_
        -string materia_
        -string cedulaDocente_
        -string bloque_ (nuevo)
        -ListaDoble~Horario~ horarios_
        +getBloque() string
        +setBloque(string) (nuevo)
    }

    class Horario {
        -int dia_ 1 lunes a 5 viernes
        -int franja_
    }

    class RegistroAsistencia {
        -string fecha_
        -string nrc_
        -string cedulaDocente_
        -int franja_
        -int ingreso_
        -int salida_
        -bool activo_ (nuevo)
        +isActivo() bool
        +setActivo(bool) (nuevo)
        +esSinSalida() bool
    }

    class NodoArbol {
        -Docente* docente
        -NodoArbol* izquierdo
        -NodoArbol* derecho
        -int altura
        +NodoArbol(Docente* docente)
        +getters y setters
    }

    class NodoHash {
        -RegistroAsistencia* registro
        -NodoHash* siguiente
        +NodoHash(RegistroAsistencia* registro, NodoHash* siguiente)
        +getters y setters
    }

    class Vertice {
        -string nombre
        -double x
        -double y
        -Arista* aristas
        -Vertice* siguiente
        -int distancia
        -Vertice* anterior
        -bool visitado
        +Vertice(string nombre, double x, double y)
        +getters y setters
    }

    class Arista {
        -Vertice* destino
        -int minutos
        -Arista* siguiente
        +Arista(Vertice* destino, int minutos, Arista* siguiente)
        +getters y setters
    }

    class ListaDoble~T~ {
        -Nodo~T~* cabeza
        -Nodo~T~* cola
        -size_t tamanio
    }

    class Utilidades {
        <<namespace>>
        +MINUTOS_TOLERANCIA = 10 (nuevo)
        +TAMANIO_HASH = 31 (nuevo)
        +INFINITO = 1000000 (nuevo)
        +VERTICE_ORIGEN = DCCO (nuevo)
        +ahora(fecha, minutos, diaSemana)
        +fechaAEntero(fecha) int (nuevo)
        +USAR_COLORES, COLOR_VERDE, COLOR_ROJO, COLOR_CIAN (nuevo)
        +activarColores() bool (nuevo)
        +colorear(texto, color) string (nuevo)
        +limpiarPantalla() (nuevo)
    }

    class Graficos {
        <<namespace>>
        +mostrarArbol(NodoArbol* raiz, int cantidad, int altura, string cedulaBuscada) (nuevo)
        +mostrarGrafo(Vertice* vertices, string origen, string destino, string ruta) (nuevo)
    }

    Menu *-- Sistema : contiene
    Sistema *-- ListaDoble~T~ : docentes, cursos, registros, feriados
    ListaDoble~T~ o-- Docente
    ListaDoble~T~ o-- Curso
    ListaDoble~T~ o-- RegistroAsistencia
    Curso *-- Horario : horarios_

    Sistema *-- NodoArbol : raizArbol (crea y libera)
    NodoArbol --> NodoArbol : izquierdo / derecho
    NodoArbol ..> Docente : apunta (no es duenio)

    Sistema *-- NodoHash : tablaHash[31] y consulta
    NodoHash --> NodoHash : siguiente (encadenamiento)
    NodoHash ..> RegistroAsistencia : apunta (no es duenio)

    Sistema *-- Vertice : vertices (crea y libera)
    Vertice --> Vertice : siguiente / anterior
    Vertice *-- Arista : aristas
    Arista --> Arista : siguiente
    Arista ..> Vertice : destino
    Curso ..> Vertice : bloque (nombre)

    Menu ..> Graficos : usa
    Graficos ..> NodoArbol : lee
    Graficos ..> Vertice : lee
    Sistema ..> Utilidades : usa
```

## Propiedad de la memoria (quien hace `delete`)

| Dato | Lo crea | Lo libera | Nota |
|---|---|---|---|
| `Docente`, `Curso`, `RegistroAsistencia` | `Sistema` con `new` | su `ListaDoble` | igual que en el primer parcial |
| `NodoArbol` | `insertarEnArbol` | `eliminarDelArbol` / `liberarArbol` | **no** borra al `Docente` |
| `NodoHash` (cubetas) | `insertarEnHash` | `eliminarDelHash` / `liberarHash` | **no** borra el `RegistroAsistencia` |
| Bloque de cubetas `NodoHash*[31]` | constructor de `Sistema` | `delete[]` en el destructor | unica excepcion de la regla 2 |
| `NodoHash` (resultado de consulta) | `consultarAsistencia` | `liberarConsulta` | copia de punteros, no de registros |
| `Vertice`, `Arista` | `cargarCampus` | `liberarGrafo` | |

El destructor `~Sistema()` llama a `liberarArbol(raizArbol)`, `liberarHash()`,
`liberarConsulta()` y `liberarGrafo()`; las listas se liberan solas. Primero se
liberan el arbol y el hash (que solo apuntan) y despues las listas (que son
duenias de los datos), para no liberar nada dos veces.

## Archivos de datos

```text
datos_asistencia.txt
  D|cedula|nombres|apellidos
  C|nrc|materia|cedulaDocente (o '-')|bloque (o '-')        <- bloque nuevo (opcional al leer)
  H|nrc|dia(1-5)|franja(1-7)                                <- ahora 1 a 5
  R|fecha|nrc|cedula|franja|ingreso|salida|estado|activo    <- activo nuevo (1/0, opcional al leer)

feriados.txt
  dd/mm|Nombre            todos los anios
  dd/mm/aaaa|Nombre       solo ese anio

campus.txt
  N|Nombre|x|y            vertice (x, y entre 0 y 1)
  A|Origen|Destino|min    arista no dirigida
```

Al leer archivos viejos: una linea `C` sin bloque queda con bloque vacio, y una
linea `R` sin el campo `activo` queda activa solo si tiene ingreso y no tiene
salida (luego `cerrarRegistrosVencidos` la cierra como SIN SALIDA si ya paso).
