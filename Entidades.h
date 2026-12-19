/***********************************************************************
 * Module:  Entidades.h
 * Author:  Usuario
 * Purpose: Declaration of the classes Docente, Horario, Curso, RegistroAsistencia
 *          y de las clases de nodo NodoArbol (y luego NodoHash, Vertice, Arista)
 ***********************************************************************/

#if !defined(__Asistencia_Entidades_h)
#define __Asistencia_Entidades_h

#include <string>
#include <utility>
#include "ListaDoble.h"
#include "Utilidades.h"

// ---------------------------------------------------------------------
// Docente: cedula, nombres y apellidos.
// ---------------------------------------------------------------------
class Docente
{
public:
   Docente(std::string cedula, std::string nombres, std::string apellidos)
      : cedula_(std::move(cedula)), nombres_(std::move(nombres)), apellidos_(std::move(apellidos)) {}

   const std::string& getCedula() const { return cedula_; }
   const std::string& getNombres() const { return nombres_; }
   const std::string& getApellidos() const { return apellidos_; }
   std::string nombreCompleto() const { return nombres_ + " " + apellidos_; }   // "Carlos Mendoza"
   // La cedula no tiene setter: es la clave del arbol, cambiarla lo desordenaria.
   void setNombres(const std::string& nombres) { nombres_ = nombres; }
   void setApellidos(const std::string& apellidos) { apellidos_ = apellidos; }

private:
   std::string cedula_;
   std::string nombres_;
   std::string apellidos_;
};

// ---------------------------------------------------------------------
// NodoArbol: nodo del arbol binario de busqueda (AVL) de docentes, ordenado
// por cedula. Solo guarda datos y punteros; toda la logica (insertar, buscar,
// eliminar, rotar) esta en Sistema.
// No es dueno del docente: el Docente vive en la ListaDoble de Sistema, por eso
// al borrar un NodoArbol NO se borra su docente.
// Se crea siempre con new.
// ---------------------------------------------------------------------
class NodoArbol
{
public:
   explicit NodoArbol(Docente* docente)
      : docente_(docente), izquierdo_(nullptr), derecho_(nullptr), altura_(1) {}

   Docente* getDocente() const { return docente_; }
   NodoArbol* getIzquierdo() const { return izquierdo_; }
   NodoArbol* getDerecho() const { return derecho_; }
   int getAltura() const { return altura_; }
   void setDocente(Docente* docente) { docente_ = docente; }
   void setIzquierdo(NodoArbol* izquierdo) { izquierdo_ = izquierdo; }
   void setDerecho(NodoArbol* derecho) { derecho_ = derecho; }
   void setAltura(int altura) { altura_ = altura; }

private:
   Docente* docente_;        // docente de este nodo (no es dueno)
   NodoArbol* izquierdo_;    // cedulas menores
   NodoArbol* derecho_;      // cedulas mayores
   int altura_;              // altura del subarbol (una hoja mide 1), para balancear como AVL
};

// ---------------------------------------------------------------------
// Horario semanal de un curso: dia (1 = lunes ... 5 = viernes) y franja (1..7).
// ---------------------------------------------------------------------
class Horario
{
public:
   Horario(int dia, int franja) : dia_(dia), franja_(franja) {}
   int getDia() const { return dia_; }
   int getFranja() const { return franja_; }

private:
   int dia_;
   int franja_;
};

// ---------------------------------------------------------------------
// Curso (NRC) con su lista de horarios y el docente que lo dicta.
// ---------------------------------------------------------------------
class Curso
{
public:
   Curso(std::string nrc, std::string materia) : nrc_(std::move(nrc)), materia_(std::move(materia)) {}

   const std::string& getNrc() const { return nrc_; }
   const std::string& getMateria() const { return materia_; }
   const std::string& getCedulaDocente() const { return cedulaDocente_; }
   bool tieneDocente() const { return !cedulaDocente_.empty(); }   // vacio = sin docente
   void asignarDocente(const std::string& cedula) { cedulaDocente_ = cedula; }

   // Quien llama debe comprobar antes con tieneHorario que ese dia y franja no existan.
   void agregarHorario(int dia, int franja) { horarios_.insertarFinal(new Horario(dia, franja)); }

   // true si el curso ya tiene clase ese dia y en esa franja (recorre la lista de horarios).
   bool tieneHorario(int dia, int franja) const {
      for (Nodo<Horario>* n = horarios_.getCabeza(); n != nullptr; n = n->siguiente)
         if (n->dato->getDia() == dia && n->dato->getFranja() == franja) return true;
      return false;
   }
   const ListaDoble<Horario>& getHorarios() const { return horarios_; }

private:
   std::string nrc_;
   std::string materia_;
   std::string cedulaDocente_;
   ListaDoble<Horario> horarios_;      // un curso puede tener varios horarios
};

// ---------------------------------------------------------------------
// Asistencia de un docente a un NRC en una fecha y franja concretas.
// Las horas se guardan en minutos desde la medianoche (07:05 -> 425).
// -1 significa "sin registrar".
// El estado no se almacena: se deduce de la hora de ingreso.
// La bandera "activo" es true desde que se registra el ingreso hasta que se
// registra la salida (o hasta que vence la tolerancia: queda SIN SALIDA).
// ---------------------------------------------------------------------
class RegistroAsistencia
{
public:
   RegistroAsistencia(std::string fecha, std::string nrc, std::string cedulaDocente,
                      int franja, int ingreso, int salida, bool activo = false)
      : fecha_(std::move(fecha)), nrc_(std::move(nrc)), cedulaDocente_(std::move(cedulaDocente)),
        franja_(franja), ingreso_(ingreso), salida_(salida), activo_(activo) {}

   // Al registrar la salida el docente deja de estar en clase: activo pasa a false.
   void registrarSalida(int minutos) { salida_ = minutos; activo_ = false; }
   bool tieneIngreso() const { return ingreso_ >= 0; }
   bool tieneSalida() const { return salida_ >= 0; }
   bool isActivo() const { return activo_; }
   void setActivo(bool activo) { activo_ = activo; }
   // true si ingreso, no registro la salida y el registro ya se cerro (paso fin + 10).
   bool esSinSalida() const { return tieneIngreso() && !tieneSalida() && !activo_; }

   const std::string& getFecha() const { return fecha_; }
   const std::string& getNrc() const { return nrc_; }
   const std::string& getCedulaDocente() const { return cedulaDocente_; }
   int getFranja() const { return franja_; }
   int getHoraIngreso() const { return ingreso_; }
   int getHoraSalida() const { return salida_; }
   const char* getEstado() const { return estadoTexto(franja_, ingreso_); }

   // PUNTUAL, ATRASO o AUSENTE (sin ingreso) segun la hora de ingreso en esa franja.
   static const char* estadoTexto(int franja, int ingreso) {
      if (ingreso < 0) return "AUSENTE";
      return ingreso <= Utilidades::limitePuntual(franja) ? "PUNTUAL" : "ATRASO";
   }

private:
   std::string fecha_;
   std::string nrc_;
   std::string cedulaDocente_;
   int franja_;
   int ingreso_;        // minutos desde la medianoche, -1 si no hay
   int salida_;         // minutos desde la medianoche, -1 si no hay
   bool activo_;        // true mientras el docente esta en clase (ingreso sin salida)
};

// ---------------------------------------------------------------------
// NodoHash: elemento de una cubeta de la tabla hash de asistencia (encadenamiento).
// Apunta a un RegistroAsistencia y al siguiente nodo de la misma cubeta.
// No es dueno del registro: el registro vive en la ListaDoble de Sistema, por eso
// al borrar un NodoHash NO se borra su registro (asi nada se libera dos veces).
// Se crea siempre con new; la logica (insertar, buscar, eliminar) esta en Sistema.
// ---------------------------------------------------------------------
class NodoHash
{
public:
   NodoHash(RegistroAsistencia* registro, NodoHash* siguiente) : registro_(registro), siguiente_(siguiente) {}

   RegistroAsistencia* getRegistro() const { return registro_; }
   NodoHash* getSiguiente() const { return siguiente_; }
   void setRegistro(RegistroAsistencia* registro) { registro_ = registro; }
   void setSiguiente(NodoHash* siguiente) { siguiente_ = siguiente; }

private:
   RegistroAsistencia* registro_;   // registro de asistencia (no es dueno)
   NodoHash* siguiente_;            // siguiente nodo de la cubeta (nullptr si es el ultimo)
};

#endif
