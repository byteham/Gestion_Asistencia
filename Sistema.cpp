/***********************************************************************
 * Module:  Sistema.cpp
 * Author:  Usuario
 * Purpose: Implementation of the class Sistema
 ***********************************************************************/

#include "Sistema.h"
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <sstream>

using namespace Utilidades;

// Funciones auxiliares privadas de este archivo.
namespace {

// Convierte un texto de hasta 6 digitos en entero. false si no es un numero valido.
bool leerEntero(const std::string& texto, int& valor) {
   if (texto.size() > 6 || !soloNumeros(texto)) return false;
   valor = std::stoi(texto);
   return true;
}

// Lee minutos del archivo. "-" significa "sin registrar" (-1). El maximo es 1439 (23:59).
bool leerMinutos(const std::string& texto, int& valor) {
   if (texto == "-") {
      valor = -1;
      return true;
   }
   return leerEntero(texto, valor) && valor <= 1439;
}

// Lee un decimal entre 0 y 1 (coordenada relativa del campus, por ejemplo "0.35").
bool leerCoordenada(const std::string& texto, double& valor) {
   if (texto.empty() || texto.size() > 10) return false;
   std::istringstream entrada(texto);
   entrada >> valor;
   return !entrada.fail() && entrada.eof() && valor >= 0.0 && valor <= 1.0;
}

// Escribe minutos en el archivo; si no hay hora escribe "-".
void escribirMinutos(std::ostream& salida, int minutos) {
   if (minutos < 0) salida << '-';
   else salida << minutos;
}

// true si el registro es de ese docente o de ese NRC. Un texto vacio significa "no buscar por
// ese dato"; si los dos estan vacios no coincide ninguno (asi nunca se borra todo por error).
bool coincide(const RegistroAsistencia* registro, const std::string& cedula, const std::string& nrc) {
   if (cedula.empty() && nrc.empty()) return false;
   return (cedula.empty() || registro->getCedulaDocente() == cedula) && (nrc.empty() || registro->getNrc() == nrc);
}

}  // namespace

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::Sistema(r, rf, rc)
// Purpose:    Implementation of Sistema::Sistema()
// Parameters:
// - r
// - rf
// - rc
// Return:     
////////////////////////////////////////////////////////////////////////
// Guarda los nombres de los tres archivos y deja todas las estructuras vacias. Todavia no
// lee nada: eso lo hacen cargar, cargarFeriados y cargarCampus.
Sistema::Sistema(const std::string& r, const std::string& rf, const std::string& rc)
   : ruta(r), rutaFeriados(rf), rutaCampus(rc), simulando(false), revisionMinutos(0), raizArbol(nullptr), tablaHash(nullptr), consulta(nullptr),
     consultaTotal(0), consultaPuntuales(0), consultaAtrasos(0), consultaAusencias(0), consultaSinSalida(0),
     vertices(nullptr) {
   // Cubetas de la tabla hash: un bloque dinamico de punteros, todos vacios al inicio.
   tablaHash = new NodoHash*[TAMANIO_HASH];
   for (int i = 0; i < TAMANIO_HASH; ++i) tablaHash[i] = nullptr;
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::~Sistema()
// Purpose:    Implementation of Sistema::~Sistema()
// Return:     
////////////////////////////////////////////////////////////////////////
// Libera todo lo creado con new que no pertenece a una lista: el resultado de la
// consulta, los nodos de la tabla hash, el bloque de cubetas, los nodos del arbol
// y los vertices y aristas del grafo.
// Se libera antes que las listas: estos nodos solo apuntan a docentes y registros,
// no los borran (de eso se encargan las listas al destruirse).
Sistema::~Sistema() {
   liberarConsulta();
   liberarHash();
   delete[] tablaHash;               // el bloque de cubetas se creo con new[]
   tablaHash = nullptr;
   liberarArbol(raizArbol);
   raizArbol = nullptr;
   liberarGrafo();
}

// ---------------------------------------------------------------- consultas

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::buscarNodoDocente(cedula)
// Purpose:    Implementation of Sistema::buscarNodoDocente()
// Parameters:
// - cedula
// Return:     Nodo<Docente>*
////////////////////////////////////////////////////////////////////////
// BUSCAR: recorre la lista de docentes y devuelve el nodo que tiene esa cedula (nullptr si no existe).
// Se devuelve el nodo (no solo el docente) porque para eliminar hace falta el nodo.
Nodo<Docente>* Sistema::buscarNodoDocente(const std::string& cedula) const {
   for (Nodo<Docente>* n = docentes.getCabeza(); n != nullptr; n = n->siguiente)
      if (n->dato->getCedula() == cedula) return n;
   return nullptr;
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::buscarNodoCurso(nrc)
// Purpose:    Implementation of Sistema::buscarNodoCurso()
// Parameters:
// - nrc
// Return:     Nodo<Curso>*
////////////////////////////////////////////////////////////////////////
// BUSCAR: recorre la lista de cursos y devuelve el nodo que tiene ese NRC (nullptr si no existe).
Nodo<Curso>* Sistema::buscarNodoCurso(const std::string& nrc) const {
   for (Nodo<Curso>* n = cursos.getCabeza(); n != nullptr; n = n->siguiente)
      if (n->dato->getNrc() == nrc) return n;
   return nullptr;
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::obtenerDocente(cedula)
// Purpose:    Implementation of Sistema::obtenerDocente()
// Parameters:
// - cedula
// Return:     const Docente*
////////////////////////////////////////////////////////////////////////
// Busca un docente por cedula en el ARBOL binario de busqueda (ya no recorre la lista).
// Asi cada ingreso, salida, asignacion y validacion usa el arbol. nullptr si no existe.
const Docente* Sistema::obtenerDocente(const std::string& cedula) const {
   int comparaciones = 0;
   return buscarEnArbol(cedula, comparaciones);
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::buscarCurso(nrc)
// Purpose:    Implementation of Sistema::buscarCurso()
// Parameters:
// - nrc
// Return:     Curso*
////////////////////////////////////////////////////////////////////////
// Busca un curso por NRC recorriendo la lista. nullptr si no existe.
Curso* Sistema::buscarCurso(const std::string& nrc) const {
   Nodo<Curso>* nodo = buscarNodoCurso(nrc);
   return nodo != nullptr ? nodo->dato : nullptr;
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::obtenerCurso(nrc)
// Purpose:    Implementation of Sistema::obtenerCurso()
// Parameters:
// - nrc
// Return:     const Curso*
////////////////////////////////////////////////////////////////////////
// Version de solo lectura de buscarCurso, para usar desde Menu.
const Curso* Sistema::obtenerCurso(const std::string& nrc) const { return buscarCurso(nrc); }

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::buscarRegistro(fecha, nrc, franja)
// Purpose:    Implementation of Sistema::buscarRegistro()
// Parameters:
// - fecha
// - nrc
// - franja
// Return:     RegistroAsistencia*
////////////////////////////////////////////////////////////////////////
// Busca el registro de asistencia de un NRC en una fecha y franja. nullptr si no hay.
RegistroAsistencia* Sistema::buscarRegistro(const std::string& fecha, const std::string& nrc, int franja) const {
   for (Nodo<RegistroAsistencia>* n = registros.getCabeza(); n != nullptr; n = n->siguiente) {
      const RegistroAsistencia* r = n->dato;
      if (r->getFranja() == franja && r->getFecha() == fecha && r->getNrc() == nrc) return n->dato;
   }
   return nullptr;
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::cursoEnConflicto(cedula, dia, franja, nrcExcluido)
// Purpose:    Implementation of Sistema::cursoEnConflicto()
// Parameters:
// - cedula
// - dia
// - franja
// - nrcExcluido
// Return:     const Curso*
////////////////////////////////////////////////////////////////////////
// Curso (distinto de nrcExcluido) del mismo docente que ya tiene clase en ese dia y franja.
// Sirve para detectar cruces de horario y, con nrcExcluido vacio, para saber que clase
// tiene el docente en ese momento (rutaProximaClase).
const Curso* Sistema::cursoEnConflicto(const std::string& cedula, int dia, int franja,
                                       const std::string& nrcExcluido) const {
   for (Nodo<Curso>* n = cursos.getCabeza(); n != nullptr; n = n->siguiente) {
      const Curso* c = n->dato;
      if (c->getCedulaDocente() == cedula && c->getNrc() != nrcExcluido && c->tieneHorario(dia, franja))
         return c;
   }
   return nullptr;
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::mensajeCruce(cedula, otro, dia, franja)
// Purpose:    Implementation of Sistema::mensajeCruce()
// Parameters:
// - cedula
// - otro
// - dia
// - franja
// Return:     std::string
////////////////////////////////////////////////////////////////////////
// Arma el texto de error cuando hay un cruce de horarios.
std::string Sistema::mensajeCruce(const std::string& cedula, const Curso& otro, int dia, int franja) const {
   const Docente* d = obtenerDocente(cedula);
   return "Cruce de horarios: " + (d != nullptr ? d->nombreCompleto() : cedula) + " ya dicta el NRC " +
          otro.getNrc() + " el " + nombreDia(dia) + " de " + textoFranja(franja) + ".";
}

// ---------------------------------------------------------------- administrador

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::registrarDocente(cedula, nombres, apellidos)
// Purpose:    Implementation of Sistema::registrarDocente()
// Parameters:
// - cedula
// - nombres
// - apellidos
// Return:     bool
////////////////////////////////////////////////////////////////////////
// Valida los datos uno por uno (cada error tiene su mensaje) y, si todo esta bien,
// crea el docente con new y lo agrega a la lista.
bool Sistema::registrarDocente(const std::string& cedula, const std::string& nombres,
                               const std::string& apellidos) {
   std::string motivo = motivoCedulaInvalida(cedula);
   if (!motivo.empty()) return fallo(motivo);
   motivo = motivoTextoInvalido(nombres, "Nombres", MAX_NOMBRE, "Carlos");
   if (!motivo.empty()) return fallo(motivo);
   motivo = motivoTextoInvalido(apellidos, "Apellidos", MAX_NOMBRE, "Mendoza");
   if (!motivo.empty()) return fallo(motivo);
   if (obtenerDocente(cedula) != nullptr) return fallo("Ya existe un docente registrado con la cedula " + cedula + ". Ingrese otra cedula.");

   // El docente vive en la lista (es su duenia); el arbol solo guarda un puntero a el.
   Docente* docente = docentes.insertarFinal(new Docente(cedula, nombres, apellidos));
   raizArbol = insertarEnArbol(raizArbol, docente);
   return exito("Docente registrado correctamente.");
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::crearCurso(nrc, materia)
// Purpose:    Implementation of Sistema::crearCurso()
// Parameters:
// - nrc
// - materia
// Return:     bool
////////////////////////////////////////////////////////////////////////
// Valida el NRC y la materia, comprueba que el NRC no exista y crea el curso.
bool Sistema::crearCurso(const std::string& nrc, const std::string& materia) {
   std::string motivo = motivoNrcInvalido(nrc);
   if (!motivo.empty()) return fallo(motivo);
   motivo = motivoTextoInvalido(materia, "Materia", MAX_MATERIA, "Estructura de Datos");
   if (!motivo.empty()) return fallo(motivo);
   if (obtenerCurso(nrc) != nullptr) return fallo("Ya existe un curso con el NRC " + nrc + ". Ingrese otro NRC.");

   cursos.insertarFinal(new Curso(nrc, materia));
   return exito("Curso creado: NRC " + nrc + " - " + materia + ". Aun sin docente asignado.");
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::asignarBloque(nrc, bloque)
// Purpose:    Implementation of Sistema::asignarBloque()
// Parameters:
// - nrc
// - bloque
// Return:     bool
////////////////////////////////////////////////////////////////////////
// Asigna el bloque del campus donde se dicta el curso. El bloque debe ser un vertice
// del grafo (asi luego se puede calcular la ruta). Un bloque vacio quita el bloque.
bool Sistema::asignarBloque(const std::string& nrc, const std::string& bloque) {
   Curso* curso = buscarCurso(nrc);
   if (curso == nullptr) return fallo("No existe un curso con el NRC " + nrc + ". Ingrese un NRC registrado.");
   if (!bloque.empty() && ubicarVertice(bloque) == nullptr)
      return fallo("El bloque \"" + bloque + "\" no existe en el mapa del campus (" + rutaCampus + ").");
   curso->setBloque(bloque);
   return exito(bloque.empty() ? "El NRC " + nrc + " quedo sin bloque." : "NRC " + nrc + " asignado al " + bloque + ".");
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::asignarDocente(nrc, cedula)
// Purpose:    Implementation of Sistema::asignarDocente()
// Parameters:
// - nrc
// - cedula
// Return:     bool
////////////////////////////////////////////////////////////////////////
// Asigna un docente a un curso, siempre que el docente no tenga otro curso
// en alguno de los mismos dias y franjas (cruce de horarios).
bool Sistema::asignarDocente(const std::string& nrc, const std::string& cedula) {
   Curso* curso = buscarCurso(nrc);
   if (curso == nullptr) return fallo("No existe un curso con el NRC " + nrc + ". Ingrese un NRC registrado o creelo primero en Gestion de NRC.");
   const Docente* docente = obtenerDocente(cedula);
   if (docente == nullptr) return fallo("No existe un docente con la cedula " + cedula + ". Ingrese una cedula registrada o registrelo primero en Gestion de docentes.");
   if (curso->getCedulaDocente() == cedula) return fallo("Ese docente ya esta asignado a este NRC.");

   // Se revisa cada horario que ya tiene el curso contra los otros cursos del docente.
   for (Nodo<Horario>* n = curso->getHorarios().getCabeza(); n != nullptr; n = n->siguiente) {
      int dia = n->dato->getDia();
      int franja = n->dato->getFranja();
      const Curso* otro = cursoEnConflicto(cedula, dia, franja, nrc);
      if (otro != nullptr) return fallo(mensajeCruce(cedula, *otro, dia, franja));
   }

   curso->asignarDocente(cedula);
   return exito("Docente " + docente->nombreCompleto() + " asignado al NRC " + nrc + ".");
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::agregarHorario(nrc, dia, franja)
// Purpose:    Implementation of Sistema::agregarHorario()
// Parameters:
// - nrc
// - dia
// - franja
// Return:     bool
////////////////////////////////////////////////////////////////////////
// Agrega un dia y franja a un curso. Valida el dia, la franja, que no este repetido
// y que no choque con otro curso del mismo docente.
bool Sistema::agregarHorario(const std::string& nrc, int dia, int franja) {
   Curso* curso = buscarCurso(nrc);
   if (curso == nullptr) return fallo("No existe un curso con el NRC " + nrc + ". Ingrese un NRC registrado o creelo primero en Gestion de NRC.");
   if (dia < 1 || dia > 5)
      return fallo("El dia debe estar entre 1 (Lunes) y 5 (Viernes): no hay clases los fines de semana. Se recibio " +
                   std::to_string(dia) + ".");
   if (!franjaValida(franja)) return fallo("La franja debe estar entre 1 y 7 y se recibio " + std::to_string(franja) + ".");
   if (curso->tieneHorario(dia, franja)) return fallo("Ese curso ya tiene asignado ese dia y esa franja.");

   // Solo hay que revisar cruces si el curso ya tiene docente.
   if (curso->tieneDocente()) {
      const Curso* otro = cursoEnConflicto(curso->getCedulaDocente(), dia, franja, nrc);
      if (otro != nullptr) return fallo(mensajeCruce(curso->getCedulaDocente(), *otro, dia, franja));
   }

   curso->agregarHorario(dia, franja);
   return exito("Sin cruces. Horario agregado: " + nombreDia(dia) + " " + textoFranja(franja));
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::contarCursosDeDocente(cedula)
// Purpose:    Implementation of Sistema::contarCursosDeDocente()
// Parameters:
// - cedula
// Return:     int
////////////////////////////////////////////////////////////////////////
// Cuantos cursos tiene asignados el docente.
int Sistema::contarCursosDeDocente(const std::string& cedula) const {
   int cantidad = 0;
   for (Nodo<Curso>* n = cursos.getCabeza(); n != nullptr; n = n->siguiente)
      if (n->dato->getCedulaDocente() == cedula) ++cantidad;
   return cantidad;
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::contarRegistros(cedula, nrc)
// Purpose:    Implementation of Sistema::contarRegistros()
// Parameters:
// - cedula
// - nrc
// Return:     int
////////////////////////////////////////////////////////////////////////
// Cuenta los registros de un docente (cedula, "") o de un NRC ("", nrc), para avisar cuantos
// se perderian al eliminarlo.
int Sistema::contarRegistros(const std::string& cedula, const std::string& nrc) const {
   int cantidad = 0;
   for (Nodo<RegistroAsistencia>* n = registros.getCabeza(); n != nullptr; n = n->siguiente)
      if (coincide(n->dato, cedula, nrc)) ++cantidad;
   return cantidad;
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::borrarRegistros(cedula, nrc)
// Purpose:    Implementation of Sistema::borrarRegistros()
// Parameters:
// - cedula
// - nrc
// Return:     int
////////////////////////////////////////////////////////////////////////
// Borra los registros de un docente (cedula, "") o de un NRC ("", nrc). Guarda el nodo
// siguiente antes de eliminar, porque el nodo actual deja de existir. Devuelve cuantos borro.
int Sistema::borrarRegistros(const std::string& cedula, const std::string& nrc) {
   int borrados = 0;
   Nodo<RegistroAsistencia>* n = registros.getCabeza();
   while (n != nullptr) {
      Nodo<RegistroAsistencia>* siguiente = n->siguiente;
      if (coincide(n->dato, cedula, nrc)) {
         eliminarDelHash(n->dato);        // primero del hash (solo apunta), luego de la lista (libera)
         registros.eliminar(n);
         ++borrados;
      }
      n = siguiente;
   }
   return borrados;
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::eliminarDocente(cedula)
// Purpose:    Implementation of Sistema::eliminarDocente()
// Parameters:
// - cedula
// Return:     bool
////////////////////////////////////////////////////////////////////////
// ELIMINAR: borra al docente. Sus cursos quedan sin docente (siguen existiendo con sus
// horarios) y se borran sus registros de asistencia, para no dejar datos huerfanos.
bool Sistema::eliminarDocente(const std::string& cedula) {
   std::string motivo = motivoCedulaInvalida(cedula);
   if (!motivo.empty()) return fallo(motivo);
   Nodo<Docente>* nodo = buscarNodoDocente(cedula);
   if (nodo == nullptr)
      return fallo("No existe un docente con la cedula " + cedula + ". Ingrese una cedula registrada.");

   const std::string nombre = nodo->dato->nombreCompleto();     // se copia antes de borrar el nodo
   int cursosSinDocente = 0;
   for (Nodo<Curso>* n = cursos.getCabeza(); n != nullptr; n = n->siguiente) {
      if (n->dato->getCedulaDocente() == cedula) {
         n->dato->asignarDocente("");       // cadena vacia = curso sin docente
         ++cursosSinDocente;
      }
   }
   int registrosBorrados = borrarRegistros(cedula, "");
   // Primero se quita del arbol (que solo apunta) y despues de la lista (que libera al docente).
   raizArbol = eliminarDelArbol(raizArbol, cedula);
   docentes.eliminar(nodo);

   return exito("Docente " + nombre + " eliminado. Cursos que quedaron sin docente: " +
                std::to_string(cursosSinDocente) + ". Registros de asistencia borrados: " +
                std::to_string(registrosBorrados) + ".");
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::eliminarCurso(nrc)
// Purpose:    Implementation of Sistema::eliminarCurso()
// Parameters:
// - nrc
// Return:     bool
////////////////////////////////////////////////////////////////////////
// ELIMINAR: borra el curso junto con sus horarios (la lista de horarios se libera sola
// al destruir el curso) y con sus registros de asistencia.
bool Sistema::eliminarCurso(const std::string& nrc) {
   std::string motivo = motivoNrcInvalido(nrc);
   if (!motivo.empty()) return fallo(motivo);
   Nodo<Curso>* nodo = buscarNodoCurso(nrc);
   if (nodo == nullptr)
      return fallo("No existe un curso con el NRC " + nrc + ". Ingrese un NRC registrado.");

   const std::string materia = nodo->dato->getMateria();        // se copia antes de borrar el nodo
   int registrosBorrados = borrarRegistros("", nrc);
   cursos.eliminar(nodo);

   return exito("Curso NRC " + nrc + " (" + materia + ") eliminado. Registros de asistencia borrados: " +
                std::to_string(registrosBorrados) + ".");
}

// ---------------------------------------------------------------- docente

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::validarDocente(cedula)
// Purpose:    Implementation of Sistema::validarDocente()
// Parameters:
// - cedula
// Return:     bool
////////////////////////////////////////////////////////////////////////
// Comprueba que la cedula sea valida y que el docente exista. Si no, deja el motivo en mensaje.
bool Sistema::validarDocente(const std::string& cedula) {
   std::string motivo = motivoCedulaInvalida(cedula);
   if (!motivo.empty()) return fallo(motivo);
   if (obtenerDocente(cedula) == nullptr)
      return fallo("No existe un docente registrado con la cedula " + cedula + ". Ingrese la cedula con la que fue registrado o pida al administrador que lo registre.");
   return true;
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::ubicarClase(cedula, dia, minutos, franja)
// Purpose:    Implementation of Sistema::ubicarClase()
// Parameters:
// - cedula
// - dia
// - minutos
// - franja
// Return:     Curso*
////////////////////////////////////////////////////////////////////////
// Valida la cedula, comprueba que el docente exista y localiza el curso que le toca
// en este dia y hora. Devuelve nullptr (con el motivo en mensaje) si no es posible.
// La franja encontrada se devuelve por referencia.
Curso* Sistema::ubicarClase(const std::string& cedula, int dia, int minutos, int& franja) {
   if (!validarDocente(cedula)) return nullptr;
   franja = franjaDeMinuto(minutos);       // 0 si la hora esta fuera de las clases
   if (franja == 0) {
      fallo("Fuera del horario de clases (07:00 a 21:00).");
      return nullptr;
   }
   for (Nodo<Curso>* n = cursos.getCabeza(); n != nullptr; n = n->siguiente)
      if (n->dato->getCedulaDocente() == cedula && n->dato->tieneHorario(dia, franja)) return n->dato;

   fallo("No tiene clase asignada el " + nombreDia(dia) + " en la franja " + textoFranja(franja) + ".");
   return nullptr;
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::registrarIngreso(cedula, dia, minutos, fecha)
// Purpose:    Implementation of Sistema::registrarIngreso()
// Parameters:
// - cedula
// - dia
// - minutos
// - fecha
// Return:     bool
////////////////////////////////////////////////////////////////////////
// Registra la hora de ingreso del docente a su clase. El estado (PUNTUAL o ATRASO)
// se deduce de la hora. Rechaza sabados, domingos y feriados, no permite registrar
// dos veces, ni con otra clase todavia activa, ni en horario de salida.
// El registro nuevo queda activo (activo = true) hasta que se registre la salida.
bool Sistema::registrarIngreso(const std::string& cedula, int dia, int minutos, const std::string& fecha) {
   cerrarRegistrosVencidos(fecha, minutos);
   if (!validarDiaLaborable(fecha, dia)) return false;
   int franja = 0;
   Curso* curso = ubicarClase(cedula, dia, minutos, franja);
   if (curso == nullptr) return false;

   const RegistroAsistencia* existente = buscarRegistro(fecha, curso->getNrc(), franja);
   if (existente != nullptr) {
      if (!existente->tieneIngreso())
         return fallo("Ya fue marcado como AUSENTE en esta franja; no puede registrar ingreso.");
      return fallo("Ya registro su ingreso en esta franja a las " + formatoHora(existente->getHoraIngreso()) +
                   ". No es posible registrarse dos veces.");
   }
   // Clase anterior sin salida que todavia esta dentro de su tolerancia (por ejemplo a las 09:05).
   const RegistroAsistencia* activo = buscarRegistroActivo(cedula, fecha);
   if (activo != nullptr)
      return fallo("Todavia tiene activa la clase del NRC " + activo->getNrc() + " (" + textoFranja(activo->getFranja()) +
                   "). Registre primero su salida, entre las " + formatoHora(inicioSalida(activo->getFranja())) +
                   " y las " + formatoHora(finSalida(activo->getFranja())) + ".");
   if (minutos >= inicioSalida(franja))
      return fallo("Ya es horario de salida; el ingreso ya no se puede registrar.");

   // Se crea el registro con new; la salida queda en -1 (sin registrar) y el registro activo.
   RegistroAsistencia* registro =
      registros.insertarFinal(new RegistroAsistencia(fecha, curso->getNrc(), cedula, franja, minutos, -1, true));
   insertarEnHash(registro);         // el hash apunta al mismo registro de la lista
   std::string texto = "Ingreso registrado a las " + formatoHora(minutos) + " - NRC " + curso->getNrc() + " (" +
                       curso->getMateria() + "), franja " + textoFranja(franja) + ". Estado: " + registro->getEstado();
   if (minutos > limitePuntual(franja))
      texto += " (fuera de la ventana de ingreso, hasta " + formatoHora(limitePuntual(franja)) + ")";
   return exito(texto);
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::registrarSalida(cedula, dia, minutos, fecha)
// Purpose:    Implementation of Sistema::registrarSalida()
// Parameters:
// - cedula
// - dia
// - minutos
// - fecha
// Return:     bool
////////////////////////////////////////////////////////////////////////
// Registra la hora de salida. No usa la franja de la hora actual (fin + 10 ya cae en
// la franja siguiente): busca el registro ACTIVO del docente en esa fecha. La salida
// solo se acepta entre fin - 10 y fin + 10 (MINUTOS_TOLERANCIA).
// Si ese dia se declaro feriado cuando el docente ya estaba en clase, su salida se acepta
// igual: por eso primero se busca el registro activo y despues se valida el dia.
bool Sistema::registrarSalida(const std::string& cedula, int dia, int minutos, const std::string& fecha) {
   cerrarRegistrosVencidos(fecha, minutos);
   RegistroAsistencia* registro = buscarRegistroActivo(cedula, fecha);
   if (registro == nullptr && !validarDiaLaborable(fecha, dia)) return false;
   if (!validarDocente(cedula)) return false;

   if (registro == nullptr) {
      // No hay clase activa: se explica por que, segun el ultimo registro del dia.
      const RegistroAsistencia* ultimo = buscarUltimoDelDia(cedula, fecha);
      if (ultimo != nullptr && ultimo->esSinSalida())
         return fallo("La salida del NRC " + ultimo->getNrc() + " solo se podia registrar entre las " +
                      formatoHora(inicioSalida(ultimo->getFranja())) + " y las " +
                      formatoHora(finSalida(ultimo->getFranja())) + ". El registro quedo SIN SALIDA.");
      if (ultimo != nullptr && ultimo->tieneSalida())
         return fallo("Ya registro su salida del NRC " + ultimo->getNrc() + " a las " +
                      formatoHora(ultimo->getHoraSalida()) + ".");
      return fallo("No tiene un ingreso registrado (clase activa) hoy; no puede registrar salida.");
   }

   const int franja = registro->getFranja();
   if (minutos < inicioSalida(franja))
      return fallo("La salida solo se puede registrar entre las " + formatoHora(inicioSalida(franja)) +
                   " y las " + formatoHora(finSalida(franja)) + ".");
   if (minutos > finSalida(franja)) {          // no deberia pasar: cerrarRegistrosVencidos ya lo cerro
      registro->setActivo(false);
      return fallo("La salida solo se podia registrar entre las " + formatoHora(inicioSalida(franja)) +
                   " y las " + formatoHora(finSalida(franja)) + ". El registro quedo SIN SALIDA.");
   }

   registro->registrarSalida(minutos);          // tambien pone activo = false
   return exito("Salida registrada a las " + formatoHora(minutos) + " - NRC " + registro->getNrc() + ", franja " +
                textoFranja(franja) + ".");
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::buscarRegistroActivo(cedula, fecha)
// Purpose:    Implementation of Sistema::buscarRegistroActivo()
// Parameters:
// - cedula
// - fecha
// Return:     RegistroAsistencia*
////////////////////////////////////////////////////////////////////////
// Registro activo (ingreso sin salida, dentro de la tolerancia) del docente en esa fecha.
RegistroAsistencia* Sistema::buscarRegistroActivo(const std::string& cedula, const std::string& fecha) const {
   for (Nodo<RegistroAsistencia>* n = registros.getCabeza(); n != nullptr; n = n->siguiente) {
      RegistroAsistencia* r = n->dato;
      if (r->isActivo() && r->getCedulaDocente() == cedula && r->getFecha() == fecha) return r;
   }
   return nullptr;
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::buscarUltimoDelDia(cedula, fecha)
// Purpose:    Implementation of Sistema::buscarUltimoDelDia()
// Parameters:
// - cedula
// - fecha
// Return:     RegistroAsistencia*
////////////////////////////////////////////////////////////////////////
// Ultimo registro del docente en esa fecha (recorre la lista hacia atras). nullptr si no hay.
RegistroAsistencia* Sistema::buscarUltimoDelDia(const std::string& cedula, const std::string& fecha) const {
   for (Nodo<RegistroAsistencia>* n = registros.getCola(); n != nullptr; n = n->anterior) {
      RegistroAsistencia* r = n->dato;
      if (r->getCedulaDocente() == cedula && r->getFecha() == fecha) return r;
   }
   return nullptr;
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::cerrarRegistrosVencidos(fecha, minutos)
// Purpose:    Implementation of Sistema::cerrarRegistrosVencidos()
// Parameters:
// - fecha
// - minutos
// Return:     int
////////////////////////////////////////////////////////////////////////
// Recorre los registros activos: si la fecha ya paso, o es hoy y ya paso fin + 10 min,
// el registro se cierra como SIN SALIDA (activo = false). Devuelve cuantos cerro.
int Sistema::cerrarRegistrosVencidos(const std::string& fecha, int minutos) {
   const int hoy = fechaAEntero(fecha);
   int cerrados = 0;
   for (Nodo<RegistroAsistencia>* n = registros.getCabeza(); n != nullptr; n = n->siguiente) {
      RegistroAsistencia* r = n->dato;
      if (!r->isActivo()) continue;
      const int diaRegistro = fechaAEntero(r->getFecha());
      if (diaRegistro < hoy || (diaRegistro == hoy && minutos > finSalida(r->getFranja()))) {
         r->setActivo(false);
         ++cerrados;
      }
   }
   return cerrados;
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::registrarAusencias(desde, minutosDesde, hasta, minutosHasta)
// Purpose:    Implementation of Sistema::registrarAusencias()
// Parameters:
// - desde
// - minutosDesde
// - hasta
// - minutosHasta
// Return:     int
////////////////////////////////////////////////////////////////////////
// Recorre dia por dia y franja por franja. Una clase cuenta como AUSENTE cuando ya termino
// y no tiene registro; si ya tiene uno (ingreso o ausencia) no se duplica. El limite de
// MAX_DIAS_AUSENCIAS evita crear miles de registros si se simula una fecha muy lejana.
int Sistema::registrarAusencias(const std::string& desde, int minutosDesde, const std::string& hasta,
                                int minutosHasta) {
   const int primero = fechaAEntero(desde);
   const int ultimo = fechaAEntero(hasta);
   if (primero == 0 || ultimo == 0) return 0;          // alguna fecha no es valida
   int cantidad = 0;
   std::string fecha = desde;
   for (int i = 0; i < MAX_DIAS_AUSENCIAS && fechaAEntero(fecha) <= ultimo; ++i, fecha = fechaSiguiente(fecha)) {
      const int actual = fechaAEntero(fecha);
      if (actual == 0) break;                          // paso del ultimo anio permitido
      const int dia = diaDeLaSemana(fecha);
      std::string nombre;
      if (dia < 1 || dia > 5 || esFeriado(fecha, nombre)) continue;
      for (int franja = 1; franja <= FRANJAS; ++franja) {
         if (actual == primero && finFranja(franja) <= minutosDesde) continue;   // ya se habia revisado
         if (actual == ultimo && finFranja(franja) > minutosHasta) break;        // todavia no termina
         for (Nodo<Curso>* n = cursos.getCabeza(); n != nullptr; n = n->siguiente) {
            const Curso* c = n->dato;
            if (!c->tieneDocente() || !c->tieneHorario(dia, franja)) continue;
            if (buscarRegistro(fecha, c->getNrc(), franja) != nullptr) continue;
            insertarEnHash(registros.insertarFinal(
               new RegistroAsistencia(fecha, c->getNrc(), c->getCedulaDocente(), franja, -1, -1)));
            ++cantidad;
         }
      }
   }
   return cantidad;
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::revisarAusencias(fecha, minutos)
// Purpose:    Implementation of Sistema::revisarAusencias()
// Parameters:
// - fecha
// - minutos
// Return:     int
////////////////////////////////////////////////////////////////////////
// Busca ausencias desde la ultima revision hasta ahora y mueve el punto de revision. Ese punto
// se guarda en el archivo (linea U), asi se registran tambien las faltas de los dias en que el
// programa estuvo cerrado. La primera vez no hay punto anterior: solo se guarda el inicio, para
// no llenar de ausencias las fechas pasadas.
int Sistema::revisarAusencias(const std::string& fecha, int minutos) {
   int cantidad = 0;
   if (!revisionFecha.empty()) cantidad = registrarAusencias(revisionFecha, revisionMinutos, fecha, minutos);
   revisionFecha = fecha;
   revisionMinutos = minutos;
   return cantidad;
}

// ---------------------------------------------------------------- feriados

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::esFeriado(fecha, nombre)
// Purpose:    Implementation of Sistema::esFeriado()
// Parameters:
// - fecha
// - nombre
// Return:     bool
////////////////////////////////////////////////////////////////////////
// Recorre la lista de feriados. Una linea "dd/mm|Nombre" vale para todos los anios y
// "dd/mm/aaaa|Nombre" solo para ese anio. Si es feriado devuelve su nombre por referencia.
bool Sistema::esFeriado(const std::string& fecha, std::string& nombre) const {
   if (fecha.size() != 10) return false;
   for (Nodo<std::string>* n = feriados.getCabeza(); n != nullptr; n = n->siguiente) {
      const std::string& linea = *(n->dato);
      const std::size_t separador = linea.find('|');
      const std::string clave = linea.substr(0, separador);
      if (clave == fecha || (clave.size() == 5 && clave == fecha.substr(0, 5))) {
         nombre = linea.substr(separador + 1);
         return true;
      }
   }
   return false;
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::agregarFeriado(fecha, motivo)
// Purpose:    Implementation of Sistema::agregarFeriado()
// Parameters:
// - fecha
// - motivo
// Return:     bool
////////////////////////////////////////////////////////////////////////
// Se guarda con la fecha completa (solo vale ese anio) y con una aclaracion entre
// parentesis, para distinguirlo de los feriados nacionales. Primero se escribe en el
// archivo: si falla, la lista en memoria no cambia. Durante una simulacion no se escribe
// en el archivo: el feriado es temporal.
bool Sistema::agregarFeriado(const std::string& fecha, const std::string& motivo) {
   std::string error = motivoFechaInvalida(fecha);
   if (error.empty()) error = motivoTextoInvalido(motivo, "Motivo", MAX_NOMBRE, "Aniversario de la ESPE");
   if (!error.empty()) return fallo(error);
   const int diaSemana = diaDeLaSemana(fecha);
   if (diaSemana == 0 || diaSemana == 6)
      return fallo("El " + fecha + " es " + nombreDia(diaSemana) + ": ya no hay clases los fines de semana.");
   std::string existente;
   if (esFeriado(fecha, existente)) return fallo("El " + fecha + " ya es feriado: " + existente + ".");

   const std::string linea = fecha + "|" + motivo + " (no hay clases por decreto de la universidad)";
   if (!simulando) {
      // Si alguien edito el archivo y no dejo un salto de linea al final, se agrega antes.
      bool faltaSalto = false;
      {
         std::ifstream entrada(rutaFeriados.c_str(), std::ios::binary);
         char ultimo = '\n';
         if (entrada.is_open() && entrada.seekg(-1, std::ios::end) && entrada.get(ultimo)) faltaSalto = (ultimo != '\n');
      }
      std::ofstream salida(rutaFeriados.c_str(), std::ios::app);   // app: agrega al final, no borra lo anterior
      if (!salida.is_open()) return fallo("No se pudo abrir el archivo " + rutaFeriados + ".");
      salida << (faltaSalto ? "\n" : "") << linea << "\n";
      salida.flush();
      if (!salida.good()) return fallo("Error al escribir en " + rutaFeriados + ".");
   }

   feriados.insertarFinal(new std::string(linea));
   return exito("Feriado asignado: " + nombreDia(diaSemana) + " " + fecha + " - " + motivo +
                " (no hay clases por decreto de la universidad).");
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::validarDiaLaborable(fecha, diaSemana)
// Purpose:    Implementation of Sistema::validarDiaLaborable()
// Parameters:
// - fecha
// - diaSemana
// Return:     bool
////////////////////////////////////////////////////////////////////////
// true si ese dia hay clases. Rechaza sabados, domingos y feriados con un mensaje claro.
bool Sistema::validarDiaLaborable(const std::string& fecha, int diaSemana) {
   if (diaSemana == 6) return fallo("Error: es sabado, no hay clases");
   if (diaSemana == 0) return fallo("Error: es domingo, no hay clases");
   std::string nombre;
   if (esFeriado(fecha, nombre)) return fallo("Error: es feriado (" + fecha.substr(0, 5) + " " + nombre + ")");
   return true;
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::crearFeriadosPorDefecto()
// Purpose:    Implementation of Sistema::crearFeriadosPorDefecto()
// Return:     bool
////////////////////////////////////////////////////////////////////////
// Crea feriados.txt con los feriados de Ecuador. Los fijos se repiten cada anio (dd/mm);
// Carnaval y Viernes Santo cambian, por eso llevan el anio (dd/mm/aaaa).
bool Sistema::crearFeriadosPorDefecto() {
   std::ofstream salida(rutaFeriados.c_str());
   if (!salida.is_open()) return fallo("No se pudo crear el archivo " + rutaFeriados);
   salida << "# Feriados de Ecuador. Formato: dd/mm|Nombre (todos los anios) o dd/mm/aaaa|Nombre (solo ese anio)\n"
             "01/01|Anio Nuevo\n"
             "01/05|Dia del Trabajo\n"
             "24/05|Batalla de Pichincha\n"
             "10/08|Primer Grito de Independencia\n"
             "09/10|Independencia de Guayaquil\n"
             "02/11|Dia de Difuntos\n"
             "03/11|Independencia de Cuenca\n"
             "25/12|Navidad\n"
             "16/02/2026|Carnaval\n"
             "17/02/2026|Carnaval\n"
             "03/04/2026|Viernes Santo\n"
             "08/02/2027|Carnaval\n"
             "09/02/2027|Carnaval\n"
             "26/03/2027|Viernes Santo\n";
   return salida.good();
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::cargarFeriados()
// Purpose:    Implementation of Sistema::cargarFeriados()
// Return:     int
////////////////////////////////////////////////////////////////////////
// Lee feriados.txt en la lista "feriados" (si no existe lo crea con los de Ecuador).
// Las lineas con formato incorrecto se ignoran y se agregan a los avisos.
// Devuelve cuantos feriados cargo, o -1 si no se pudo abrir ni crear el archivo.
int Sistema::cargarFeriados() {
   feriados.vaciar();
   std::ifstream entrada(rutaFeriados.c_str());
   if (!entrada.is_open()) {
      if (!crearFeriadosPorDefecto()) return -1;
      entrada.open(rutaFeriados.c_str());
      if (!entrada.is_open()) return -1;
   }

   int numero = 0;
   std::string linea;
   while (std::getline(entrada, linea)) {
      ++numero;
      linea = limpiar(linea);
      if (linea.empty() || linea.front() == '#') continue;
      const std::size_t separador = linea.find('|');
      std::string clave = (separador == std::string::npos) ? linea : limpiar(linea.substr(0, separador));
      std::string nombre = (separador == std::string::npos) ? "" : limpiar(linea.substr(separador + 1));
      // dd/mm se valida con un anio bisiesto (2024) para aceptar tambien el 29/02.
      bool valida = (clave.size() == 5 && validarFecha(clave + "/2024")) || (clave.size() == 10 && validarFecha(clave));
      if (!valida || nombre.empty() || nombre.find('|') != std::string::npos) {
         if (avisos.obtenerTamanio() < 5)
            avisos.insertarFinal(new std::string(rutaFeriados + " linea " + std::to_string(numero) +
                                                 " ignorada: use dd/mm|Nombre o dd/mm/aaaa|Nombre"));
         continue;
      }
      feriados.insertarFinal(new std::string(clave + "|" + nombre));
   }
   return static_cast<int>(feriados.obtenerTamanio());
}

// ---------------------------------------------------------------- archivo

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::cargarRegistro(fecha, nrc, cedula, franja, ingreso, salida, activo)
// Purpose:    Implementation of Sistema::cargarRegistro()
// Parameters:
// - fecha
// - nrc
// - cedula
// - franja
// - ingreso
// - salida
// - activo
// Return:     bool
////////////////////////////////////////////////////////////////////////
// Agrega un registro ya armado (al cargar el archivo) comprobando que sea coherente.
bool Sistema::cargarRegistro(const std::string& fecha, const std::string& nrc, const std::string& cedula,
                             int franja, int ingreso, int salida, bool activo) {
   if (obtenerDocente(cedula) == nullptr) return fallo("el registro es de un docente que no existe");
   if (obtenerCurso(nrc) == nullptr) return fallo("el registro es de un curso que no existe");
   if (ingreso >= 0 && (!franjaContiene(franja, ingreso) || ingreso >= inicioSalida(franja)))
      return fallo("la hora de ingreso no corresponde a la franja");
   // La salida debe estar en la ventana de tolerancia: fin - 10 a fin + 10.
   if (salida >= 0 && (ingreso < 0 || !enVentanaSalida(franja, salida) || salida < ingreso))
      return fallo("la hora de salida no es valida");
   if (activo && (ingreso < 0 || salida >= 0))
      return fallo("un registro activo debe tener ingreso y no tener salida");
   if (buscarRegistro(fecha, nrc, franja) != nullptr)
      return fallo("ya existe un registro para esa fecha, NRC y franja");

   insertarEnHash(registros.insertarFinal(new RegistroAsistencia(fecha, nrc, cedula, franja, ingreso, salida, activo)));
   return exito("Registro cargado.");
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::procesarLinea(linea)
// Purpose:    Implementation of Sistema::procesarLinea()
// Parameters:
// - linea
// Return:     bool
////////////////////////////////////////////////////////////////////////
// true si la linea del archivo se cargo bien; si no, el motivo queda en mensaje.
// Los campos se leen en orden con getline, separados por '|'. Antes se cuentan los '|'
// para comprobar que la linea trae la cantidad correcta de campos.
bool Sistema::procesarLinea(const std::string& linea) {
   int separadores = static_cast<int>(std::count(linea.begin(), linea.end(), '|'));
   std::istringstream campos(linea);        // permite leer la linea por partes
   std::string tipo;                        // primer campo: D, C, H, R o U
   std::getline(campos, tipo, '|');

   // D|cedula|nombres|apellidos
   if (tipo == "D") {
      if (separadores != 3) return fallo("formato de docente incorrecto");
      std::string cedula, nombres, apellidos;
      std::getline(campos, cedula, '|');
      std::getline(campos, nombres, '|');
      std::getline(campos, apellidos, '|');
      return registrarDocente(cedula, nombres, apellidos);     // pasa por las mismas validaciones
   }

   // C|nrc|materia|cedulaDocente (o '-')|bloque (o '-'; no existe en archivos viejos)
   if (tipo == "C") {
      if (separadores != 3 && separadores != 4) return fallo("formato de curso incorrecto");
      std::string nrc, materia, cedula, bloque;
      std::getline(campos, nrc, '|');
      std::getline(campos, materia, '|');
      std::getline(campos, cedula, '|');
      if (separadores == 4) std::getline(campos, bloque, '|');
      if (bloque == "-") bloque.clear();
      if (!crearCurso(nrc, materia) || (cedula != "-" && !asignarDocente(nrc, cedula))) return false;
      // El bloque se guarda tal cual: el campus puede cargarse despues que los datos.
      buscarCurso(nrc)->setBloque(bloque);
      return true;
   }

   // H|nrc|dia|franja
   if (tipo == "H") {
      if (separadores != 3) return fallo("formato de horario incorrecto");
      std::string nrc, textoDia, textoFranja;
      std::getline(campos, nrc, '|');
      std::getline(campos, textoDia, '|');
      std::getline(campos, textoFranja, '|');
      int dia = 0, franja = 0;
      if (!leerEntero(textoDia, dia)) return fallo("dia invalido");
      if (!leerEntero(textoFranja, franja)) return fallo("franja invalida");
      return agregarHorario(nrc, dia, franja);
   }

   // R|fecha|nrc|cedula|franja|ingreso|salida|estado|activo  (activo no existe en archivos viejos)
   if (tipo == "R") {
      if (separadores != 7 && separadores != 8) return fallo("formato de registro incorrecto");
      std::string fecha, nrc, cedula, textoFranja, textoIngreso, textoSalida, estado, textoActivo;
      std::getline(campos, fecha, '|');
      std::getline(campos, nrc, '|');
      std::getline(campos, cedula, '|');
      std::getline(campos, textoFranja, '|');
      std::getline(campos, textoIngreso, '|');
      std::getline(campos, textoSalida, '|');
      std::getline(campos, estado, '|');
      if (separadores == 8) std::getline(campos, textoActivo, '|');

      if (!validarFecha(fecha)) return fallo("fecha invalida");
      if (!motivoNrcInvalido(nrc).empty()) return fallo("NRC invalido");
      if (!motivoCedulaInvalida(cedula).empty()) return fallo("cedula invalida");
      int franja = 0, ingreso = -1, salida = -1;
      if (!leerEntero(textoFranja, franja) || !franjaValida(franja)) return fallo("franja invalida");
      if (!leerMinutos(textoIngreso, ingreso) || !leerMinutos(textoSalida, salida)) return fallo("hora invalida");
      if (salida >= 0 && ingreso < 0) return fallo("tiene salida pero no ingreso");
      // El estado guardado debe coincidir con el que se deduce de las horas.
      if (estado != RegistroAsistencia::estadoTexto(franja, ingreso))
         return fallo("el estado no coincide con las horas");
      bool activo = false;
      if (separadores == 8) {
         if (textoActivo != "0" && textoActivo != "1") return fallo("la bandera activo debe ser 0 o 1");
         activo = (textoActivo == "1");
      } else {
         // Archivo viejo: queda activo si tiene ingreso y no tiene salida. Si ya paso su
         // tolerancia, cerrarRegistrosVencidos lo cerrara como SIN SALIDA.
         activo = (ingreso >= 0 && salida < 0);
      }
      return cargarRegistro(fecha, nrc, cedula, franja, ingreso, salida, activo);
   }

   // U|fecha|minutos  (no existe en archivos viejos)
   if (tipo == "U") {
      if (separadores != 2) return fallo("formato de revision incorrecto");
      std::string fecha, textoMinutos;
      std::getline(campos, fecha, '|');
      std::getline(campos, textoMinutos, '|');
      int minutos = 0;
      if (!validarFecha(fecha) || !leerMinutos(textoMinutos, minutos) || minutos < 0) return fallo("revision invalida");
      revisionFecha = fecha;
      revisionMinutos = minutos;
      return true;
   }

   return fallo("tipo de linea desconocido");
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::cargar()
// Purpose:    Implementation of Sistema::cargar()
// Return:     int
////////////////////////////////////////////////////////////////////////
// Lee el archivo linea por linea. Devuelve -1 si no existe o la cantidad de lineas
// ignoradas por tener errores (el programa nunca se cae por un archivo danado).
int Sistema::cargar() {
   avisos.vaciar();
   std::ifstream entrada(ruta.c_str());
   if (!entrada.is_open()) return -1;      // primera ejecucion: aun no existe

   int ignorados = 0, numero = 0;
   std::string linea;
   while (std::getline(entrada, linea)) {
      ++numero;
      linea = limpiar(linea);
      // Se saltan las lineas vacias, los comentarios (#) y la linea de version.
      if (linea.empty() || linea.front() == '#' || linea.compare(0, 8, "VERSION|") == 0) continue;
      if (!procesarLinea(linea)) {
         ++ignorados;
         if (avisos.obtenerTamanio() < 5)    // se guardan solo los primeros 5 avisos
            avisos.insertarFinal(new std::string("Linea " + std::to_string(numero) + " ignorada: " + mensaje));
      }
   }
   return ignorados;
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::guardar()
// Purpose:    Implementation of Sistema::guardar()
// Return:     bool
////////////////////////////////////////////////////////////////////////
// Escribe todos los datos en el archivo. Primero escribe en un archivo temporal y
// luego reemplaza el original, para no dejar el archivo a medias si algo falla.
// Durante una simulacion no escribe nada: los datos reales del archivo no se tocan.
bool Sistema::guardar() {
   if (simulando) return true;
   const std::string temporal = ruta + ".tmp";
   {
      std::ofstream salida(temporal.c_str());
      if (!salida.is_open()) return fallo("No se pudo crear el archivo " + temporal);
      salida << "# Sistema de asistencia docente - archivo generado por el programa\n";
      salida << "VERSION|3\n";
      if (!revisionFecha.empty()) salida << "U|" << revisionFecha << '|' << revisionMinutos << '\n';

      // Docentes
      for (Nodo<Docente>* n = docentes.getCabeza(); n != nullptr; n = n->siguiente) {
         const Docente* d = n->dato;
         salida << "D|" << d->getCedula() << '|' << d->getNombres() << '|' << d->getApellidos() << '\n';
      }
      // Cursos ('-' si no tienen docente)
      for (Nodo<Curso>* n = cursos.getCabeza(); n != nullptr; n = n->siguiente) {
         const Curso* c = n->dato;
         salida << "C|" << c->getNrc() << '|' << c->getMateria() << '|'
                << (c->tieneDocente() ? c->getCedulaDocente() : std::string("-")) << '|'
                << (c->tieneBloque() ? c->getBloque() : std::string("-")) << '\n';
      }
      // Horarios de cada curso
      for (Nodo<Curso>* n = cursos.getCabeza(); n != nullptr; n = n->siguiente) {
         const Curso* c = n->dato;
         for (Nodo<Horario>* h = c->getHorarios().getCabeza(); h != nullptr; h = h->siguiente)
            salida << "H|" << c->getNrc() << '|' << h->dato->getDia() << '|' << h->dato->getFranja() << '\n';
      }
      // Registros de asistencia
      for (Nodo<RegistroAsistencia>* n = registros.getCabeza(); n != nullptr; n = n->siguiente) {
         const RegistroAsistencia* r = n->dato;
         salida << "R|" << r->getFecha() << '|' << r->getNrc() << '|' << r->getCedulaDocente() << '|'
                << r->getFranja() << '|';
         escribirMinutos(salida, r->getHoraIngreso());
         salida << '|';
         escribirMinutos(salida, r->getHoraSalida());
         salida << '|' << r->getEstado() << '|' << (r->isActivo() ? '1' : '0') << '\n';
      }

      salida.flush();
      if (!salida.good()) return fallo("Error al escribir en " + temporal + " (disco lleno o sin permisos).");
   }
   std::remove(ruta.c_str());      // borra el archivo anterior
   if (std::rename(temporal.c_str(), ruta.c_str()) != 0) return fallo("No se pudo reemplazar el archivo " + ruta);
   return true;
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::formatear()
// Purpose:    Implementation of Sistema::formatear()
// Return:     bool
////////////////////////////////////////////////////////////////////////
// Vacia la memoria y borra el archivo de datos. Durante una simulacion solo vacia la
// memoria: el archivo se conserva y los datos vuelven al terminar la simulacion.
bool Sistema::formatear() {
   vaciarMemoria();
   if (simulando) return true;
   return std::remove(ruta.c_str()) == 0;
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::vaciarMemoria()
// Purpose:    Implementation of Sistema::vaciarMemoria()
// Return:     void
////////////////////////////////////////////////////////////////////////
// Libera la consulta, el hash, el arbol y las tres listas. No toca archivos, feriados ni campus.
void Sistema::vaciarMemoria() {
   liberarConsulta();                // consulta, hash y arbol primero: solo apuntan a los datos
   liberarHash();
   liberarArbol(raizArbol);
   raizArbol = nullptr;
   docentes.vaciar();                // despues las listas, que son las duenias de los datos
   cursos.vaciar();
   registros.vaciar();
   revisionFecha.clear();            // sin datos, la revision de ausencias empieza de nuevo
   revisionMinutos = 0;
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::iniciarSimulacion()
// Purpose:    Implementation of Sistema::iniciarSimulacion()
// Return:     bool
////////////////////////////////////////////////////////////////////////
// Guarda los datos reales en el archivo y, desde ese momento, los cambios quedan solo en
// memoria. Si no se pudo guardar no empieza, para no arriesgar los datos. Si ya habia una
// simulacion, sigue con ella (asi se puede avanzar la hora sin perder lo simulado).
bool Sistema::iniciarSimulacion() {
   if (simulando) return true;
   if (!guardar()) return false;
   simulando = true;
   return true;
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::terminarSimulacion()
// Purpose:    Implementation of Sistema::terminarSimulacion()
// Return:     bool
////////////////////////////////////////////////////////////////////////
// Descarta lo hecho durante la simulacion y vuelve a leer los datos reales y los feriados.
// Si el archivo no se puede abrir, la simulacion continua y no se borra nada de la memoria.
bool Sistema::terminarSimulacion() {
   if (!simulando) return true;
   {
      std::ifstream entrada(ruta.c_str());       // solo para comprobar que se puede leer
      if (!entrada.is_open()) return fallo("No se pudo abrir " + ruta + " para recuperar los datos reales.");
   }
   simulando = false;
   vaciarMemoria();
   cargar();
   cargarFeriados();
   return exito("Se usa la hora real del equipo. Se recuperaron los datos reales.");
}

// ---------------------------------------------------------------- arbol binario de busqueda (AVL)

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::buscarEnArbol(cedula, comparaciones)
// Purpose:    Implementation of Sistema::buscarEnArbol()
// Parameters:
// - cedula
// - comparaciones
// Return:     const Docente*
////////////////////////////////////////////////////////////////////////
// BUSCAR: empieza en la raiz. Devuelve el docente o nullptr; en "comparaciones" deja
// cuantos nodos reviso (sirve para mostrar que el arbol busca en O(log n)).
const Docente* Sistema::buscarEnArbol(const std::string& cedula, int& comparaciones) const {
   comparaciones = 0;
   return buscarEnArbol(raizArbol, cedula, comparaciones);
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::buscarEnArbol(nodo, cedula, comparaciones)
// Purpose:    Implementation of Sistema::buscarEnArbol()
// Parameters:
// - nodo
// - cedula
// - comparaciones
// Return:     Docente*
////////////////////////////////////////////////////////////////////////
// Recursivo: si la cedula es menor baja por la izquierda, si es mayor por la derecha.
// Las cedulas tienen siempre 10 digitos, asi que compararlas como texto da el mismo
// orden que compararlas como numeros.
Docente* Sistema::buscarEnArbol(const NodoArbol* nodo, const std::string& cedula, int& comparaciones) const {
   if (nodo == nullptr) return nullptr;                 // se llego a una hoja: no existe
   ++comparaciones;
   const std::string& actual = nodo->getDocente()->getCedula();
   if (cedula == actual) return nodo->getDocente();
   if (cedula < actual) return buscarEnArbol(nodo->getIzquierdo(), cedula, comparaciones);
   return buscarEnArbol(nodo->getDerecho(), cedula, comparaciones);
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::caminoEnArbol(cedula)
// Purpose:    Implementation of Sistema::caminoEnArbol()
// Parameters:
// - cedula
// Return:     std::string
////////////////////////////////////////////////////////////////////////
// Cedulas de los nodos que visita la busqueda, desde la raiz: "1710034065 -> 0912345675".
std::string Sistema::caminoEnArbol(const std::string& cedula) const {
   std::string camino;
   const NodoArbol* nodo = raizArbol;
   while (nodo != nullptr) {
      const std::string& actual = nodo->getDocente()->getCedula();
      camino += (camino.empty() ? "" : " -> ") + actual;
      if (cedula == actual) break;
      nodo = (cedula < actual) ? nodo->getIzquierdo() : nodo->getDerecho();
   }
   return camino;
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::insertarEnArbol(nodo, docente)
// Purpose:    Implementation of Sistema::insertarEnArbol()
// Parameters:
// - nodo
// - docente
// Return:     NodoArbol*
////////////////////////////////////////////////////////////////////////
// INSERTAR (recursivo): baja como en la busqueda hasta un lugar vacio y ahi crea el
// nodo con new. Al volver de la recursion actualiza alturas y rebalancea (AVL).
// Devuelve la raiz (posiblemente nueva) del subarbol.
NodoArbol* Sistema::insertarEnArbol(NodoArbol* nodo, Docente* docente) {
   if (nodo == nullptr) return new NodoArbol(docente);
   const std::string& cedula = docente->getCedula();
   const std::string& actual = nodo->getDocente()->getCedula();
   if (cedula < actual) nodo->setIzquierdo(insertarEnArbol(nodo->getIzquierdo(), docente));
   else if (cedula > actual) nodo->setDerecho(insertarEnArbol(nodo->getDerecho(), docente));
   else return nodo;                                    // cedula repetida: no se inserta
   return balancear(nodo);
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::eliminarDelArbol(nodo, cedula)
// Purpose:    Implementation of Sistema::eliminarDelArbol()
// Parameters:
// - nodo
// - cedula
// Return:     NodoArbol*
////////////////////////////////////////////////////////////////////////
// ELIMINAR (recursivo). Tres casos:
//  - hoja: se borra el nodo;
//  - un hijo: el hijo toma su lugar;
//  - dos hijos: el nodo copia el docente de su sucesor (el menor del subarbol derecho)
//    y luego se elimina ese sucesor del subarbol derecho.
// Solo se hace delete del NodoArbol, nunca del Docente (lo libera la lista).
NodoArbol* Sistema::eliminarDelArbol(NodoArbol* nodo, const std::string& cedula) {
   if (nodo == nullptr) return nullptr;                 // no estaba en el arbol
   const std::string& actual = nodo->getDocente()->getCedula();
   if (cedula < actual) {
      nodo->setIzquierdo(eliminarDelArbol(nodo->getIzquierdo(), cedula));
   } else if (cedula > actual) {
      nodo->setDerecho(eliminarDelArbol(nodo->getDerecho(), cedula));
   } else if (nodo->getIzquierdo() == nullptr || nodo->getDerecho() == nullptr) {
      // Hoja o un solo hijo: el hijo (o nullptr) reemplaza al nodo.
      NodoArbol* hijo = (nodo->getIzquierdo() != nullptr) ? nodo->getIzquierdo() : nodo->getDerecho();
      delete nodo;
      return hijo;
   } else {
      // Dos hijos: el sucesor es el nodo mas a la izquierda del subarbol derecho.
      NodoArbol* sucesor = nodo->getDerecho();
      while (sucesor->getIzquierdo() != nullptr) sucesor = sucesor->getIzquierdo();
      nodo->setDocente(sucesor->getDocente());
      nodo->setDerecho(eliminarDelArbol(nodo->getDerecho(), sucesor->getDocente()->getCedula()));
   }
   return balancear(nodo);
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::liberarArbol(nodo)
// Purpose:    Implementation of Sistema::liberarArbol()
// Parameters:
// - nodo
// Return:     void
////////////////////////////////////////////////////////////////////////
// Borra todos los nodos en postorden (primero los hijos, luego el nodo).
// No borra a los docentes: son de la lista.
void Sistema::liberarArbol(NodoArbol* nodo) {
   if (nodo == nullptr) return;
   liberarArbol(nodo->getIzquierdo());
   liberarArbol(nodo->getDerecho());
   delete nodo;
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::alturaArbol(nodo)
// Purpose:    Implementation of Sistema::alturaArbol()
// Parameters:
// - nodo
// Return:     int
////////////////////////////////////////////////////////////////////////
// Altura real del subarbol calculada recursivamente (0 si esta vacio, 1 si es una hoja).
int Sistema::alturaArbol(const NodoArbol* nodo) const {
   if (nodo == nullptr) return 0;
   const int izquierda = alturaArbol(nodo->getIzquierdo());
   const int derecha = alturaArbol(nodo->getDerecho());
   return 1 + (izquierda > derecha ? izquierda : derecha);
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::contarNodosArbol(nodo)
// Purpose:    Implementation of Sistema::contarNodosArbol()
// Parameters:
// - nodo
// Return:     int
////////////////////////////////////////////////////////////////////////
// Cantidad de nodos del subarbol (recursivo).
int Sistema::contarNodosArbol(const NodoArbol* nodo) const {
   if (nodo == nullptr) return 0;
   return 1 + contarNodosArbol(nodo->getIzquierdo()) + contarNodosArbol(nodo->getDerecho());
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::altura(nodo)
// Purpose:    Implementation of Sistema::altura()
// Parameters:
// - nodo
// Return:     int
////////////////////////////////////////////////////////////////////////
// Altura guardada en el nodo (0 si es nullptr). Es O(1), por eso la usa el balanceo.
int Sistema::altura(const NodoArbol* nodo) const { return nodo != nullptr ? nodo->getAltura() : 0; }

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::actualizarAltura(nodo)
// Purpose:    Implementation of Sistema::actualizarAltura()
// Parameters:
// - nodo
// Return:     void
////////////////////////////////////////////////////////////////////////
// Recalcula la altura del nodo a partir de la de sus hijos.
void Sistema::actualizarAltura(NodoArbol* nodo) {
   const int izquierda = altura(nodo->getIzquierdo());
   const int derecha = altura(nodo->getDerecho());
   nodo->setAltura(1 + (izquierda > derecha ? izquierda : derecha));
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::factorBalance(nodo)
// Purpose:    Implementation of Sistema::factorBalance()
// Parameters:
// - nodo
// Return:     int
////////////////////////////////////////////////////////////////////////
// Altura izquierda - altura derecha. En un AVL siempre queda entre -1 y 1.
int Sistema::factorBalance(const NodoArbol* nodo) const {
   return nodo != nullptr ? altura(nodo->getIzquierdo()) - altura(nodo->getDerecho()) : 0;
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::rotarDerecha(nodo)
// Purpose:    Implementation of Sistema::rotarDerecha()
// Parameters:
// - nodo
// Return:     NodoArbol*
////////////////////////////////////////////////////////////////////////
// Rotacion simple a la derecha (el hijo izquierdo sube): "izq" pasa a ser la raiz,
// "nodo" pasa a ser su hijo derecho y el subarbol derecho de "izq" (B) pasa a ser
// el hijo izquierdo de "nodo".
//    antes:  nodo(izq(A, B), C)      despues:  izq(A, nodo(B, C))
NodoArbol* Sistema::rotarDerecha(NodoArbol* nodo) {
   NodoArbol* izquierdo = nodo->getIzquierdo();
   nodo->setIzquierdo(izquierdo->getDerecho());
   izquierdo->setDerecho(nodo);
   actualizarAltura(nodo);
   actualizarAltura(izquierdo);
   return izquierdo;
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::rotarIzquierda(nodo)
// Purpose:    Implementation of Sistema::rotarIzquierda()
// Parameters:
// - nodo
// Return:     NodoArbol*
////////////////////////////////////////////////////////////////////////
// Rotacion simple a la izquierda (el hijo derecho sube). Es el espejo de rotarDerecha.
NodoArbol* Sistema::rotarIzquierda(NodoArbol* nodo) {
   NodoArbol* derecho = nodo->getDerecho();
   nodo->setDerecho(derecho->getIzquierdo());
   derecho->setIzquierdo(nodo);
   actualizarAltura(nodo);
   actualizarAltura(derecho);
   return derecho;
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::balancear(nodo)
// Purpose:    Implementation of Sistema::balancear()
// Parameters:
// - nodo
// Return:     NodoArbol*
////////////////////////////////////////////////////////////////////////
// Actualiza la altura y, si el nodo quedo desbalanceado (factor 2 o -2), aplica la
// rotacion que corresponde: simple (LL, RR) o doble (LR, RL). Devuelve la nueva raiz.
NodoArbol* Sistema::balancear(NodoArbol* nodo) {
   actualizarAltura(nodo);
   const int factor = factorBalance(nodo);
   if (factor > 1) {                                    // cargado a la izquierda
      if (factorBalance(nodo->getIzquierdo()) < 0)      // caso LR: primero rotar el hijo
         nodo->setIzquierdo(rotarIzquierda(nodo->getIzquierdo()));
      return rotarDerecha(nodo);                        // caso LL
   }
   if (factor < -1) {                                   // cargado a la derecha
      if (factorBalance(nodo->getDerecho()) > 0)        // caso RL: primero rotar el hijo
         nodo->setDerecho(rotarDerecha(nodo->getDerecho()));
      return rotarIzquierda(nodo);                      // caso RR
   }
   return nodo;
}

// ---------------------------------------------------------------- tabla hash de asistencia

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::funcionHash(cedula)
// Purpose:    Implementation of Sistema::funcionHash()
// Parameters:
// - cedula
// Return:     int
////////////////////////////////////////////////////////////////////////
// Metodo de Horner con base 37: h = (h * 37 + digito) % 31 para cada digito.
// Usa todos los digitos de la cedula, asi cedulas parecidas caen en cubetas distintas.
// La base (37) no es multiplo del tamanio (31), por eso todos los digitos cuentan.
int Sistema::funcionHash(const std::string& cedula) const {
   int h = 0;
   for (char c : cedula) h = (h * 37 + (c - '0')) % TAMANIO_HASH;
   return h < 0 ? -h : h;
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::insertarEnHash(registro)
// Purpose:    Implementation of Sistema::insertarEnHash()
// Parameters:
// - registro
// Return:     void
////////////////////////////////////////////////////////////////////////
// Inserta al INICIO de la cubeta (O(1)): el nodo nuevo apunta al que era el primero.
// Si dos cedulas distintas dan el mismo indice (colision) quedan en la misma cadena.
void Sistema::insertarEnHash(RegistroAsistencia* registro) {
   const int indice = funcionHash(registro->getCedulaDocente());
   tablaHash[indice] = new NodoHash(registro, tablaHash[indice]);
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::eliminarDelHash(registro)
// Purpose:    Implementation of Sistema::eliminarDelHash()
// Parameters:
// - registro
// Return:     void
////////////////////////////////////////////////////////////////////////
// Quita de su cubeta el nodo que apunta a ese registro y libera SOLO el nodo.
// Como la consulta guardada podria apuntar al registro que se va a borrar, tambien se libera.
void Sistema::eliminarDelHash(const RegistroAsistencia* registro) {
   liberarConsulta();
   const int indice = funcionHash(registro->getCedulaDocente());
   NodoHash* anterior = nullptr;
   for (NodoHash* n = tablaHash[indice]; n != nullptr; n = n->getSiguiente()) {
      if (n->getRegistro() == registro) {
         if (anterior == nullptr) tablaHash[indice] = n->getSiguiente();   // era el primero
         else anterior->setSiguiente(n->getSiguiente());                   // se salta el nodo
         delete n;
         return;
      }
      anterior = n;
   }
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::liberarHash()
// Purpose:    Implementation of Sistema::liberarHash()
// Return:     void
////////////////////////////////////////////////////////////////////////
// Borra los nodos de todas las cubetas y las deja vacias. No borra los registros
// (son de la lista) ni el bloque de cubetas (eso lo hace el destructor con delete[]).
void Sistema::liberarHash() {
   for (int i = 0; i < TAMANIO_HASH; ++i) {
      NodoHash* n = tablaHash[i];
      while (n != nullptr) {
         NodoHash* siguiente = n->getSiguiente();     // guardar antes de borrar
         delete n;
         n = siguiente;
      }
      tablaHash[i] = nullptr;
   }
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::liberarConsulta()
// Purpose:    Implementation of Sistema::liberarConsulta()
// Return:     void
////////////////////////////////////////////////////////////////////////
// Borra la cadena del resultado de la ultima consulta y pone los contadores en 0.
void Sistema::liberarConsulta() {
   while (consulta != nullptr) {
      NodoHash* siguiente = consulta->getSiguiente();
      delete consulta;
      consulta = siguiente;
   }
   consultaTotal = consultaPuntuales = consultaAtrasos = consultaAusencias = consultaSinSalida = 0;
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::consultarAsistencia(cedula)
// Purpose:    Implementation of Sistema::consultarAsistencia()
// Parameters:
// - cedula
// Return:     bool
////////////////////////////////////////////////////////////////////////
// CONSULTA: calcula el indice con funcionHash y recorre SOLO esa cubeta. Descarta los
// registros de otras cedulas (colisiones). Arma una cadena nueva de NodoHash con el resultado (apuntan a los mismos registros) y
// cuenta puntuales, atrasos, ausencias y sin salida.
bool Sistema::consultarAsistencia(const std::string& cedula) {
   liberarConsulta();
   std::string motivo = motivoCedulaInvalida(cedula);
   if (!motivo.empty()) return fallo(motivo);
   const Docente* docente = obtenerDocente(cedula);
   if (docente == nullptr) return fallo("No existe un docente con la cedula " + cedula + ".");

   // La cubeta tiene los registros del mas reciente al mas antiguo (se insertan al inicio);
   // al copiarlos tambien al inicio, el resultado queda del mas antiguo al mas reciente.
   for (NodoHash* n = tablaHash[funcionHash(cedula)]; n != nullptr; n = n->getSiguiente()) {
      RegistroAsistencia* r = n->getRegistro();
      if (r->getCedulaDocente() != cedula) continue;              // colision: otra cedula
      consulta = new NodoHash(r, consulta);
      ++consultaTotal;
      if (!r->tieneIngreso()) ++consultaAusencias;
      else if (r->getHoraIngreso() <= limitePuntual(r->getFranja())) ++consultaPuntuales;
      else ++consultaAtrasos;
      if (r->esSinSalida()) ++consultaSinSalida;
   }
   if (consultaTotal == 0) return exito(docente->nombreCompleto() + " no tiene registros de asistencia.");
   return exito(docente->nombreCompleto() + ": " + std::to_string(consultaTotal) + " registro(s) encontrado(s).");
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::getPorcentajePuntualidad()
// Purpose:    Implementation of Sistema::getPorcentajePuntualidad()
// Return:     double
////////////////////////////////////////////////////////////////////////
// Porcentaje de clases puntuales sobre el total de la ultima consulta (0 si no hay clases).
double Sistema::getPorcentajePuntualidad() const {
   return consultaTotal > 0 ? consultaPuntuales * 100.0 / consultaTotal : 0.0;
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::getCubeta(indice)
// Purpose:    Implementation of Sistema::getCubeta()
// Parameters:
// - indice
// Return:     const NodoHash*
////////////////////////////////////////////////////////////////////////
// Primer nodo de la cubeta (nullptr si esta vacia o el indice no existe).
const NodoHash* Sistema::getCubeta(int indice) const {
   if (indice < 0 || indice >= TAMANIO_HASH) return nullptr;
   return tablaHash[indice];
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::contarEnCubeta(indice)
// Purpose:    Implementation of Sistema::contarEnCubeta()
// Parameters:
// - indice
// Return:     int
////////////////////////////////////////////////////////////////////////
// Cantidad de registros (nodos) en la cubeta.
int Sistema::contarEnCubeta(int indice) const {
   int cantidad = 0;
   for (const NodoHash* n = getCubeta(indice); n != nullptr; n = n->getSiguiente()) ++cantidad;
   return cantidad;
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::contarColisiones(indice)
// Purpose:    Implementation of Sistema::contarColisiones()
// Parameters:
// - indice
// Return:     int
////////////////////////////////////////////////////////////////////////
// Colisiones de la cubeta: cedulas DISTINTAS que comparten el indice, menos una.
// Varios registros de la misma cedula no son colision (es la misma clave).
// Para contar cedulas distintas, se cuenta cada cedula solo en su primera aparicion.
int Sistema::contarColisiones(int indice) const {
   int distintas = 0;
   for (const NodoHash* n = getCubeta(indice); n != nullptr; n = n->getSiguiente()) {
      bool repetida = false;
      for (const NodoHash* m = getCubeta(indice); m != n; m = m->getSiguiente())
         if (m->getRegistro()->getCedulaDocente() == n->getRegistro()->getCedulaDocente()) repetida = true;
      if (!repetida) ++distintas;
   }
   return distintas > 1 ? distintas - 1 : 0;
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::cedulasEnCubeta(indice)
// Purpose:    Implementation of Sistema::cedulasEnCubeta()
// Parameters:
// - indice
// Return:     std::string
////////////////////////////////////////////////////////////////////////
// Cedulas distintas de la cubeta con su cantidad de registros: "1710034065(3) 0912345675(1)".
std::string Sistema::cedulasEnCubeta(int indice) const {
   std::string texto;
   for (const NodoHash* n = getCubeta(indice); n != nullptr; n = n->getSiguiente()) {
      const std::string& cedula = n->getRegistro()->getCedulaDocente();
      bool repetida = false;
      for (const NodoHash* m = getCubeta(indice); m != n; m = m->getSiguiente())
         if (m->getRegistro()->getCedulaDocente() == cedula) repetida = true;
      if (repetida) continue;
      int cantidad = 0;
      for (const NodoHash* m = n; m != nullptr; m = m->getSiguiente())
         if (m->getRegistro()->getCedulaDocente() == cedula) ++cantidad;
      texto += (texto.empty() ? "" : " ") + cedula + "(" + std::to_string(cantidad) + ")";
   }
   return texto;
}

// ---------------------------------------------------------------- grafo del campus (Dijkstra)

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::ubicarVertice(nombre)
// Purpose:    Implementation of Sistema::ubicarVertice()
// Parameters:
// - nombre
// Return:     Vertice*
////////////////////////////////////////////////////////////////////////
// Recorre la lista de vertices y devuelve el que tiene ese nombre (nullptr si no existe).
Vertice* Sistema::ubicarVertice(const std::string& nombre) const {
   for (Vertice* v = vertices; v != nullptr; v = v->getSiguiente())
      if (v->getNombre() == nombre) return v;
   return nullptr;
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::buscarVertice(nombre)
// Purpose:    Implementation of Sistema::buscarVertice()
// Parameters:
// - nombre
// Return:     const Vertice*
////////////////////////////////////////////////////////////////////////
// Version de solo lectura de ubicarVertice, para usar desde Menu.
const Vertice* Sistema::buscarVertice(const std::string& nombre) const { return ubicarVertice(nombre); }

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::agregarVertice(nombre, x, y)
// Purpose:    Implementation of Sistema::agregarVertice()
// Parameters:
// - nombre
// - x
// - y
// Return:     Vertice*
////////////////////////////////////////////////////////////////////////
// Crea el vertice con new y lo enlaza al FINAL de la lista (asi conserva el orden del
// archivo). nullptr si el nombre ya existe.
Vertice* Sistema::agregarVertice(const std::string& nombre, double x, double y) {
   if (ubicarVertice(nombre) != nullptr) {
      fallo("el lugar " + nombre + " esta repetido");
      return nullptr;
   }
   Vertice* nuevo = new Vertice(nombre, x, y);
   if (vertices == nullptr) {
      vertices = nuevo;
   } else {
      Vertice* ultimo = vertices;
      while (ultimo->getSiguiente() != nullptr) ultimo = ultimo->getSiguiente();
      ultimo->setSiguiente(nuevo);
   }
   origenDijkstra.clear();             // el grafo cambio: el ultimo Dijkstra ya no vale
   return nuevo;
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::agregarArista(origen, destino, minutos)
// Purpose:    Implementation of Sistema::agregarArista()
// Parameters:
// - origen
// - destino
// - minutos
// Return:     bool
////////////////////////////////////////////////////////////////////////
// Grafo NO dirigido: cada camino crea dos aristas (origen -> destino y destino -> origen),
// insertadas al inicio de la lista de aristas de cada vertice.
bool Sistema::agregarArista(const std::string& origen, const std::string& destino, int minutos) {
   Vertice* a = ubicarVertice(origen);
   Vertice* b = ubicarVertice(destino);
   if (a == nullptr) return fallo("no existe el lugar " + origen);
   if (b == nullptr) return fallo("no existe el lugar " + destino);
   if (a == b) return fallo("un camino no puede ir de un lugar a si mismo");
   if (minutos <= 0) return fallo("los minutos deben ser mayores que 0");
   for (Arista* e = a->getAristas(); e != nullptr; e = e->getSiguiente())
      if (e->getDestino() == b) return fallo("el camino " + origen + " - " + destino + " esta repetido");

   a->setAristas(new Arista(b, minutos, a->getAristas()));
   b->setAristas(new Arista(a, minutos, b->getAristas()));
   origenDijkstra.clear();
   return exito("Camino agregado.");
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::liberarGrafo()
// Purpose:    Implementation of Sistema::liberarGrafo()
// Return:     void
////////////////////////////////////////////////////////////////////////
// Borra cada vertice con todas sus aristas. Se guarda el "siguiente" antes de borrar.
void Sistema::liberarGrafo() {
   while (vertices != nullptr) {
      Vertice* siguienteVertice = vertices->getSiguiente();
      Arista* e = vertices->getAristas();
      while (e != nullptr) {
         Arista* siguienteArista = e->getSiguiente();
         delete e;
         e = siguienteArista;
      }
      delete vertices;
      vertices = siguienteVertice;
   }
   origenDijkstra.clear();
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::contarVertices()
// Purpose:    Implementation of Sistema::contarVertices()
// Return:     int
////////////////////////////////////////////////////////////////////////
// Cantidad de vertices (lugares) del campus.
int Sistema::contarVertices() const {
   int cantidad = 0;
   for (const Vertice* v = vertices; v != nullptr; v = v->getSiguiente()) ++cantidad;
   return cantidad;
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::crearCampusPorDefecto()
// Purpose:    Implementation of Sistema::crearCampusPorDefecto()
// Return:     bool
////////////////////////////////////////////////////////////////////////
// Crea campus.txt con un mapa de ejemplo de 9 lugares (luego se ajusta con datos reales).
bool Sistema::crearCampusPorDefecto() {
   std::ofstream salida(rutaCampus.c_str());
   if (!salida.is_open()) return fallo("No se pudo crear el archivo " + rutaCampus);
   salida << "# Mapa del campus. N|Nombre|x|y (x, y entre 0 y 1)   A|Origen|Destino|minutos a pie\n"
             "N|DCCO|0.50|0.50\n"
             "N|Bloque A|0.30|0.68\n"
             "N|Bloque B|0.70|0.35\n"
             "N|Bloque C|0.30|0.30\n"
             "N|Bloque D|0.88|0.15\n"
             "N|Bloque G|0.80|0.88\n"
             "N|Bloque H|0.88|0.62\n"
             "N|Biblioteca|0.55|0.85\n"
             "N|Entrada principal|0.12|0.88\n"
             "A|DCCO|Bloque A|3\n"
             "A|DCCO|Bloque B|4\n"
             "A|DCCO|Bloque C|4\n"
             "A|DCCO|Biblioteca|3\n"
             "A|DCCO|Bloque H|5\n"
             "A|Bloque B|Bloque D|3\n"
             "A|Bloque H|Bloque D|6\n"
             "A|Biblioteca|Bloque H|5\n"
             "A|Biblioteca|Bloque G|3\n"
             "A|Bloque G|Bloque H|3\n"
             "A|Entrada principal|Bloque A|4\n"
             "A|Entrada principal|Biblioteca|6\n";
   return salida.good();
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::procesarLineaCampus(linea)
// Purpose:    Implementation of Sistema::procesarLineaCampus()
// Parameters:
// - linea
// Return:     bool
////////////////////////////////////////////////////////////////////////
// Una linea de campus.txt: "N|Nombre|x|y" (vertice) o "A|Origen|Destino|minutos" (camino).
bool Sistema::procesarLineaCampus(const std::string& linea) {
   if (std::count(linea.begin(), linea.end(), '|') != 3) return fallo("debe tener 4 campos separados por '|'");
   std::istringstream campos(linea);
   std::string tipo, primero, segundo, tercero;
   std::getline(campos, tipo, '|');
   std::getline(campos, primero, '|');
   std::getline(campos, segundo, '|');
   std::getline(campos, tercero, '|');
   primero = limpiar(primero);
   segundo = limpiar(segundo);

   if (tipo == "N") {
      double x = 0, y = 0;
      if (primero.empty() || primero.size() > MAX_NOMBRE) return fallo("nombre de lugar vacio o muy largo");
      if (!leerCoordenada(segundo, x) || !leerCoordenada(limpiar(tercero), y))
         return fallo("las coordenadas x, y deben ser decimales entre 0 y 1");
      return agregarVertice(primero, x, y) != nullptr;
   }
   if (tipo == "A") {
      int minutos = 0;
      if (!leerEntero(limpiar(tercero), minutos) || minutos < 1 || minutos > 600)
         return fallo("los minutos deben ser un entero entre 1 y 600");
      return agregarArista(primero, segundo, minutos);
   }
   return fallo("tipo de linea desconocido (use N o A)");
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::cargarCampus()
// Purpose:    Implementation of Sistema::cargarCampus()
// Return:     int
////////////////////////////////////////////////////////////////////////
// Lee campus.txt (si no existe lo crea con el mapa de ejemplo). Las lineas con errores se
// ignoran y se agregan a los avisos. Devuelve cuantos vertices cargo, o -1 si no pudo leerlo.
int Sistema::cargarCampus() {
   liberarGrafo();
   std::ifstream entrada(rutaCampus.c_str());
   if (!entrada.is_open()) {
      if (!crearCampusPorDefecto()) return -1;
      entrada.open(rutaCampus.c_str());
      if (!entrada.is_open()) return -1;
   }
   int numero = 0;
   std::string linea;
   while (std::getline(entrada, linea)) {
      ++numero;
      linea = limpiar(linea);
      if (linea.empty() || linea.front() == '#') continue;
      if (!procesarLineaCampus(linea) && avisos.obtenerTamanio() < 5)
         avisos.insertarFinal(new std::string(rutaCampus + " linea " + std::to_string(numero) + " ignorada: " + mensaje));
   }
   return contarVertices();
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::dijkstra(origen)
// Purpose:    Implementation of Sistema::dijkstra()
// Parameters:
// - origen
// Return:     bool
////////////////////////////////////////////////////////////////////////
// Dijkstra a mano, sin arreglos ni colas de prioridad:
//  1. Todos los vertices empiezan con distancia INFINITO, sin anterior y sin visitar.
//  2. El origen tiene distancia 0.
//  3. En cada vuelta se recorre la lista de vertices y se toma el NO visitado con menor
//     distancia; se marca como visitado y se "relajan" sus aristas: si pasar por el es
//     mas corto para un vecino, se actualiza la distancia y el anterior del vecino.
//  4. Termina cuando no quedan vertices alcanzables sin visitar.
// El camino se reconstruye despues con caminoA siguiendo los punteros "anterior".
bool Sistema::dijkstra(const std::string& origen) {
   Vertice* inicio = ubicarVertice(origen);
   if (inicio == nullptr) {
      origenDijkstra.clear();
      return fallo("No existe el lugar " + origen + " en el mapa del campus.");
   }
   for (Vertice* v = vertices; v != nullptr; v = v->getSiguiente()) {
      v->setDistancia(INFINITO);
      v->setAnterior(nullptr);
      v->setVisitado(false);
   }
   inicio->setDistancia(0);

   while (true) {
      // Buscar el no visitado con menor distancia (recorriendo toda la lista).
      Vertice* actual = nullptr;
      for (Vertice* v = vertices; v != nullptr; v = v->getSiguiente())
         if (!v->isVisitado() && (actual == nullptr || v->getDistancia() < actual->getDistancia())) actual = v;
      if (actual == nullptr || actual->getDistancia() >= INFINITO) break;   // ya no hay alcanzables

      actual->setVisitado(true);
      for (Arista* e = actual->getAristas(); e != nullptr; e = e->getSiguiente()) {
         Vertice* vecino = e->getDestino();
         const int nueva = actual->getDistancia() + e->getMinutos();
         if (!vecino->isVisitado() && nueva < vecino->getDistancia()) {
            vecino->setDistancia(nueva);
            vecino->setAnterior(actual);
         }
      }
   }
   origenDijkstra = origen;
   return exito("Rutas calculadas desde " + origen + ".");
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::caminoA(destino)
// Purpose:    Implementation of Sistema::caminoA()
// Parameters:
// - destino
// Return:     std::string
////////////////////////////////////////////////////////////////////////
// Reconstruye el camino del ultimo Dijkstra: desde el destino se sigue "anterior" hasta
// el origen, poniendo cada nombre ADELANTE. "DCCO -> Bloque B -> Bloque D: 7 min".
// Devuelve "" si no se calculo Dijkstra, si el lugar no existe o si no hay camino.
std::string Sistema::caminoA(const std::string& destino) const {
   const Vertice* v = ubicarVertice(destino);
   if (origenDijkstra.empty() || v == nullptr || v->getDistancia() >= INFINITO) return "";
   const int total = v->getDistancia();
   std::string camino = v->getNombre();
   for (v = v->getAnterior(); v != nullptr; v = v->getAnterior()) camino = v->getNombre() + " -> " + camino;
   return camino + ": " + std::to_string(total) + " min";
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::rutaProximaClase(cedula, dia, minutos, bloque, origen, fecha)
// Purpose:    Implementation of Sistema::rutaProximaClase()
// Parameters:
// - cedula
// - dia
// - minutos
// - bloque
// - origen
// - fecha
// Return:     bool
////////////////////////////////////////////////////////////////////////
// Busca la proxima clase del docente avanzando dia por dia desde hoy (las de hoy que ya
// empezaron no cuentan) y, dentro de cada dia, franja por franja: la primera que encuentra es
// la mas cercana. Si se recibe la fecha, se saltan los feriados y el mensaje dice la fecha de
// la clase. Luego calcula con Dijkstra la ruta desde "origen" (donde esta el docente) hasta el
// bloque de ese curso, que se devuelve por referencia ("" si no hay ruta).
bool Sistema::rutaProximaClase(const std::string& cedula, int dia, int minutos, std::string& bloque,
                               const std::string& origen, const std::string& fecha) {
   bloque.clear();
   if (!validarDocente(cedula)) return false;

   // Avanza dia por dia desde hoy hasta encontrar la primera clase. Si se conoce la fecha,
   // los feriados se saltan (ese dia no hay clases).
   const Curso* proximo = nullptr;
   int proximoDia = 0, proximaFranja = 0;
   std::string fechaClase = fecha;
   for (int i = 0; i < MAX_DIAS_AUSENCIAS && proximo == nullptr; ++i) {
      if (i > 0 && !fecha.empty()) fechaClase = fechaSiguiente(fechaClase);
      std::string feriado;
      if (!fecha.empty() && esFeriado(fechaClase, feriado)) continue;
      proximoDia = (dia + i) % 7;
      for (int franja = 1; franja <= FRANJAS && proximo == nullptr; ++franja) {
         if (i == 0 && inicioFranja(franja) < minutos) continue;       // hoy ya empezo
         proximo = cursoEnConflicto(cedula, proximoDia, franja, "");   // curso del docente en ese dia y franja
         proximaFranja = franja;
      }
   }
   if (proximo == nullptr) return fallo("No tiene clases asignadas.");

   const std::string clase = "Proxima clase: NRC " + proximo->getNrc() + " (" + proximo->getMateria() + ") el " +
                             nombreDia(proximoDia) + " " + (fecha.empty() ? "" : fechaClase + " ") +
                             textoFranja(proximaFranja);
   if (!proximo->tieneBloque())
      return fallo(clase + ". El NRC no tiene un bloque asignado: pida al administrador que lo asigne.");
   if (ubicarVertice(proximo->getBloque()) == nullptr)
      return fallo(clase + ". El bloque " + proximo->getBloque() + " no esta en el mapa del campus.");
   if (!dijkstra(origen)) return false;
   const std::string camino = caminoA(proximo->getBloque());
   if (camino.empty()) return fallo(clase + ". No hay un camino desde " + origen + " hasta " + proximo->getBloque() + ".");

   bloque = proximo->getBloque();
   if (bloque == origen) return exito(clase + " en el " + bloque + ".\n  Ya se encuentra en ese lugar.");
   return exito(clase + " en el " + bloque + ".\n  Ruta: " + camino);
}
