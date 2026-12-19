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

// Escribe minutos en el archivo; si no hay hora escribe "-".
void escribirMinutos(std::ostream& salida, int minutos) {
   if (minutos < 0) salida << '-';
   else salida << minutos;
}

}  // namespace

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::Sistema(r, rf)
// Purpose:    Implementation of Sistema::Sistema()
// Parameters:
// - r
// - rf
// Return:     
////////////////////////////////////////////////////////////////////////
Sistema::Sistema(const std::string& r, const std::string& rf)
   : ruta(r), rutaFeriados(rf), raizArbol(nullptr), tablaHash(nullptr), consulta(nullptr), consultaTotal(0),
     consultaPuntuales(0), consultaAtrasos(0), consultaAusencias(0), consultaSinSalida(0) {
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
// consulta, los nodos de la tabla hash, el bloque de cubetas y los nodos del arbol.
// Se libera antes que las listas: estos nodos solo apuntan a docentes y registros,
// no los borran (de eso se encargan las listas al destruirse).
Sistema::~Sistema() {
   liberarConsulta();
   liberarHash();
   delete[] tablaHash;               // el bloque de cubetas se creo con new[]
   tablaHash = nullptr;
   liberarArbol(raizArbol);
   raizArbol = nullptr;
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
// Sirve para detectar cruces de horario.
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
// Name:       Sistema::modificarDocente(cedula, nombres, apellidos)
// Purpose:    Implementation of Sistema::modificarDocente()
// Parameters:
// - cedula
// - nombres
// - apellidos
// Return:     bool
////////////////////////////////////////////////////////////////////////
// Cambia los nombres y apellidos de un docente. La cedula no cambia porque es la clave
// del arbol: el nodo sigue en el mismo lugar y apunta al mismo docente.
bool Sistema::modificarDocente(const std::string& cedula, const std::string& nombres,
                               const std::string& apellidos) {
   std::string motivo = motivoCedulaInvalida(cedula);
   if (!motivo.empty()) return fallo(motivo);
   motivo = motivoTextoInvalido(nombres, "Nombres", MAX_NOMBRE, "Carlos");
   if (!motivo.empty()) return fallo(motivo);
   motivo = motivoTextoInvalido(apellidos, "Apellidos", MAX_NOMBRE, "Mendoza");
   if (!motivo.empty()) return fallo(motivo);
   int comparaciones = 0;
   Docente* docente = buscarEnArbol(raizArbol, cedula, comparaciones);
   if (docente == nullptr) return fallo("No existe un docente con la cedula " + cedula + ". Ingrese una cedula registrada.");

   docente->setNombres(nombres);
   docente->setApellidos(apellidos);
   return exito("Docente modificado: " + docente->nombreCompleto() + " (cedula " + cedula + ").");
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
// Name:       Sistema::contarRegistrosDeDocente(cedula)
// Purpose:    Implementation of Sistema::contarRegistrosDeDocente()
// Parameters:
// - cedula
// Return:     int
////////////////////////////////////////////////////////////////////////
// Cuantos registros de asistencia tiene el docente.
int Sistema::contarRegistrosDeDocente(const std::string& cedula) const {
   int cantidad = 0;
   for (Nodo<RegistroAsistencia>* n = registros.getCabeza(); n != nullptr; n = n->siguiente)
      if (n->dato->getCedulaDocente() == cedula) ++cantidad;
   return cantidad;
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::contarRegistrosDeCurso(nrc)
// Purpose:    Implementation of Sistema::contarRegistrosDeCurso()
// Parameters:
// - nrc
// Return:     int
////////////////////////////////////////////////////////////////////////
// Cuantos registros de asistencia tiene el curso.
int Sistema::contarRegistrosDeCurso(const std::string& nrc) const {
   int cantidad = 0;
   for (Nodo<RegistroAsistencia>* n = registros.getCabeza(); n != nullptr; n = n->siguiente)
      if (n->dato->getNrc() == nrc) ++cantidad;
   return cantidad;
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::borrarRegistrosDeDocente(cedula)
// Purpose:    Implementation of Sistema::borrarRegistrosDeDocente()
// Parameters:
// - cedula
// Return:     int
////////////////////////////////////////////////////////////////////////
// Elimina de la lista todos los registros de ese docente y devuelve cuantos borro.
// Se guarda el "siguiente" ANTES de eliminar, porque al borrar el nodo ya no se puede usar.
int Sistema::borrarRegistrosDeDocente(const std::string& cedula) {
   int borrados = 0;
   Nodo<RegistroAsistencia>* n = registros.getCabeza();
   while (n != nullptr) {
      Nodo<RegistroAsistencia>* siguiente = n->siguiente;
      if (n->dato->getCedulaDocente() == cedula) {
         eliminarDelHash(n->dato);        // primero del hash (solo apunta), luego de la lista (libera)
         registros.eliminar(n);
         ++borrados;
      }
      n = siguiente;
   }
   return borrados;
}

////////////////////////////////////////////////////////////////////////
// Name:       Sistema::borrarRegistrosDeCurso(nrc)
// Purpose:    Implementation of Sistema::borrarRegistrosDeCurso()
// Parameters:
// - nrc
// Return:     int
////////////////////////////////////////////////////////////////////////
// Elimina de la lista todos los registros de ese NRC y devuelve cuantos borro.
int Sistema::borrarRegistrosDeCurso(const std::string& nrc) {
   int borrados = 0;
   Nodo<RegistroAsistencia>* n = registros.getCabeza();
   while (n != nullptr) {
      Nodo<RegistroAsistencia>* siguiente = n->siguiente;
      if (n->dato->getNrc() == nrc) {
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
   int registrosBorrados = borrarRegistrosDeDocente(cedula);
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
   int registrosBorrados = borrarRegistrosDeCurso(nrc);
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
bool Sistema::registrarSalida(const std::string& cedula, int dia, int minutos, const std::string& fecha) {
   cerrarRegistrosVencidos(fecha, minutos);
   if (!validarDiaLaborable(fecha, dia)) return false;
   if (!validarDocente(cedula)) return false;

   RegistroAsistencia* registro = buscarRegistroActivo(cedula, fecha);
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
   std::string tipo;                        // primer campo: D, C, H o R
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

   // C|nrc|materia|cedulaDocente (o '-')
   if (tipo == "C") {
      if (separadores != 3) return fallo("formato de curso incorrecto");
      std::string nrc, materia, cedula;
      std::getline(campos, nrc, '|');
      std::getline(campos, materia, '|');
      std::getline(campos, cedula, '|');
      return crearCurso(nrc, materia) && (cedula == "-" || asignarDocente(nrc, cedula));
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
bool Sistema::guardar() {
   const std::string temporal = ruta + ".tmp";
   {
      std::ofstream salida(temporal.c_str());
      if (!salida.is_open()) return fallo("No se pudo crear el archivo " + temporal);
      salida << "# Sistema de asistencia docente - archivo generado por el programa\n";
      salida << "VERSION|2\n";

      // Docentes
      for (Nodo<Docente>* n = docentes.getCabeza(); n != nullptr; n = n->siguiente) {
         const Docente* d = n->dato;
         salida << "D|" << d->getCedula() << '|' << d->getNombres() << '|' << d->getApellidos() << '\n';
      }
      // Cursos ('-' si no tienen docente)
      for (Nodo<Curso>* n = cursos.getCabeza(); n != nullptr; n = n->siguiente) {
         const Curso* c = n->dato;
         salida << "C|" << c->getNrc() << '|' << c->getMateria() << '|'
                << (c->tieneDocente() ? c->getCedulaDocente() : std::string("-")) << '\n';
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
// Vacia la tabla hash, el arbol y las tres listas (libera la memoria) y borra el archivo de datos.
bool Sistema::formatear() {
   liberarConsulta();                // consulta, hash y arbol primero: solo apuntan a los datos
   liberarHash();
   liberarArbol(raizArbol);
   raizArbol = nullptr;
   docentes.vaciar();
   cursos.vaciar();
   registros.vaciar();
   return std::remove(ruta.c_str()) == 0;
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
// Name:       Sistema::consultarAsistencia(cedula, desde, hasta)
// Purpose:    Implementation of Sistema::consultarAsistencia()
// Parameters:
// - cedula
// - desde
// - hasta
// Return:     bool
////////////////////////////////////////////////////////////////////////
// CONSULTA: calcula el indice con funcionHash y recorre SOLO esa cubeta. Descarta los
// registros de otras cedulas (colisiones) y los que estan fuera del rango de fechas.
// Arma una cadena nueva de NodoHash con el resultado (apuntan a los mismos registros) y
// cuenta puntuales, atrasos, ausencias y sin salida.
bool Sistema::consultarAsistencia(const std::string& cedula, const std::string& desde, const std::string& hasta) {
   liberarConsulta();
   std::string motivo = motivoCedulaInvalida(cedula);
   if (!motivo.empty()) return fallo(motivo);
   if (!desde.empty() && !validarFecha(desde)) return fallo("La fecha inicial no es valida: " + motivoFechaInvalida(desde));
   if (!hasta.empty() && !validarFecha(hasta)) return fallo("La fecha final no es valida: " + motivoFechaInvalida(hasta));
   const int inicio = desde.empty() ? 0 : fechaAEntero(desde);
   const int fin = hasta.empty() ? 99999999 : fechaAEntero(hasta);
   if (inicio > fin) return fallo("La fecha inicial (" + desde + ") es posterior a la final (" + hasta + ").");
   const Docente* docente = obtenerDocente(cedula);
   if (docente == nullptr) return fallo("No existe un docente con la cedula " + cedula + ".");

   // La cubeta tiene los registros del mas reciente al mas antiguo (se insertan al inicio);
   // al copiarlos tambien al inicio, el resultado queda del mas antiguo al mas reciente.
   for (NodoHash* n = tablaHash[funcionHash(cedula)]; n != nullptr; n = n->getSiguiente()) {
      RegistroAsistencia* r = n->getRegistro();
      if (r->getCedulaDocente() != cedula) continue;              // colision: otra cedula
      const int dia = fechaAEntero(r->getFecha());
      if (dia < inicio || dia > fin) continue;                    // fuera del rango
      consulta = new NodoHash(r, consulta);
      ++consultaTotal;
      if (!r->tieneIngreso()) ++consultaAusencias;
      else if (r->getHoraIngreso() <= limitePuntual(r->getFranja())) ++consultaPuntuales;
      else ++consultaAtrasos;
      if (r->esSinSalida()) ++consultaSinSalida;
   }
   if (consultaTotal == 0)
      return exito(docente->nombreCompleto() + " no tiene registros de asistencia" +
                   (desde.empty() ? std::string(".") : " entre " + desde + " y " + hasta + "."));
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
