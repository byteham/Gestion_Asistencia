/***********************************************************************
 * Module:  Sistema.h
 * Author:  Usuario
 * Purpose: Declaration of the class Sistema
 ***********************************************************************/

#if !defined(__Asistencia_Sistema_h)
#define __Asistencia_Sistema_h

#include <string>
#include "Entidades.h"
#include "ListaDoble.h"

// Logica del sistema y persistencia en un archivo .txt. No imprime ni lee del
// teclado: eso lo hace Menu.
// Cada operacion devuelve true/false y deja en getMensaje() el texto para
// mostrar al usuario.
// El dia es un entero (0 = domingo, 1 = lunes ... 6 = sabado) y la hora se
// recibe en minutos, para poder probarlo en cualquier momento. Las clases son
// de lunes a viernes (los horarios usan los dias 1 a 5).
// Todas las validaciones de fecha y hora (fin de semana, feriados, tolerancia
// de salida) estan aqui, asi valen igual con la hora real y con la simulada.
//
// Formato del archivo (una linea por dato, campos separados por '|'):
//   D|cedula|nombres|apellidos                                  docente
//   C|nrc|materia|cedulaDocente|bloque  ('-' si no tiene; el bloque es opcional en archivos viejos)
//   H|nrc|dia(1-5)|franja(1-7)                                  horario de un curso
//   R|fecha|nrc|cedula|franja|ingreso|salida|estado|activo      asistencia (minutos, '-' si no hay;
//                                                               activo 1/0, opcional en archivos viejos)
//
// Archivo de feriados (feriados.txt), una linea por feriado:
//   dd/mm|Nombre          se repite todos los anios
//   dd/mm/aaaa|Nombre     solo ese anio
//
// Archivo del campus (campus.txt), grafo no dirigido con pesos en minutos:
//   N|Nombre|x|y          vertice (x, y entre 0 y 1: posicion relativa en la ventana)
//   A|Origen|Destino|min  camino entre dos vertices (crea una arista en cada sentido)
// Al cargar, cada linea pasa por las mismas validaciones que el menu: una
// linea invalida se ignora y se avisa, pero el programa nunca se cae.
//
// Arbol binario de busqueda (AVL) de docentes por cedula (solo para BUSCAR):
// raizArbol apunta a objetos NodoArbol creados con new. Cada nodo apunta a un
// Docente de la lista "docentes" (no es dueno). obtenerDocente busca en el arbol.
//
// Tabla hash de asistencia por cedula (para CONSULTAS): tablaHash es un bloque
// dinamico de TAMANIO_HASH punteros (new NodoHash*[31]); cada cubeta es una cadena
// de NodoHash que apuntan a los RegistroAsistencia de la lista "registros".
//
// Grafo del campus: "vertices" es una lista enlazada de Vertice (con "siguiente");
// cada Vertice tiene su lista de Arista. Dijkstra se calcula a mano desde el DCCO.
class Sistema
{
public:
   explicit Sistema(const std::string& ruta, const std::string& rutaFeriados = "feriados.txt",
                    const std::string& rutaCampus = "campus.txt");
   ~Sistema();                                    // libera arbol, hash y grafo (las listas se liberan solas)
   // No se copia: dos sistemas liberarian los mismos nodos.
   Sistema(const Sistema&) = delete;
   Sistema& operator=(const Sistema&) = delete;

   // --- Administrador ---
   bool registrarDocente(const std::string& cedula, const std::string& nombres, const std::string& apellidos);
   bool modificarDocente(const std::string& cedula, const std::string& nombres, const std::string& apellidos);
   bool crearCurso(const std::string& nrc, const std::string& materia);
   bool modificarCurso(const std::string& nrc, const std::string& materia, const std::string& bloque);
   bool asignarBloque(const std::string& nrc, const std::string& bloque);   // "" quita el bloque
   bool asignarDocente(const std::string& nrc, const std::string& cedula);
   bool agregarHorario(const std::string& nrc, int dia, int franja);
   bool eliminarDocente(const std::string& cedula);   // sus cursos quedan sin docente y se borran sus registros
   bool eliminarCurso(const std::string& nrc);        // se borran sus horarios y sus registros

   // Cuentan lo que se perderia al eliminar (el Menu lo muestra antes de pedir confirmacion).
   int contarCursosDeDocente(const std::string& cedula) const;
   int contarRegistrosDeDocente(const std::string& cedula) const;
   int contarRegistrosDeCurso(const std::string& nrc) const;

   // --- Docente ---
   bool registrarIngreso(const std::string& cedula, int dia, int minutos, const std::string& fecha);
   bool registrarSalida(const std::string& cedula, int dia, int minutos, const std::string& fecha);
   // Cierra como SIN SALIDA (activo = false) los registros activos cuya tolerancia de
   // salida (fin + 10 min) ya paso. Devuelve cuantos cerro.
   int cerrarRegistrosVencidos(const std::string& fecha, int minutos);

   // --- Fecha: fines de semana y feriados ---
   int cargarFeriados();     // lee feriados.txt (lo crea con los de Ecuador si no existe); devuelve cuantos cargo
   bool esFeriado(const std::string& fecha, std::string& nombre) const;
   bool validarDiaLaborable(const std::string& fecha, int diaSemana);   // false si es sabado, domingo o feriado

   // --- Arbol binario de busqueda de docentes (BUSCAR) ---
   // Busca por cedula desde la raiz; en "comparaciones" deja cuantos nodos reviso.
   const Docente* buscarEnArbol(const std::string& cedula, int& comparaciones) const;
   std::string caminoEnArbol(const std::string& cedula) const;   // "1710034065 -> 0912345675"
   int alturaArbol(const NodoArbol* nodo) const;                 // altura real (recursiva), 0 si vacio
   int contarNodosArbol(const NodoArbol* nodo) const;
   const NodoArbol* getRaizArbol() const { return raizArbol; }   // solo lectura (para Graficos y Menu)

   // --- Tabla hash de asistencia por cedula (CONSULTAS) ---
   int funcionHash(const std::string& cedula) const;            // indice de 0 a TAMANIO_HASH - 1
   // Registros de la cedula (opcional: solo entre "desde" y "hasta", dd/mm/aaaa; vacio = sin limite).
   // El resultado queda en getConsulta() y los contadores; false si la cedula no es valida o no existe.
   bool consultarAsistencia(const std::string& cedula, const std::string& desde = "",
                            const std::string& hasta = "");
   const NodoHash* getConsulta() const { return consulta; }     // resultado, del mas antiguo al mas reciente
   int getConsultaTotal() const { return consultaTotal; }
   int getConsultaPuntuales() const { return consultaPuntuales; }
   int getConsultaAtrasos() const { return consultaAtrasos; }
   int getConsultaAusencias() const { return consultaAusencias; }
   int getConsultaSinSalida() const { return consultaSinSalida; }
   double getPorcentajePuntualidad() const;
   const NodoHash* getCubeta(int indice) const;                 // primer nodo de la cubeta (o nullptr)
   int contarEnCubeta(int indice) const;                        // cantidad de registros en la cubeta
   int contarColisiones(int indice) const;                      // cedulas distintas en la cubeta - 1
   std::string cedulasEnCubeta(int indice) const;               // "1710034065(3) 0912345675(1)"

   // --- Grafo del campus y rutas (Dijkstra) ---
   int cargarCampus();       // lee campus.txt (lo crea si no existe); devuelve cuantos vertices cargo, -1 si falla
   const Vertice* buscarVertice(const std::string& nombre) const;
   bool agregarArista(const std::string& origen, const std::string& destino, int minutos);
   bool dijkstra(const std::string& origen);           // deja distancia y anterior en cada vertice
   std::string caminoA(const std::string& destino) const;   // "DCCO -> Bloque B -> Bloque D: 7 min" o ""
   // Busca la proxima clase del docente desde ese dia y hora, y calcula la ruta desde el DCCO
   // hasta su bloque. El texto queda en getMensaje() y el bloque destino por referencia.
   bool rutaProximaClase(const std::string& cedula, int dia, int minutos, std::string& bloque);
   int contarVertices() const;
   int contarAristas() const;                          // caminos (cada uno cuenta una vez)
   const Vertice* getVertices() const { return vertices; }   // solo lectura (para Graficos y Menu)
   const std::string& getRutaCampus() const { return rutaCampus; }

   // --- Archivo ---
   int cargar();        // -1 si el archivo no existe; si no, cantidad de lineas ignoradas
   bool guardar();      // si falla, el motivo queda en getMensaje()
   bool formatear();    // vacia todo y borra el archivo; true si el archivo se pudo borrar

   // --- Consultas ---
   const std::string& getMensaje() const { return mensaje; }
   const std::string& getRuta() const { return ruta; }
   const std::string& getRutaFeriados() const { return rutaFeriados; }
   const ListaDoble<std::string>& getFeriados() const { return feriados; }   // lineas "dd/mm|Nombre"
   const Docente* obtenerDocente(const std::string& cedula) const;
   const Curso* obtenerCurso(const std::string& nrc) const;
   const ListaDoble<Docente>& getDocentes() const { return docentes; }
   const ListaDoble<Curso>& getCursos() const { return cursos; }
   const ListaDoble<RegistroAsistencia>& getRegistros() const { return registros; }
   const ListaDoble<std::string>& getAvisos() const { return avisos; }   // primeras lineas rechazadas al cargar

private:
   std::string ruta;                            // nombre del archivo de datos
   std::string rutaFeriados;                    // nombre del archivo de feriados
   std::string rutaCampus;                      // nombre del archivo del campus
   std::string mensaje;                         // ultimo mensaje (exito o error)
   ListaDoble<Docente> docentes;
   ListaDoble<Curso> cursos;
   ListaDoble<RegistroAsistencia> registros;
   ListaDoble<std::string> avisos;
   ListaDoble<std::string> feriados;            // cada linea valida de feriados.txt: "25/12|Navidad"
   NodoArbol* raizArbol;                        // raiz del arbol AVL de docentes (nullptr si esta vacio)
   NodoHash** tablaHash;                        // TAMANIO_HASH cubetas creadas con new[] (unica excepcion)
   NodoHash* consulta;                          // resultado de la ultima consulta (copias de punteros)
   int consultaTotal;
   int consultaPuntuales;
   int consultaAtrasos;
   int consultaAusencias;
   int consultaSinSalida;
   Vertice* vertices;                           // primer vertice de la lista del grafo
   std::string origenDijkstra;                  // origen del ultimo Dijkstra ("" si no se calculo)

   // Guardan el mensaje y devuelven false / true, para escribir "return fallo(...)" en una linea.
   bool fallo(const std::string& texto) { mensaje = texto; return false; }
   bool exito(const std::string& texto) { mensaje = texto; return true; }

   Nodo<Docente>* buscarNodoDocente(const std::string& cedula) const;
   Nodo<Curso>* buscarNodoCurso(const std::string& nrc) const;
   Curso* buscarCurso(const std::string& nrc) const;
   int borrarRegistrosDeDocente(const std::string& cedula);
   int borrarRegistrosDeCurso(const std::string& nrc);
   RegistroAsistencia* buscarRegistro(const std::string& fecha, const std::string& nrc, int franja) const;
   const Curso* cursoEnConflicto(const std::string& cedula, int dia, int franja,
                                 const std::string& nrcExcluido) const;
   std::string mensajeCruce(const std::string& cedula, const Curso& otro, int dia, int franja) const;
   bool validarDocente(const std::string& cedula);
   Curso* ubicarClase(const std::string& cedula, int dia, int minutos, int& franja);
   RegistroAsistencia* buscarRegistroActivo(const std::string& cedula, const std::string& fecha) const;
   RegistroAsistencia* buscarUltimoDelDia(const std::string& cedula, const std::string& fecha) const;
   bool crearFeriadosPorDefecto();
   bool cargarRegistro(const std::string& fecha, const std::string& nrc, const std::string& cedula,
                       int franja, int ingreso, int salida, bool activo);
   bool procesarLinea(const std::string& linea);

   // Arbol AVL: metodos recursivos. Insertar y eliminar devuelven la nueva raiz del subarbol.
   Docente* buscarEnArbol(const NodoArbol* nodo, const std::string& cedula, int& comparaciones) const;
   NodoArbol* insertarEnArbol(NodoArbol* nodo, Docente* docente);
   NodoArbol* eliminarDelArbol(NodoArbol* nodo, const std::string& cedula);
   void liberarArbol(NodoArbol* nodo);
   int altura(const NodoArbol* nodo) const;               // altura guardada en el nodo (0 si es nullptr)
   void actualizarAltura(NodoArbol* nodo);
   int factorBalance(const NodoArbol* nodo) const;        // altura izquierda - altura derecha
   NodoArbol* rotarDerecha(NodoArbol* nodo);
   NodoArbol* rotarIzquierda(NodoArbol* nodo);
   NodoArbol* balancear(NodoArbol* nodo);

   // Tabla hash
   void insertarEnHash(RegistroAsistencia* registro);
   void eliminarDelHash(const RegistroAsistencia* registro);
   void liberarHash();               // borra los NodoHash de todas las cubetas (no los registros)
   void liberarConsulta();           // borra la cadena del resultado y pone los contadores en 0

   // Grafo
   Vertice* ubicarVertice(const std::string& nombre) const;     // como buscarVertice pero modificable
   Vertice* agregarVertice(const std::string& nombre, double x, double y);
   bool crearCampusPorDefecto();
   bool procesarLineaCampus(const std::string& linea);
   void liberarGrafo();              // borra todas las aristas y vertices
};

#endif
