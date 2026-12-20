/***********************************************************************
 * Module:  Pruebas.cpp
 * Author:  Usuario
 * Purpose: Pruebas unitarias del proyecto (sin librerias externas)
 ***********************************************************************/

// COMO COMPILAR Y EJECUTAR (desde la carpeta principal del proyecto, la que tiene Sistema.cpp):
//    g++ -std=c++17 -I. pruebas/Pruebas.cpp Sistema.cpp Utilidades.cpp -o pruebas/pruebas
//    pruebas/pruebas            (en Windows: pruebas\pruebas.exe)
//
// Este archivo esta en la carpeta "pruebas" porque tiene su propio main(): asi no se
// mezcla con main.cpp al compilar el programa. No se incluyen main.cpp ni Menu.cpp:
// las pruebas llaman directamente a las clases, sin teclado ni menus.
// El programa termina con codigo 0 si todas las pruebas pasan y con 1 si alguna falla.

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <new>
#include <string>
#include "Entidades.h"
#include "ListaDoble.h"
#include "Sistema.h"
#include "Utilidades.h"

using namespace Utilidades;

// ---------------------------------------------------------------------
// Contador de memoria (solo en este programa de pruebas): se reemplazan los
// operadores new y delete globales para contar cuantos bloques siguen sin liberar.
// Asi se comprueba que todo lo que Sistema crea con new (docentes, nodos del arbol,
// nodos del hash, cubetas, vertices, aristas...) se libera en su destructor.
// ---------------------------------------------------------------------
long long bloquesVivos = 0;

void* operator new(std::size_t tamanio) {
   void* bloque = std::malloc(tamanio > 0 ? tamanio : 1);
   if (bloque == nullptr) throw std::bad_alloc();
   ++bloquesVivos;
   return bloque;
}
void* operator new[](std::size_t tamanio) { return operator new(tamanio); }
void operator delete(void* bloque) noexcept {
   if (bloque == nullptr) return;
   --bloquesVivos;
   std::free(bloque);
}
void operator delete[](void* bloque) noexcept { operator delete(bloque); }
void operator delete(void* bloque, std::size_t) noexcept { operator delete(bloque); }
void operator delete[](void* bloque, std::size_t) noexcept { operator delete(bloque); }

// ---------------------------------------------------------------------
// Mini sistema de pruebas: cuenta las verificaciones y muestra las que fallan.
// ---------------------------------------------------------------------
namespace {

int total = 0;                  // verificaciones realizadas
int fallidas = 0;               // verificaciones que fallaron
int fallidasAlIniciar = 0;      // fallidas al empezar la seccion actual

// Empieza una seccion de pruebas (por ejemplo "ListaDoble").
void seccion(const std::string& nombre) {
   fallidasAlIniciar = fallidas;
   std::cout << "\n== " << nombre << "\n";
}

// Cierra la seccion: dice si todas sus verificaciones pasaron.
void cerrarSeccion() {
   if (fallidas == fallidasAlIniciar) std::cout << "   [OK] todas las verificaciones pasaron\n";
}

// Verifica que la condicion sea verdadera.
void verificar(bool condicion, const std::string& descripcion) {
   ++total;
   if (!condicion) {
      ++fallidas;
      std::cout << "   [FALLO] " << descripcion << "\n";
   }
}

// Verifica que dos enteros sean iguales.
void verificarIgual(int esperado, int obtenido, const std::string& descripcion) {
   ++total;
   if (esperado != obtenido) {
      ++fallidas;
      std::cout << "   [FALLO] " << descripcion << " (esperado " << esperado << ", obtenido " << obtenido << ")\n";
   }
}

// Verifica que dos textos sean iguales.
void verificarIgual(const std::string& esperado, const std::string& obtenido, const std::string& descripcion) {
   ++total;
   if (esperado != obtenido) {
      ++fallidas;
      std::cout << "   [FALLO] " << descripcion << " (esperado \"" << esperado << "\", obtenido \"" << obtenido << "\")\n";
   }
}

// true si el texto contiene el fragmento (sirve para revisar mensajes de error).
bool contiene(const std::string& texto, const std::string& fragmento) {
   return texto.find(fragmento) != std::string::npos;
}

// Cedulas validas usadas en las pruebas.
const std::string CARLOS = "1710034065";
const std::string ANA = "0912345675";
const std::string ETHAM = "1005084395";

// Archivo temporal que usan las pruebas de guardar/cargar.
const std::string ARCHIVO = "pruebas_tmp.txt";

// Carga en el sistema los mismos datos del ejemplo del programa:
// Carlos dicta 14872 (Lunes franja 1) y 16210 (Lunes franja 2); Ana dicta 15033 (Lunes franja 1).
void cargarBase(Sistema& s) {
   s.registrarDocente(CARLOS, "Carlos", "Mendoza");
   s.registrarDocente(ANA, "Ana", "Paredes");
   s.crearCurso("14872", "Estructura de Datos");
   s.crearCurso("16210", "Redes de Datos");
   s.crearCurso("15033", "Programacion Avanzada");
   s.asignarDocente("14872", CARLOS);
   s.asignarDocente("16210", CARLOS);
   s.asignarDocente("15033", ANA);
   s.agregarHorario("14872", 1, 1);
   s.agregarHorario("16210", 1, 2);
   s.agregarHorario("15033", 1, 1);
}

// Escribe un texto en un archivo (para probar la carga de archivos).
void escribirArchivo(const std::string& ruta, const std::string& contenido) {
   std::ofstream salida(ruta.c_str());
   salida << contenido;
}

// Clase de prueba que cuenta cuantas instancias estan vivas: sirve para comprobar
// que la lista libera la memoria de sus datos.
class Dato {
public:
   static int vivos;
   int valor;
   explicit Dato(int v) : valor(v) { ++vivos; }
   ~Dato() { --vivos; }
};
int Dato::vivos = 0;

// Devuelve los valores de la lista adelante, por ejemplo "1 2 3 ".
std::string recorridoAdelante(const ListaDoble<Dato>& lista) {
   std::string texto;
   for (Nodo<Dato>* n = lista.getCabeza(); n != nullptr; n = n->siguiente)
      texto += std::to_string(n->dato->valor) + " ";
   return texto;
}

// Devuelve los valores de la lista hacia atras, por ejemplo "3 2 1 ".
std::string recorridoAtras(const ListaDoble<Dato>& lista) {
   std::string texto;
   for (Nodo<Dato>* n = lista.getCola(); n != nullptr; n = n->anterior)
      texto += std::to_string(n->dato->valor) + " ";
   return texto;
}

// Arma una cedula valida "17" + n con 7 digitos + digito verificador.
// Como todas empiezan igual, el orden de las cedulas es el mismo que el de n.
std::string cedulaNumero(int n) {
   std::string base = "17" + std::to_string(n);
   while (base.size() < 9) base.insert(2, "0");
   int suma = 0;
   int posicion = 0;
   for (char c : base) {
      int d = c - '0';
      if (posicion % 2 == 0) {
         d *= 2;
         if (d > 9) d -= 9;
      }
      suma += d;
      ++posicion;
   }
   return base + std::to_string((10 - suma % 10) % 10);
}

// Recorrido inorden del arbol: "c1 c2 c3 " (debe salir ordenado por cedula).
std::string inorden(const NodoArbol* nodo) {
   if (nodo == nullptr) return "";
   return inorden(nodo->getIzquierdo()) + nodo->getDocente()->getCedula() + " " + inorden(nodo->getDerecho());
}

// true si en todo el arbol la diferencia de alturas de los hijos es -1, 0 o 1 (AVL)
// y la altura guardada en cada nodo es la real.
bool esAvl(const Sistema& s, const NodoArbol* nodo) {
   if (nodo == nullptr) return true;
   const int diferencia = s.alturaArbol(nodo->getIzquierdo()) - s.alturaArbol(nodo->getDerecho());
   return diferencia >= -1 && diferencia <= 1 && nodo->getAltura() == s.alturaArbol(nodo) &&
          esAvl(s, nodo->getIzquierdo()) && esAvl(s, nodo->getDerecho());
}

}  // namespace

// =====================================================================
// 1. ListaDoble
// =====================================================================
void pruebasListaDoble() {
   seccion("ListaDoble");

   {
      ListaDoble<Dato> lista;
      verificar(lista.estaVacia(), "una lista nueva esta vacia");
      verificarIgual(0, static_cast<int>(lista.obtenerTamanio()), "tamanio inicial 0");
      verificar(lista.getCabeza() == nullptr && lista.getCola() == nullptr, "cabeza y cola nulas al inicio");

      lista.insertarFinal(new Dato(1));
      lista.insertarFinal(new Dato(2));
      lista.insertarFinal(new Dato(3));
      verificarIgual(3, static_cast<int>(lista.obtenerTamanio()), "tamanio 3 tras insertar 3");
      verificarIgual("1 2 3 ", recorridoAdelante(lista), "recorrido hacia adelante");
      verificarIgual("3 2 1 ", recorridoAtras(lista), "recorrido hacia atras");
      verificarIgual(3, Dato::vivos, "hay 3 datos vivos en memoria");

      // Eliminar el nodo del medio.
      lista.eliminar(lista.getCabeza()->siguiente);
      verificarIgual("1 3 ", recorridoAdelante(lista), "eliminar el del medio (adelante)");
      verificarIgual("3 1 ", recorridoAtras(lista), "eliminar el del medio (atras)");
      verificarIgual(2, Dato::vivos, "al eliminar se libera el dato");

      // Eliminar la cabeza.
      lista.eliminar(lista.getCabeza());
      verificarIgual("3 ", recorridoAdelante(lista), "eliminar la cabeza");
      verificar(lista.getCabeza() == lista.getCola(), "con un solo nodo cabeza == cola");

      // Insertar de nuevo y eliminar la cola.
      lista.insertarFinal(new Dato(4));
      lista.eliminar(lista.getCola());
      verificarIgual("3 ", recorridoAdelante(lista), "eliminar la cola");
      verificarIgual("3 ", recorridoAtras(lista), "la cola se actualizo bien");

      // Eliminar el unico nodo: la lista queda vacia y se puede volver a usar.
      lista.eliminar(lista.getCabeza());
      verificar(lista.estaVacia(), "eliminar el unico nodo deja la lista vacia");
      verificar(lista.getCabeza() == nullptr && lista.getCola() == nullptr, "cabeza y cola nulas al quedar vacia");
      lista.insertarFinal(new Dato(9));
      verificarIgual("9 ", recorridoAdelante(lista), "se puede insertar despues de vaciarla");

      lista.eliminar(nullptr);     // no debe fallar
      verificarIgual(1, static_cast<int>(lista.obtenerTamanio()), "eliminar(nullptr) no cambia nada");

      lista.insertarFinal(new Dato(10));
      lista.vaciar();
      verificar(lista.estaVacia(), "vaciar deja la lista vacia");
      verificarIgual(0, Dato::vivos, "vaciar libera todos los datos");
   }

   {
      // Al destruirse la lista (salir del bloque) tambien se libera la memoria.
      ListaDoble<Dato> lista;
      lista.insertarFinal(new Dato(1));
      lista.insertarFinal(new Dato(2));
      verificarIgual(2, Dato::vivos, "dos datos vivos dentro del bloque");
   }
   verificarIgual(0, Dato::vivos, "el destructor de la lista libera los datos");

   cerrarSeccion();
}

// =====================================================================
// 2. Utilidades: horario y formato
// =====================================================================
void pruebasUtilidadesHorario() {
   seccion("Utilidades: horario y formato");

   verificarIgual("05", dosDigitos(5), "dosDigitos(5)");
   verificarIgual("12", dosDigitos(12), "dosDigitos(12)");
   verificarIgual("07:05", formatoHora(425), "formatoHora(425)");
   verificarIgual("00:00", formatoHora(0), "formatoHora(0)");
   verificarIgual("23:59", formatoHora(1439), "formatoHora(1439)");
   verificarIgual("07:00-09:00", textoFranja(1), "textoFranja(1)");
   verificarIgual("19:00-21:00", textoFranja(7), "textoFranja(7)");
   verificarIgual("Domingo", nombreDia(0), "nombreDia(0)");
   verificarIgual("Lunes", nombreDia(1), "nombreDia(1)");
   verificarIgual("Sabado", nombreDia(6), "nombreDia(6)");
   verificarIgual("Dia invalido", nombreDia(9), "nombreDia(9)");

   verificarIgual(0, franjaDeMinuto(419), "06:59 no tiene franja");
   verificarIgual(1, franjaDeMinuto(420), "07:00 es franja 1");
   verificarIgual(1, franjaDeMinuto(539), "08:59 es franja 1");
   verificarIgual(2, franjaDeMinuto(540), "09:00 es franja 2");
   verificarIgual(7, franjaDeMinuto(1259), "20:59 es franja 7");
   verificarIgual(0, franjaDeMinuto(1260), "21:00 ya no hay clases");

   verificarIgual(420, inicioFranja(1), "inicio de la franja 1");
   verificarIgual(540, finFranja(1), "fin de la franja 1");
   verificarIgual(430, limitePuntual(1), "limite puntual franja 1 = 07:10");
   verificarIgual(530, inicioSalida(1), "inicio de salida franja 1 = 08:50");
   verificar(franjaValida(1) && franjaValida(7), "franjas 1 y 7 son validas");
   verificar(!franjaValida(0) && !franjaValida(8), "franjas 0 y 8 no son validas");
   verificar(franjaContiene(1, 420) && franjaContiene(1, 539), "franja 1 contiene 07:00 y 08:59");
   verificar(!franjaContiene(1, 540), "franja 1 no contiene 09:00");

   verificarIgual("PUNTUAL", RegistroAsistencia::estadoTexto(1, 425), "07:05 es PUNTUAL");
   verificarIgual("PUNTUAL", RegistroAsistencia::estadoTexto(1, 430), "07:10 todavia es PUNTUAL");
   verificarIgual("ATRASO", RegistroAsistencia::estadoTexto(1, 431), "07:11 es ATRASO");
   verificarIgual("AUSENTE", RegistroAsistencia::estadoTexto(1, -1), "sin ingreso es AUSENTE");

   cerrarSeccion();
}

// =====================================================================
// 3. Utilidades: validaciones de cedula, NRC y texto
// =====================================================================
void pruebasValidaciones() {
   seccion("Utilidades: cedula, NRC y texto");

   // --- Cedula ---
   verificar(motivoCedulaInvalida(CARLOS).empty(), "cedula valida 1710034065");
   verificar(motivoCedulaInvalida(ANA).empty(), "cedula valida 0912345675");
   verificar(motivoCedulaInvalida(ETHAM).empty(), "cedula valida 1005084395");
   verificar(contiene(motivoCedulaInvalida(""), "No ingreso nada"), "cedula vacia");
   verificar(contiene(motivoCedulaInvalida("17100abc65"), "solo debe tener numeros"), "cedula con letras");
   verificar(contiene(motivoCedulaInvalida("1710 34065"), "solo debe tener numeros"), "cedula con espacio");
   verificar(contiene(motivoCedulaInvalida("-171003406"), "solo debe tener numeros"), "cedula con simbolo");
   verificar(contiene(motivoCedulaInvalida("12345"), "exactamente 10 digitos"), "cedula corta");
   verificar(contiene(motivoCedulaInvalida("17100340650"), "exactamente 10 digitos"), "cedula larga");
   verificar(contiene(motivoCedulaInvalida("9910034065"), "provincia"), "provincia 99 invalida");
   verificar(contiene(motivoCedulaInvalida("0010034065"), "provincia"), "provincia 00 invalida");
   verificar(contiene(motivoCedulaInvalida("1760034065"), "tercer digito"), "tercer digito 6 invalido");
   verificar(contiene(motivoCedulaInvalida("1710034068"), "no es valida"), "digito verificador incorrecto");
   verificar(contiene(motivoCedulaInvalida("1710034068"), "deberia ser 5"), "el mensaje indica el digito esperado");

   // --- NRC ---
   verificar(motivoNrcInvalido("14872").empty(), "NRC valido de 5 digitos");
   verificar(motivoNrcInvalido("1234").empty(), "NRC valido de 4 digitos");
   verificar(motivoNrcInvalido("123456").empty(), "NRC valido de 6 digitos");
   verificar(contiene(motivoNrcInvalido(""), "No ingreso nada"), "NRC vacio");
   verificar(contiene(motivoNrcInvalido("12a45"), "solo debe tener numeros"), "NRC con letra");
   verificar(contiene(motivoNrcInvalido("123"), "entre 4 y 6 digitos"), "NRC muy corto");
   verificar(contiene(motivoNrcInvalido("1234567"), "entre 4 y 6 digitos"), "NRC muy largo");

   // --- Texto (nombres, apellidos, materia) ---
   verificar(motivoTextoInvalido("Carlos", "Nombres", 40, "Carlos").empty(), "nombre simple valido");
   verificar(motivoTextoInvalido("Estructura de Datos", "Materia", 50, "x").empty(), "texto con espacios simples valido");
   verificar(contiene(motivoTextoInvalido("", "Nombres", 40, "Carlos"), "no puede estar vacio"), "texto vacio");
   verificar(contiene(motivoTextoInvalido("Jo5e", "Nombres", 40, "Carlos"), "no puede contener numeros"), "texto con numero");
   verificar(contiene(motivoTextoInvalido("Jo5e", "Nombres", 40, "Carlos"), "'5'"), "el mensaje indica el caracter '5'");
   verificar(contiene(motivoTextoInvalido("Jose@", "Nombres", 40, "Carlos"), "simbolos"), "texto con simbolo");
   verificar(contiene(motivoTextoInvalido("Jose|Luis", "Nombres", 40, "Carlos"), "simbolos"), "el caracter | se rechaza");
   verificar(contiene(motivoTextoInvalido("Jose  Luis", "Nombres", 40, "Carlos"), "dos espacios seguidos"), "dos espacios seguidos");
   verificar(contiene(motivoTextoInvalido(" Jose", "Nombres", 40, "Carlos"), "empezar ni terminar"), "espacio al inicio");
   verificar(contiene(motivoTextoInvalido("Jose ", "Nombres", 40, "Carlos"), "empezar ni terminar"), "espacio al final");
   verificar(contiene(motivoTextoInvalido("Jos\xC3\xA9", "Nombres", 40, "Carlos"), "tildes"), "tilde rechazada");
   verificar(contiene(motivoTextoInvalido("Pe\xC3\xB1" "a", "Apellidos", 40, "Mendoza"), "enie"), "enie rechazada");
   verificar(contiene(motivoTextoInvalido(std::string(41, 'a'), "Nombres", 40, "Carlos"), "mas de 40"), "texto demasiado largo");
   verificar(contiene(motivoTextoInvalido("Jo5e", "Apellidos", 40, "Mendoza"), "Apellidos"), "el mensaje nombra el campo");
   verificar(contiene(motivoTextoInvalido("Jo5e", "Apellidos", 40, "Mendoza"), "Mendoza"), "el mensaje incluye el ejemplo");

   // --- Funciones basicas ---
   verificar(soloNumeros("12345"), "soloNumeros con digitos");
   verificar(!soloNumeros("12a45"), "soloNumeros con letra");
   verificar(!soloNumeros(""), "soloNumeros con vacio");
   verificarIgual("hola", limpiar("   hola \t\r\n"), "limpiar quita espacios de los extremos");
   verificarIgual("", limpiar("    "), "limpiar solo espacios");
   verificarIgual("a b", limpiar(" a b "), "limpiar conserva el espacio del medio");

   cerrarSeccion();
}

// =====================================================================
// 4. Utilidades: hora y fecha
// =====================================================================
void pruebasHoraYFecha() {
   seccion("Utilidades: hora y fecha");

   // --- Hora ---
   verificar(motivoHoraInvalida("07:05").empty(), "hora 07:05 valida");
   verificar(motivoHoraInvalida("00:00").empty(), "hora 00:00 valida");
   verificar(motivoHoraInvalida("23:59").empty(), "hora 23:59 valida");
   verificar(contiene(motivoHoraInvalida(""), "No ingreso nada"), "hora vacia");
   verificar(contiene(motivoHoraInvalida("7:5"), "Formato incorrecto"), "hora 7:5 sin ceros");
   verificar(contiene(motivoHoraInvalida("0705"), "Formato incorrecto"), "hora sin dos puntos");
   verificar(contiene(motivoHoraInvalida("ab:cd"), "solo debe tener numeros"), "hora con letras");
   verificar(contiene(motivoHoraInvalida("25:00"), "Las horas deben"), "hora 25:00");
   verificar(contiene(motivoHoraInvalida("07:75"), "Los minutos deben"), "minutos 75");
   verificarIgual(425, horaAMinutos("07:05"), "07:05 -> 425");
   verificarIgual(0, horaAMinutos("00:00"), "00:00 -> 0");
   verificarIgual(1439, horaAMinutos("23:59"), "23:59 -> 1439");

   // --- Fecha ---
   verificar(motivoFechaInvalida("05/11/2026").empty(), "fecha 05/11/2026 valida");
   verificar(motivoFechaInvalida("29/02/2024").empty(), "29/02/2024 existe (anio bisiesto)");
   verificar(contiene(motivoFechaInvalida(""), "No ingreso nada"), "fecha vacia");
   verificar(contiene(motivoFechaInvalida("2026-11-05"), "Formato incorrecto"), "fecha con guiones");
   verificar(contiene(motivoFechaInvalida("5/11/2026"), "Formato incorrecto"), "fecha sin cero");
   verificar(contiene(motivoFechaInvalida("ab/11/2026"), "solo debe tener numeros"), "fecha con letras");
   verificar(contiene(motivoFechaInvalida("01/13/2026"), "El mes debe"), "mes 13");
   verificar(contiene(motivoFechaInvalida("01/00/2026"), "El mes debe"), "mes 00");
   verificar(contiene(motivoFechaInvalida("01/01/1999"), "El anio debe"), "anio 1999 fuera de rango");
   verificar(contiene(motivoFechaInvalida("01/01/2101"), "El anio debe"), "anio 2101 fuera de rango");
   verificar(contiene(motivoFechaInvalida("29/02/2026"), "solo tiene 28"), "29/02/2026 no existe");
   verificar(contiene(motivoFechaInvalida("31/04/2026"), "solo tiene 30"), "31/04 no existe");
   verificar(contiene(motivoFechaInvalida("32/01/2026"), "solo tiene 31"), "dia 32");
   verificar(contiene(motivoFechaInvalida("00/01/2026"), "solo tiene 31"), "dia 00");
   verificar(validarFecha("05/11/2026"), "validarFecha true");
   verificar(!validarFecha("31/02/2026"), "validarFecha false");

   // --- Dia de la semana (0 = domingo ... 6 = sabado) ---
   verificarIgual(4, diaDeLaSemana("05/11/2026"), "05/11/2026 es jueves");
   verificarIgual(1, diaDeLaSemana("02/11/2026"), "02/11/2026 es lunes");
   verificarIgual(0, diaDeLaSemana("08/11/2026"), "08/11/2026 es domingo");
   verificarIgual(6, diaDeLaSemana("01/01/2000"), "01/01/2000 fue sabado");
   verificarIgual(4, diaDeLaSemana("29/02/2024"), "29/02/2024 fue jueves");

   cerrarSeccion();
}

// =====================================================================
// 5. Entidades
// =====================================================================
void pruebasEntidades() {
   seccion("Entidades (Docente, Curso, RegistroAsistencia)");

   Docente docente(CARLOS, "Carlos", "Mendoza");
   verificarIgual(CARLOS, docente.getCedula(), "cedula del docente");
   verificarIgual("Carlos Mendoza", docente.nombreCompleto(), "nombre completo");

   Curso curso("14872", "Estructura de Datos");
   verificar(!curso.tieneDocente(), "un curso nuevo no tiene docente");
   curso.asignarDocente(CARLOS);
   verificar(curso.tieneDocente(), "despues de asignar tiene docente");
   curso.asignarDocente("");
   verificar(!curso.tieneDocente(), "asignar cadena vacia quita el docente");

   verificar(!curso.tieneHorario(1, 1), "curso nuevo sin horarios");
   curso.agregarHorario(1, 1);
   curso.agregarHorario(3, 5);
   verificar(curso.tieneHorario(1, 1), "tiene Lunes franja 1");
   verificar(curso.tieneHorario(3, 5), "tiene Miercoles franja 5");
   verificar(!curso.tieneHorario(1, 2), "no tiene Lunes franja 2");
   verificar(!curso.tieneHorario(2, 1), "no tiene Martes franja 1");
   verificarIgual(2, static_cast<int>(curso.getHorarios().obtenerTamanio()), "dos horarios guardados");

   RegistroAsistencia registro("02/11/2026", "14872", CARLOS, 1, 425, -1);
   verificar(registro.tieneIngreso(), "el registro tiene ingreso");
   verificar(!registro.tieneSalida(), "todavia no tiene salida");
   verificarIgual("PUNTUAL", registro.getEstado(), "estado PUNTUAL");
   registro.registrarSalida(535);
   verificar(registro.tieneSalida(), "ahora tiene salida");
   verificarIgual(535, registro.getHoraSalida(), "hora de salida guardada");

   RegistroAsistencia atrasado("02/11/2026", "14872", CARLOS, 1, 440, -1);
   verificarIgual("ATRASO", atrasado.getEstado(), "07:20 es ATRASO");

   cerrarSeccion();
}

// =====================================================================
// 6. Sistema: docentes y cursos (insertar / buscar)
// =====================================================================
void pruebasSistemaDocentesYCursos() {
   seccion("Sistema: insertar y buscar docentes y cursos");

   Sistema s(ARCHIVO);

   // --- Docentes ---
   verificar(s.registrarDocente(CARLOS, "Carlos", "Mendoza"), "registrar docente valido");
   verificarIgual(1, static_cast<int>(s.getDocentes().obtenerTamanio()), "hay 1 docente");
   verificar(!s.registrarDocente(CARLOS, "Otro", "Nombre"), "no se repite la cedula");
   verificar(contiene(s.getMensaje(), "Ya existe"), "mensaje de cedula repetida");
   verificar(!s.registrarDocente("123", "Ana", "Paredes"), "cedula invalida rechazada");
   verificar(contiene(s.getMensaje(), "exactamente 10 digitos"), "mensaje de cedula invalida");
   verificar(!s.registrarDocente(ANA, "An4", "Paredes"), "nombre con numero rechazado");
   verificar(contiene(s.getMensaje(), "Nombres"), "el mensaje nombra el campo Nombres");
   verificar(!s.registrarDocente(ANA, "Ana", ""), "apellido vacio rechazado");
   verificar(contiene(s.getMensaje(), "Apellidos"), "el mensaje nombra el campo Apellidos");
   verificarIgual(1, static_cast<int>(s.getDocentes().obtenerTamanio()), "los rechazados no se guardaron");

   verificar(s.obtenerDocente(CARLOS) != nullptr, "buscar docente existente");
   verificar(s.obtenerDocente(ANA) == nullptr, "buscar docente inexistente da nullptr");
   verificarIgual("Carlos Mendoza", s.obtenerDocente(CARLOS)->nombreCompleto(), "datos del docente encontrado");

   // --- Cursos ---
   verificar(s.crearCurso("14872", "Estructura de Datos"), "crear curso valido");
   verificar(!s.crearCurso("14872", "Otra Materia"), "no se repite el NRC");
   verificar(contiene(s.getMensaje(), "Ya existe"), "mensaje de NRC repetido");
   verificar(!s.crearCurso("12", "Redes"), "NRC invalido rechazado");
   verificar(!s.crearCurso("20001", "Redes5"), "materia con numero rechazada");
   verificar(contiene(s.getMensaje(), "Materia"), "el mensaje nombra el campo Materia");
   verificarIgual(1, static_cast<int>(s.getCursos().obtenerTamanio()), "hay 1 curso");
   verificar(s.obtenerCurso("14872") != nullptr, "buscar curso existente");
   verificar(s.obtenerCurso("99999") == nullptr, "buscar curso inexistente da nullptr");
   verificar(!s.obtenerCurso("14872")->tieneDocente(), "curso nuevo sin docente");

   cerrarSeccion();
}

// =====================================================================
// 7. Sistema: asignar docente, horarios y cruces
// =====================================================================
void pruebasSistemaHorarios() {
   seccion("Sistema: asignar docente, horarios y cruces");

   Sistema s(ARCHIVO);
   s.registrarDocente(CARLOS, "Carlos", "Mendoza");
   s.registrarDocente(ANA, "Ana", "Paredes");
   s.crearCurso("14872", "Estructura de Datos");
   s.crearCurso("16210", "Redes de Datos");

   // --- Asignar docente ---
   verificar(s.asignarDocente("14872", CARLOS), "asignar docente a un curso");
   verificarIgual(CARLOS, s.obtenerCurso("14872")->getCedulaDocente(), "el curso guarda la cedula");
   verificar(!s.asignarDocente("99999", CARLOS), "asignar a un NRC inexistente");
   verificar(contiene(s.getMensaje(), "No existe un curso"), "mensaje de NRC inexistente");
   verificar(!s.asignarDocente("14872", ETHAM), "asignar un docente inexistente");
   verificar(contiene(s.getMensaje(), "No existe un docente"), "mensaje de docente inexistente");
   verificar(!s.asignarDocente("14872", CARLOS), "asignar el mismo docente otra vez");
   verificar(contiene(s.getMensaje(), "ya esta asignado"), "mensaje de docente repetido");

   // --- Agregar horario ---
   verificar(s.agregarHorario("14872", 1, 1), "agregar Lunes franja 1");
   verificar(!s.agregarHorario("14872", 1, 1), "no se repite el mismo horario");
   verificar(contiene(s.getMensaje(), "ya tiene asignado"), "mensaje de horario repetido");
   verificar(!s.agregarHorario("14872", 0, 1), "dia 0 invalido");
   verificar(contiene(s.getMensaje(), "entre 1 (Lunes) y 5 (Viernes)"), "mensaje de dia invalido");
   verificar(!s.agregarHorario("14872", 6, 1), "dia 6 (sabado) invalido: no hay clases");
   verificar(!s.agregarHorario("14872", 7, 1), "dia 7 invalido");
   verificar(!s.agregarHorario("14872", 1, 0), "franja 0 invalida");
   verificar(contiene(s.getMensaje(), "entre 1 y 7"), "mensaje de franja invalida");
   verificar(!s.agregarHorario("14872", 1, 8), "franja 8 invalida");
   verificar(!s.agregarHorario("99999", 1, 1), "horario a un NRC inexistente");
   verificarIgual(1, static_cast<int>(s.obtenerCurso("14872")->getHorarios().obtenerTamanio()), "solo 1 horario guardado");

   // --- Cruces de horario del mismo docente ---
   s.asignarDocente("16210", CARLOS);
   verificar(!s.agregarHorario("16210", 1, 1), "cruce: Carlos ya dicta 14872 el Lunes franja 1");
   verificar(contiene(s.getMensaje(), "Cruce de horarios"), "mensaje de cruce");
   verificar(contiene(s.getMensaje(), "14872"), "el mensaje indica el NRC que choca");
   verificar(s.agregarHorario("16210", 1, 2), "sin cruce: Lunes franja 2");
   verificar(s.agregarHorario("16210", 2, 1), "sin cruce: otro dia");

   // Cruce al asignar: el curso ya tiene horario y se le asigna un docente ocupado.
   s.crearCurso("15033", "Programacion Avanzada");
   s.agregarHorario("15033", 1, 1);                       // sin docente: no hay cruce posible
   verificar(!s.asignarDocente("15033", CARLOS), "cruce al asignar: Carlos ya tiene Lunes franja 1");
   verificar(contiene(s.getMensaje(), "Cruce de horarios"), "mensaje de cruce al asignar");
   verificar(!s.obtenerCurso("15033")->tieneDocente(), "no se asigno por el cruce");
   verificar(s.asignarDocente("15033", ANA), "otro docente libre si puede");

   cerrarSeccion();
}

// =====================================================================
// 8. Sistema: ingreso y salida (las horas avanzan en orden, como en la realidad)
// =====================================================================
void pruebasSistemaAsistencia() {
   seccion("Sistema: registrar ingreso y salida");

   Sistema s(ARCHIVO);
   cargarBase(s);
   const std::string lunes = "02/11/2026";

   // --- Ingreso ---
   verificar(s.registrarIngreso(CARLOS, 1, 425, lunes), "ingreso puntual a las 07:05");
   verificar(contiene(s.getMensaje(), "PUNTUAL"), "estado PUNTUAL en el mensaje");
   verificarIgual(1, static_cast<int>(s.getRegistros().obtenerTamanio()), "se guardo 1 registro");
   verificar(!s.registrarIngreso(CARLOS, 1, 428, lunes), "no se puede ingresar dos veces");
   verificar(contiene(s.getMensaje(), "Ya registro su ingreso"), "mensaje de ingreso repetido");

   verificar(s.registrarIngreso(ANA, 1, 435, lunes), "ingreso con atraso a las 07:15");
   verificar(contiene(s.getMensaje(), "ATRASO"), "estado ATRASO en el mensaje");

   verificar(!s.registrarIngreso(CARLOS, 0, 425, "01/11/2026"), "domingo: no hay clases");
   verificar(contiene(s.getMensaje(), "Error: es domingo"), "mensaje de domingo");
   verificar(!s.registrarIngreso(CARLOS, 1, 360, lunes), "06:00: fuera de horario");
   verificar(contiene(s.getMensaje(), "Fuera del horario"), "mensaje de fuera de horario");
   verificar(!s.registrarIngreso(ETHAM, 1, 425, lunes), "docente no registrado");
   verificar(contiene(s.getMensaje(), "No existe un docente"), "mensaje de docente no registrado");
   verificar(!s.registrarIngreso("123", 1, 425, lunes), "cedula invalida");
   verificar(contiene(s.getMensaje(), "exactamente 10 digitos"), "mensaje de cedula invalida");

   // --- Salida ---
   verificar(!s.registrarSalida(CARLOS, 1, 510, lunes), "08:30: todavia no es hora de salida");
   verificar(contiene(s.getMensaje(), "La salida solo se puede registrar"), "mensaje de salida temprana");
   verificar(s.registrarSalida(CARLOS, 1, 535, lunes), "salida a las 08:55");
   verificar(!s.registrarSalida(CARLOS, 1, 536, lunes), "no se puede salir dos veces");
   verificar(contiene(s.getMensaje(), "Ya registro su salida"), "mensaje de salida repetida");

   // Segunda franja de Carlos (09:00-11:00).
   verificar(s.registrarIngreso(CARLOS, 1, 545, lunes), "ingreso en la franja 2 a las 09:05");

   Sistema otro(ARCHIVO);
   cargarBase(otro);
   verificar(!otro.registrarSalida(CARLOS, 1, 535, lunes), "salida sin ingreso previo");
   verificar(contiene(otro.getMensaje(), "No tiene un ingreso registrado"), "mensaje de salida sin ingreso");
   // No se puede ingresar en los ultimos 10 minutos de la franja.
   verificar(!otro.registrarIngreso(CARLOS, 1, 655, lunes), "10:55: ya es horario de salida");
   verificar(contiene(otro.getMensaje(), "horario de salida"), "mensaje de horario de salida");
   verificar(!otro.registrarIngreso(CARLOS, 1, 1260, lunes), "21:00: fuera de horario");
   // Otro dia (avanza el reloj: por eso va en un sistema aparte).
   verificar(!otro.registrarIngreso(CARLOS, 2, 425, "03/11/2026"), "martes: no tiene clase");
   verificar(contiene(otro.getMensaje(), "No tiene clase asignada"), "mensaje de sin clase");

   // --- El registro guardado tiene los datos correctos ---
   const RegistroAsistencia* primero = s.getRegistros().getCabeza()->dato;
   verificarIgual(lunes, primero->getFecha(), "fecha del registro");
   verificarIgual("14872", primero->getNrc(), "NRC del registro");
   verificarIgual(425, primero->getHoraIngreso(), "hora de ingreso del registro");
   verificarIgual(535, primero->getHoraSalida(), "hora de salida del registro");
   verificarIgual("PUNTUAL", primero->getEstado(), "estado del registro");

   cerrarSeccion();
}

// =====================================================================
// 8b. Sistema: controles de fecha y hora (fines de semana, feriados,
//     tolerancia de salida y bandera activo)
// =====================================================================
void pruebasControlesFecha() {
   seccion("Sistema: fines de semana, feriados, tolerancia y bandera activo");

   const std::string FERIADOS = "pruebas_feriados_tmp.txt";
   const std::string lunes = "09/11/2026";        // lunes que no es feriado

   // --- Fines de semana ---
   {
      Sistema s(ARCHIVO, FERIADOS);
      cargarBase(s);
      verificar(!s.registrarIngreso(CARLOS, 6, 425, "07/11/2026"), "sabado rechazado");
      verificarIgual("Error: es sabado, no hay clases", s.getMensaje(), "mensaje de sabado");
      verificar(!s.registrarIngreso(CARLOS, 0, 425, "08/11/2026"), "domingo rechazado");
      verificarIgual("Error: es domingo, no hay clases", s.getMensaje(), "mensaje de domingo");
      verificar(!s.registrarSalida(CARLOS, 6, 535, "07/11/2026"), "salida en sabado rechazada");
      verificar(s.validarDiaLaborable(lunes, 1), "un lunes normal es laborable");
   }

   // --- Feriados: si no existe el archivo se crea con los de Ecuador ---
   std::remove(FERIADOS.c_str());
   {
      Sistema s(ARCHIVO, FERIADOS);
      cargarBase(s);
      verificarIgual(14, s.cargarFeriados(), "se crean y cargan 14 feriados por defecto");
      std::string nombre;
      verificar(s.esFeriado("25/12/2026", nombre), "25/12/2026 es feriado");
      verificarIgual("Navidad", nombre, "nombre del feriado 25/12");
      verificar(s.esFeriado("25/12/2030", nombre), "25/12 es feriado todos los anios");
      verificar(s.esFeriado("16/02/2026", nombre), "16/02/2026 es Carnaval");
      verificar(!s.esFeriado("16/02/2027", nombre), "16/02/2027 no es feriado (solo ese anio)");
      verificar(s.esFeriado("08/02/2027", nombre), "08/02/2027 es Carnaval");
      verificar(!s.esFeriado(lunes, nombre), "09/11/2026 no es feriado");
      verificar(!s.registrarIngreso(CARLOS, 5, 425, "25/12/2026"), "ingreso en Navidad rechazado");
      verificarIgual("Error: es feriado (25/12 Navidad)", s.getMensaje(), "mensaje de feriado");
      verificar(!s.registrarIngreso(CARLOS, 1, 425, "02/11/2026"), "ingreso en Dia de Difuntos rechazado");
      verificar(contiene(s.getMensaje(), "Dia de Difuntos"), "mensaje con el nombre del feriado");
   }
   // Feriado asignado por la universidad (el archivo no termina en salto de linea a proposito).
   escribirArchivo(FERIADOS, "25/12|Navidad");
   {
      Sistema s(ARCHIVO, FERIADOS);
      s.cargarFeriados();
      verificar(s.agregarFeriado(lunes, "Aniversario"), "asignar feriado de la universidad");
      verificar(!s.validarDiaLaborable(lunes, 1), "ese dia ya no es laborable");
      verificar(!s.agregarFeriado(lunes, "Otro"), "fecha que ya es feriado rechazada");
      verificar(!s.agregarFeriado("14/11/2026", "Sabado"), "fin de semana rechazado");
      verificar(!s.agregarFeriado("31/02/2026", "Prueba"), "fecha invalida rechazada");
      verificar(!s.agregarFeriado("10/11/2026", ""), "motivo vacio rechazado");
   }
   {
      Sistema s(ARCHIVO, FERIADOS);
      std::string nombre;
      verificarIgual(2, s.cargarFeriados(), "el feriado asignado se conserva en el archivo");
      verificar(s.esFeriado(lunes, nombre), "sigue siendo feriado al volver a cargar");
      verificar(contiene(nombre, "decreto de la universidad"), "el nombre aclara que lo decreto la universidad");
   }
   // --- Ausencias automaticas ---
   std::remove(FERIADOS.c_str());
   {
      Sistema s(ARCHIVO, FERIADOS);
      s.cargarFeriados();
      s.registrarDocente(CARLOS, "Carlos", "Mendoza");
      s.crearCurso("14872", "Estructura de Datos");
      s.asignarDocente("14872", CARLOS);
      s.agregarHorario("14872", 1, 1);
      s.agregarHorario("14872", 1, 2);
      verificarIgual(0, s.revisarAusencias(lunes, 400), "la primera revision solo marca el inicio");
      verificarIgual(0, s.revisarAusencias(lunes, 539), "08:59: la clase aun no termina");
      verificarIgual(1, s.revisarAusencias(lunes, 540), "09:00: la clase termino sin ingreso");
      verificarIgual(0, s.revisarAusencias(lunes, 541), "la ausencia no se repite");
      verificar(!s.registrarIngreso(CARLOS, 1, 480, lunes), "marcado AUSENTE no puede registrar ingreso");
      verificar(s.registrarIngreso(CARLOS, 1, 545, lunes), "ingreso en la segunda clase");
      verificarIgual(0, s.revisarAusencias(lunes, 1300), "la clase con ingreso no es ausencia");
      verificarIgual(2, s.revisarAusencias("17/11/2026", 600), "una semana despues: 2 ausencias mas");
      verificar(s.consultarAsistencia(CARLOS), "consulta con ausencias");
      verificarIgual(3, s.getConsultaAusencias(), "3 ausencias en el resumen");
      verificarIgual(25, static_cast<int>(s.getPorcentajePuntualidad()), "1 puntual de 4 clases");
      verificarIgual(0, s.registrarAusencias("02/11/2026", 0, "02/11/2026", 1300), "en feriado no hay ausencias");
      verificarIgual(0, s.registrarAusencias("14/11/2026", 0, "15/11/2026", 1300), "en fin de semana tampoco");
      verificar(s.guardar(), "guardar con ausencias");
   }
   {
      Sistema s(ARCHIVO, FERIADOS);
      verificarIgual(0, s.cargar(), "las ausencias se cargan sin errores");
      verificarIgual("17/11/2026", s.getUltimaRevision(), "se conserva la ultima revision");
   }
   verificarIgual("01/01/2027", fechaSiguiente("31/12/2026"), "dia siguiente: cambio de anio");
   verificarIgual("29/02/2028", fechaSiguiente("28/02/2028"), "dia siguiente: anio bisiesto");
   std::remove(ARCHIVO.c_str());
   // --- Feriado declarado con un docente en clase: puede salir, pero nadie mas ingresa ---
   std::remove(FERIADOS.c_str());
   {
      Sistema s(ARCHIVO, FERIADOS);
      s.cargarFeriados();
      cargarBase(s);
      verificar(s.registrarIngreso(CARLOS, 1, 425, lunes), "ingreso antes de declarar el feriado");
      verificar(s.agregarFeriado(lunes, "Emergencia"), "el dia se declara feriado");
      verificar(s.registrarSalida(CARLOS, 1, 540, lunes), "quien ya estaba en clase registra su salida");
      verificar(!s.registrarIngreso(CARLOS, 1, 541, lunes), "despues ya nadie puede ingresar");
      verificar(!s.registrarSalida(CARLOS, 1, 541, lunes), "sin clase activa la salida se rechaza");
      verificar(contiene(s.getMensaje(), "es feriado"), "el motivo es el feriado");
   }
   // --- Simulacion: los cambios son temporales y los datos reales se recuperan ---
   std::remove(FERIADOS.c_str());
   {
      Sistema s(ARCHIVO, FERIADOS);
      s.cargarFeriados();
      cargarBase(s);
      verificar(s.iniciarSimulacion(), "iniciar la simulacion guarda los datos reales");
      s.registrarIngreso(CARLOS, 1, 425, lunes);
      s.registrarAusencias(lunes, 0, lunes, 1300);
      s.agregarFeriado("10/11/2026", "Prueba");
      verificar(!s.getRegistros().estaVacia(), "durante la simulacion hay registros en memoria");
      verificar(s.guardar(), "guardar en simulacion no da error");
      {
         Sistema otro(ARCHIVO, FERIADOS);
         otro.cargar();
         verificar(otro.getRegistros().estaVacia(), "el archivo no tiene los registros simulados");
         verificarIgual(14, otro.cargarFeriados(), "feriados.txt no tiene el feriado simulado");
      }
      verificar(s.formatear(), "formatear en simulacion solo vacia la memoria");
      verificar(s.terminarSimulacion(), "volver a la hora real");
      verificar(!s.isSimulando(), "la simulacion termino");
      verificar(s.obtenerDocente(CARLOS) != nullptr, "se recuperaron los docentes reales");
      verificar(s.getRegistros().estaVacia(), "los registros simulados se descartaron");
      std::string nombre;
      verificar(!s.esFeriado("10/11/2026", nombre), "el feriado simulado se descarto");
   }
   std::remove(ARCHIVO.c_str());
   // Archivo de feriados con lineas danadas: se ignoran y se avisa.
   escribirArchivo(FERIADOS, "# comentario\n25/12|Navidad\n31/02|No existe\n01/01\n15/08/2026|Prueba\n");
   {
      Sistema s(ARCHIVO, FERIADOS);
      verificarIgual(2, s.cargarFeriados(), "solo 2 feriados validos");
      verificarIgual(2, static_cast<int>(s.getAvisos().obtenerTamanio()), "2 lineas de feriados ignoradas");
   }
   std::remove(FERIADOS.c_str());

   // --- Tolerancia de salida (franja 1: 07:00-09:00, fin = 540) ---
   {
      Sistema s(ARCHIVO, FERIADOS);
      cargarBase(s);
      s.registrarIngreso(CARLOS, 1, 425, lunes);
      verificar(s.getRegistros().getCabeza()->dato->isActivo(), "al registrar el ingreso queda activo");
      verificar(!s.registrarSalida(CARLOS, 1, 529, lunes), "fin - 11 (08:49) rechazado");
      verificar(contiene(s.getMensaje(), "entre las 08:50 y las 09:10"), "el mensaje indica el rango permitido");
      verificar(s.registrarSalida(CARLOS, 1, 530, lunes), "fin - 10 (08:50) aceptado");
      verificar(!s.getRegistros().getCabeza()->dato->isActivo(), "al registrar la salida activo = false");
   }
   {
      Sistema s(ARCHIVO, FERIADOS);
      cargarBase(s);
      s.registrarIngreso(CARLOS, 1, 425, lunes);
      // A las 09:05 la hora ya es de la franja 2, pero la salida busca el registro activo.
      verificar(!s.registrarIngreso(CARLOS, 1, 545, lunes), "no ingresa a la franja 2 con la franja 1 activa");
      verificar(contiene(s.getMensaje(), "Registre primero su salida"), "mensaje de clase activa");
      verificar(s.registrarSalida(CARLOS, 1, 550, lunes), "fin + 10 (09:10) aceptado");
      verificar(contiene(s.getMensaje(), "14872"), "la salida fue del NRC de la franja 1");
      verificar(s.registrarIngreso(CARLOS, 1, 550, lunes), "despues de salir si ingresa a la franja 2");
   }
   {
      Sistema s(ARCHIVO, FERIADOS);
      cargarBase(s);
      s.registrarIngreso(CARLOS, 1, 425, lunes);
      verificar(!s.registrarSalida(CARLOS, 1, 551, lunes), "fin + 11 (09:11) rechazado");
      verificar(contiene(s.getMensaje(), "SIN SALIDA"), "el registro queda SIN SALIDA");
      const RegistroAsistencia* r = s.getRegistros().getCabeza()->dato;
      verificar(!r->isActivo() && r->esSinSalida(), "SIN SALIDA: activo = false y sin hora de salida");
   }
   {
      Sistema s(ARCHIVO, FERIADOS);
      cargarBase(s);
      s.registrarIngreso(CARLOS, 1, 425, lunes);
      verificarIgual(0, s.cerrarRegistrosVencidos(lunes, 550), "a las 09:10 sigue activo");
      verificarIgual(1, s.cerrarRegistrosVencidos(lunes, 551), "a las 09:11 se cierra como SIN SALIDA");
      verificar(s.getRegistros().getCabeza()->dato->esSinSalida(), "esSinSalida despues de cerrar");
      s.registrarIngreso(ANA, 1, 425, lunes);
      verificarIgual(1, s.cerrarRegistrosVencidos("10/11/2026", 420), "al dia siguiente se cierra aunque sea temprano");
   }

   // --- La bandera activo se guarda y se carga (y los archivos viejos siguen funcionando) ---
   {
      Sistema s(ARCHIVO, FERIADOS);
      cargarBase(s);
      s.registrarIngreso(CARLOS, 1, 425, lunes);
      s.registrarIngreso(ANA, 1, 425, lunes);
      s.registrarSalida(ANA, 1, 535, lunes);
      s.guardar();
   }
   {
      Sistema s(ARCHIVO, FERIADOS);
      verificarIgual(0, s.cargar(), "archivo con bandera activo: 0 lineas ignoradas");
      verificar(s.getRegistros().getCabeza()->dato->isActivo(), "el registro de Carlos se cargo activo");
      verificar(!s.getRegistros().getCola()->dato->isActivo(), "el registro de Ana se cargo inactivo");
   }
   escribirArchivo(ARCHIVO,
      "D|1710034065|Carlos|Mendoza\n"
      "C|14872|Estructura de Datos|1710034065\n"
      "H|14872|1|1\n"
      "H|14872|6|2\n"                                     // sabado: ya no se acepta
      "R|09/11/2026|14872|1710034065|1|425|-|PUNTUAL\n"   // formato viejo, sin activo
      "R|09/11/2026|14872|1710034065|1|425|-|PUNTUAL|2\n"); // bandera invalida
   {
      Sistema s(ARCHIVO, FERIADOS);
      verificarIgual(2, s.cargar(), "horario de sabado y bandera invalida ignorados");
      verificarIgual(1, static_cast<int>(s.getRegistros().obtenerTamanio()), "el registro viejo se cargo");
      verificar(s.getRegistros().getCabeza()->dato->isActivo(), "registro viejo sin salida queda activo");
   }
   std::remove(ARCHIVO.c_str());

   cerrarSeccion();
}

// =====================================================================
// 8c. Arbol binario de busqueda (AVL) de docentes
// =====================================================================
void pruebasArbol() {
   seccion("Arbol binario de busqueda (AVL) de docentes por cedula");

   for (int i = 1; i <= 3; ++i)
      verificar(motivoCedulaInvalida(cedulaNumero(i)).empty(), "la cedula de prueba " + cedulaNumero(i) + " es valida");

   Sistema s(ARCHIVO);
   verificar(s.getRaizArbol() == nullptr, "arbol vacio al iniciar");
   int comparaciones = -1;
   verificar(s.buscarEnArbol(CARLOS, comparaciones) == nullptr, "buscar en arbol vacio da nullptr");
   verificarIgual(0, comparaciones, "arbol vacio: 0 comparaciones");

   // --- Insertar 1..7 en orden: sin balancear seria una lista; con AVL queda perfecto ---
   for (int i = 1; i <= 7; ++i) s.registrarDocente(cedulaNumero(i), "Docente", "Prueba");
   std::string esperado;
   for (int i = 1; i <= 7; ++i) esperado += cedulaNumero(i) + " ";
   verificarIgual(esperado, inorden(s.getRaizArbol()), "inorden sale ordenado por cedula");
   verificarIgual(7, s.contarNodosArbol(s.getRaizArbol()), "7 nodos en el arbol");
   verificarIgual(3, s.alturaArbol(s.getRaizArbol()), "altura 3 (balanceado, no 7)");
   verificarIgual(cedulaNumero(4), s.getRaizArbol()->getDocente()->getCedula(), "la raiz es la cedula del medio");
   verificar(esAvl(s, s.getRaizArbol()), "cumple la propiedad AVL");

   // --- Buscar existente e inexistente ---
   const Docente* d = s.buscarEnArbol(cedulaNumero(4), comparaciones);
   verificar(d != nullptr && d->getCedula() == cedulaNumero(4), "buscar la raiz");
   verificarIgual(1, comparaciones, "la raiz se encuentra con 1 comparacion");
   d = s.buscarEnArbol(cedulaNumero(5), comparaciones);
   verificar(d != nullptr && d->getCedula() == cedulaNumero(5), "buscar una hoja");
   verificarIgual(3, comparaciones, "una hoja se encuentra con 3 comparaciones");
   verificarIgual(cedulaNumero(4) + " -> " + cedulaNumero(6) + " -> " + cedulaNumero(5),
                  s.caminoEnArbol(cedulaNumero(5)), "camino recorrido hasta la hoja");
   verificar(s.buscarEnArbol(cedulaNumero(9), comparaciones) == nullptr, "cedula inexistente da nullptr");
   verificarIgual(3, comparaciones, "la busqueda fallida baja hasta una hoja");
   verificar(s.obtenerDocente(cedulaNumero(2)) != nullptr, "obtenerDocente usa el arbol");
   verificar(!s.registrarDocente(cedulaNumero(2), "Otro", "Docente"), "no se repite una cedula");
   verificarIgual(7, s.contarNodosArbol(s.getRaizArbol()), "el repetido no entra al arbol");

   // Arbol: 4(2(1,3), 6(5,7))
   // --- Eliminar una hoja ---
   verificar(s.eliminarDocente(cedulaNumero(1)), "eliminar hoja (1)");
   verificar(s.obtenerDocente(cedulaNumero(1)) == nullptr, "la hoja ya no esta");
   verificarIgual(6, s.contarNodosArbol(s.getRaizArbol()), "quedan 6 nodos");
   verificar(esAvl(s, s.getRaizArbol()), "sigue siendo AVL tras eliminar la hoja");
   // Arbol: 4(2(-,3), 6(5,7))
   // --- Eliminar un nodo con un hijo ---
   verificar(s.eliminarDocente(cedulaNumero(2)), "eliminar nodo con un hijo (2)");
   verificar(s.obtenerDocente(cedulaNumero(2)) == nullptr, "el nodo con un hijo ya no esta");
   verificar(s.obtenerDocente(cedulaNumero(3)) != nullptr, "su hijo (3) sigue en el arbol");
   verificarIgual(cedulaNumero(3), s.getRaizArbol()->getIzquierdo()->getDocente()->getCedula(), "el hijo subio a su lugar");
   verificar(esAvl(s, s.getRaizArbol()), "sigue siendo AVL tras eliminar con un hijo");
   // Arbol: 4(3, 6(5,7))
   // --- Eliminar un nodo con dos hijos (la raiz): la reemplaza su sucesor (5) ---
   verificar(s.eliminarDocente(cedulaNumero(4)), "eliminar nodo con dos hijos (4)");
   verificar(s.obtenerDocente(cedulaNumero(4)) == nullptr, "el nodo con dos hijos ya no esta");
   verificarIgual(cedulaNumero(5), s.getRaizArbol()->getDocente()->getCedula(), "el sucesor inorden (5) es la nueva raiz");
   esperado = cedulaNumero(3) + " " + cedulaNumero(5) + " " + cedulaNumero(6) + " " + cedulaNumero(7) + " ";
   verificarIgual(esperado, inorden(s.getRaizArbol()), "inorden correcto tras eliminar");
   verificar(esAvl(s, s.getRaizArbol()), "sigue siendo AVL tras eliminar con dos hijos");
   verificarIgual(static_cast<int>(s.getDocentes().obtenerTamanio()), s.contarNodosArbol(s.getRaizArbol()),
                  "arbol y lista tienen la misma cantidad de docentes");
   for (int i = 3; i <= 7; ++i)
      if (i != 4) verificar(s.obtenerDocente(cedulaNumero(i)) != nullptr, "sigue encontrandose " + cedulaNumero(i));

   // --- Muchos docentes: la altura se mantiene pequenia ---
   Sistema grande(ARCHIVO);
   for (int i = 1; i <= 100; ++i) grande.registrarDocente(cedulaNumero(i * 37 % 101), "Docente", "Prueba");
   verificarIgual(100, grande.contarNodosArbol(grande.getRaizArbol()), "100 docentes en el arbol");
   verificar(grande.alturaArbol(grande.getRaizArbol()) <= 9, "altura <= 9 con 100 docentes (AVL)");
   verificar(esAvl(grande, grande.getRaizArbol()), "el arbol grande es AVL");
   for (int i = 2; i <= 100; i += 2) grande.eliminarDocente(cedulaNumero(i * 37 % 101));
   verificarIgual(50, grande.contarNodosArbol(grande.getRaizArbol()), "50 docentes tras eliminar la mitad");
   verificar(esAvl(grande, grande.getRaizArbol()), "sigue siendo AVL tras eliminar la mitad");

   // --- Cargar el archivo arma el arbol; formatear lo vacia ---
   {
      Sistema a(ARCHIVO);
      cargarBase(a);
      a.guardar();
   }
   {
      Sistema b(ARCHIVO);
      b.cargar();
      verificarIgual(2, b.contarNodosArbol(b.getRaizArbol()), "al cargar el archivo se arma el arbol");
      verificar(b.obtenerDocente(ANA) != nullptr, "el arbol cargado encuentra a Ana");
      b.formatear();
      verificar(b.getRaizArbol() == nullptr, "formatear vacia el arbol");
      verificar(b.obtenerDocente(ANA) == nullptr, "despues de formatear no se encuentra nada");
   }
   std::remove(ARCHIVO.c_str());

   cerrarSeccion();
}

// =====================================================================
// 8d. Tabla hash de asistencia por cedula
// =====================================================================
void pruebasHash() {
   seccion("Tabla hash de asistencia por cedula");

   // --- Funcion hash: siempre da un indice valido y es la misma para la misma cedula ---
   {
      Sistema s(ARCHIVO);
      bool enRango = true;
      for (int i = 1; i <= 200; ++i) {
         const int indice = s.funcionHash(cedulaNumero(i));
         if (indice < 0 || indice >= TAMANIO_HASH) enRango = false;
      }
      verificar(enRango, "funcionHash siempre da un indice entre 0 y 30");
      verificarIgual(s.funcionHash(CARLOS), s.funcionHash(CARLOS), "misma cedula, mismo indice");
      for (int i = 0; i < TAMANIO_HASH; ++i)
         if (s.getCubeta(i) != nullptr) verificar(false, "las cubetas empiezan vacias");
      verificar(s.getCubeta(-1) == nullptr && s.getCubeta(TAMANIO_HASH) == nullptr, "indice fuera de rango da nullptr");
   }

   // --- Consultar: Carlos tiene 4 clases (puntual, atraso, sin salida y ausencia) ---
   escribirArchivo(ARCHIVO,
      "D|1710034065|Carlos|Mendoza\n"
      "D|0912345675|Ana|Paredes\n"
      "C|14872|Estructura de Datos|1710034065\n"
      "C|15033|Programacion Avanzada|0912345675\n"
      "H|14872|1|1\n"
      "H|15033|1|1\n"
      "R|09/11/2026|14872|1710034065|1|425|535|PUNTUAL|0\n"
      "R|16/11/2026|14872|1710034065|1|440|535|ATRASO|0\n"
      "R|23/11/2026|14872|1710034065|1|425|-|PUNTUAL|0\n"
      "R|30/11/2026|14872|1710034065|1|-|-|AUSENTE|0\n"
      "R|09/11/2026|15033|0912345675|1|425|535|PUNTUAL|0\n");
   {
      Sistema s(ARCHIVO);
      verificarIgual(0, s.cargar(), "archivo de consultas cargado");
      const int indice = s.funcionHash(CARLOS);
      verificar(s.getCubeta(indice) != nullptr, "al cargar, los registros entran al hash");

      verificar(s.consultarAsistencia(CARLOS), "consultar a Carlos");
      verificarIgual(4, s.getConsultaTotal(), "Carlos tiene 4 clases");
      verificarIgual(2, s.getConsultaPuntuales(), "2 puntuales");
      verificarIgual(1, s.getConsultaAtrasos(), "1 atraso");
      verificarIgual(1, s.getConsultaAusencias(), "1 ausencia");
      verificarIgual(1, s.getConsultaSinSalida(), "1 sin salida");
      verificar(s.getPorcentajePuntualidad() > 49.9 && s.getPorcentajePuntualidad() < 50.1, "50 % de puntualidad");
      verificarIgual("09/11/2026", s.getConsulta()->getRegistro()->getFecha(), "el resultado empieza por el mas antiguo");
      bool soloCarlos = true;
      int contados = 0;
      for (const NodoHash* n = s.getConsulta(); n != nullptr; n = n->getSiguiente()) {
         if (n->getRegistro()->getCedulaDocente() != CARLOS) soloCarlos = false;
         ++contados;
      }
      verificar(soloCarlos, "el resultado solo tiene registros de Carlos");
      verificarIgual(4, contados, "la cadena del resultado tiene 4 nodos");

      // --- Consultas que fallan ---
      verificar(!s.consultarAsistencia("123"), "cedula invalida rechazada");
      verificar(!s.consultarAsistencia(ETHAM), "docente inexistente rechazado");
      verificarIgual(0, s.getConsultaTotal(), "una consulta fallida deja el resultado vacio");

      // --- Eliminar: al borrar el curso sus registros salen del hash ---
      verificar(s.consultarAsistencia(ANA), "consultar a Ana");
      verificarIgual(1, s.getConsultaTotal(), "Ana tiene 1 clase");
      s.eliminarCurso("14872");
      verificar(s.getConsulta() == nullptr || s.getConsulta()->getRegistro()->getCedulaDocente() == ANA,
                "la consulta guardada no apunta a registros borrados");
      verificar(s.consultarAsistencia(CARLOS), "consultar a Carlos despues de borrar su curso");
      verificarIgual(0, s.getConsultaTotal(), "sus registros salieron del hash");
      verificar(s.consultarAsistencia(ANA), "Ana sigue en el hash");
      verificarIgual(1, s.getConsultaTotal(), "el registro de Ana no se toco");
      s.eliminarDocente(ANA);
      verificarIgual(0, s.contarEnCubeta(s.funcionHash(ANA)), "al eliminar a Ana su cubeta queda vacia");
   }

   // --- Colisiones: dos cedulas distintas con el mismo indice ---
   {
      Sistema s(ARCHIVO);
      std::string primera, segunda;
      for (int i = 1; i <= 60 && segunda.empty(); ++i)
         for (int j = i + 1; j <= 60 && segunda.empty(); ++j)
            if (s.funcionHash(cedulaNumero(i)) == s.funcionHash(cedulaNumero(j))) {
               primera = cedulaNumero(i);
               segunda = cedulaNumero(j);
            }
      verificar(!segunda.empty(), "existen dos cedulas que colisionan");
      escribirArchivo(ARCHIVO,
         "D|" + primera + "|Uno|Prueba\n"
         "D|" + segunda + "|Dos|Prueba\n"
         "C|1111|Curso Uno|" + primera + "\n"
         "C|2222|Curso Dos|" + segunda + "\n"
         "H|1111|1|1\n"
         "H|2222|1|1\n"
         "R|09/11/2026|1111|" + primera + "|1|425|535|PUNTUAL|0\n"
         "R|16/11/2026|1111|" + primera + "|1|425|535|PUNTUAL|0\n"
         "R|09/11/2026|2222|" + segunda + "|1|440|535|ATRASO|0\n");
      verificarIgual(0, s.cargar(), "archivo con colision cargado");
      const int indice = s.funcionHash(primera);
      verificarIgual(3, s.contarEnCubeta(indice), "los 3 registros estan en la misma cubeta");
      verificarIgual(1, s.contarColisiones(indice), "1 colision (2 cedulas distintas)");
      verificar(contiene(s.cedulasEnCubeta(indice), primera + "(2)"), "la cubeta muestra la primera cedula con 2 registros");
      verificar(contiene(s.cedulasEnCubeta(indice), segunda + "(1)"), "la cubeta muestra la segunda cedula con 1 registro");
      verificar(s.consultarAsistencia(primera), "consultar la primera cedula");
      verificarIgual(2, s.getConsultaTotal(), "la colision no mezcla registros: 2");
      verificar(s.consultarAsistencia(segunda), "consultar la segunda cedula");
      verificarIgual(1, s.getConsultaTotal(), "la segunda tiene 1");
      verificarIgual(1, s.getConsultaAtrasos(), "y es un atraso");
      // Eliminar de una cubeta con colision: solo se va la cedula borrada.
      s.eliminarDocente(primera);
      verificarIgual(1, s.contarEnCubeta(indice), "al eliminar la primera queda 1 registro en la cubeta");
      verificarIgual(0, s.contarColisiones(indice), "ya no hay colision");
      verificar(s.consultarAsistencia(segunda) && s.getConsultaTotal() == 1, "la segunda cedula sigue intacta");
   }

   // --- Registrar ingreso inserta en el hash; formatear lo vacia ---
   {
      Sistema s(ARCHIVO);
      cargarBase(s);
      s.registrarIngreso(CARLOS, 1, 425, "09/11/2026");
      verificarIgual(1, s.contarEnCubeta(s.funcionHash(CARLOS)), "el ingreso entra al hash");
      verificar(s.consultarAsistencia(CARLOS) && s.getConsultaTotal() == 1, "la consulta ve el ingreso nuevo");
      s.guardar();
      s.formatear();
      int total = 0;
      for (int i = 0; i < TAMANIO_HASH; ++i) total += s.contarEnCubeta(i);
      verificarIgual(0, total, "formatear vacia la tabla hash");
      verificar(s.getConsulta() == nullptr, "formatear borra la consulta guardada");
   }
   std::remove(ARCHIVO.c_str());

   cerrarSeccion();
}

// =====================================================================
// 8e. Grafo del campus y Dijkstra desde cualquier lugar
// =====================================================================
void pruebasGrafo() {
   seccion("Grafo del campus y Dijkstra");

   const std::string CAMPUS = "pruebas_campus_tmp.txt";
   const std::string FERIADOS = "pruebas_feriados_tmp.txt";

   // --- Grafo pequenio: DCCO-X 4, DCCO-Y 1, Y-X 2, X-Z 1, W aislado ---
   escribirArchivo(CAMPUS,
      "# grafo de prueba\n"
      "N|DCCO|0.5|0.5\n"
      "N|X|0.8|0.5\n"
      "N|Y|0.5|0.2\n"
      "N|Z|0.9|0.9\n"
      "N|W|0.1|0.1\n"
      "A|DCCO|X|4\n"
      "A|DCCO|Y|1\n"
      "A|Y|X|2\n"
      "A|X|Z|1\n");
   {
      Sistema s(ARCHIVO, FERIADOS, CAMPUS);
      verificarIgual(5, s.cargarCampus(), "5 vertices cargados");
      verificarIgual("", s.caminoA("Z"), "sin Dijkstra no hay camino calculado");
      verificar(s.dijkstra("DCCO"), "Dijkstra desde el DCCO");
      verificarIgual(4, s.buscarVertice("Z")->getDistancia(), "distancia minima a Z = 4");
      verificarIgual(3, s.buscarVertice("X")->getDistancia(), "a X conviene pasar por Y (3 y no 4)");
      verificarIgual("DCCO -> Y -> X -> Z: 4 min", s.caminoA("Z"), "camino reconstruido con 'anterior'");
      verificarIgual("DCCO: 0 min", s.caminoA("DCCO"), "camino al propio origen");
      verificarIgual("", s.caminoA("W"), "un lugar aislado no tiene camino");
      verificar(s.buscarVertice("W")->getDistancia() >= INFINITO, "W queda con distancia infinita");
      verificarIgual("", s.caminoA("Nada"), "lugar inexistente: sin camino");
      verificar(s.dijkstra("Z"), "Dijkstra desde Z");
      verificarIgual("Z -> X -> Y -> DCCO: 4 min", s.caminoA("DCCO"), "no dirigido: el camino de vuelta existe");
      verificar(!s.dijkstra("Nada"), "Dijkstra desde un origen inexistente falla");
      verificarIgual("", s.caminoA("Z"), "tras un Dijkstra fallido no se usan distancias viejas");

      // agregarArista: validaciones
      verificar(!s.agregarArista("DCCO", "X", 9), "camino repetido rechazado");
      verificar(!s.agregarArista("DCCO", "DCCO", 2), "camino a si mismo rechazado");
      verificar(!s.agregarArista("DCCO", "Nada", 2), "camino a un lugar inexistente rechazado");
      verificar(!s.agregarArista("DCCO", "W", 0), "camino de 0 minutos rechazado");
      verificar(s.agregarArista("DCCO", "W", 2), "agregar camino DCCO - W");
      s.dijkstra("DCCO");
      verificarIgual("DCCO -> W: 2 min", s.caminoA("W"), "ahora W es alcanzable");
   }

   // --- Lineas danadas del campus: se ignoran y se avisa ---
   escribirArchivo(CAMPUS,
      "N|DCCO|0.5|0.5\n"
      "N|A|0.2|0.2\n"
      "N|DCCO|0.1|0.1\n"        // repetido
      "N|B|1.5|0.2\n"           // coordenada fuera de 0..1
      "A|DCCO|C|3\n"            // C no existe
      "A|DCCO|A|cero\n"         // minutos no numericos
      "X|algo|mas|datos\n"      // tipo desconocido
      "A|DCCO|A|3\n");
   {
      Sistema s(ARCHIVO, FERIADOS, CAMPUS);
      verificarIgual(2, s.cargarCampus(), "solo 2 vertices validos");
      verificarIgual(5, static_cast<int>(s.getAvisos().obtenerTamanio()), "las lineas danadas generan avisos");
   }

   // --- Campus por defecto (se crea si no existe) ---
   std::remove(CAMPUS.c_str());
   {
      Sistema s(ARCHIVO, FERIADOS, CAMPUS);
      verificarIgual(9, s.cargarCampus(), "campus por defecto con 9 lugares");
      verificar(s.buscarVertice("Entrada principal") != nullptr, "existe la Entrada principal");
      verificar(s.dijkstra(VERTICE_ORIGEN), "Dijkstra desde el DCCO en el campus");
      verificarIgual("DCCO -> Bloque B -> Bloque D: 7 min", s.caminoA("Bloque D"), "ruta al Bloque D");
      verificarIgual("DCCO -> Bloque A -> Entrada principal: 7 min", s.caminoA("Entrada principal"), "ruta a la entrada");
      verificarIgual(3, s.buscarVertice("Bloque A")->getDistancia(), "distancia a Bloque A");

      // --- Bloque de cada NRC y ruta a la proxima clase ---
      cargarBase(s);
      verificar(s.asignarBloque("14872", "Bloque D"), "asignar Bloque D al 14872");
      verificar(s.asignarBloque("16210", "Bloque B"), "asignar Bloque B al 16210");
      verificar(!s.asignarBloque("15033", "Bloque Z"), "bloque inexistente rechazado");
      verificar(contiene(s.getMensaje(), "no existe"), "mensaje de bloque inexistente");
      verificar(!s.asignarBloque("99999", "Bloque B"), "bloque a un NRC inexistente rechazado");

      std::string bloque;
      verificar(s.rutaProximaClase(CARLOS, 1, 360, bloque), "lunes 06:00: ruta a la proxima clase");
      verificarIgual("Bloque D", bloque, "la proxima es el 14872 en el Bloque D");
      verificar(contiene(s.getMensaje(), "DCCO -> Bloque B -> Bloque D: 7 min"), "el mensaje trae la ruta");
      // --- El docente puede partir de cualquier lugar, no solo del DCCO ---
      verificar(s.rutaProximaClase(CARLOS, 1, 360, bloque, "Bloque H"), "ruta partiendo del Bloque H");
      verificar(contiene(s.getMensaje(), "Ruta: Bloque H -> Bloque D: 6 min"), "desde el Bloque H va directo al D");
      verificar(s.rutaProximaClase(CARLOS, 1, 360, bloque, "Bloque D"), "ya esta en el bloque de su clase");
      verificar(contiene(s.getMensaje(), "Ya se encuentra"), "mensaje de que ya esta en el lugar");
      verificar(!s.rutaProximaClase(CARLOS, 1, 360, bloque, "Bloque Z"), "origen inexistente rechazado");
      verificar(s.rutaProximaClase(CARLOS, 1, 480, bloque), "lunes 08:00 (la franja 1 ya empezo)");
      verificarIgual("Bloque B", bloque, "la proxima es el 16210 en el Bloque B");
      verificar(contiene(s.getMensaje(), "DCCO -> Bloque B: 4 min"), "ruta directa al Bloque B");
      verificar(s.rutaProximaClase(CARLOS, 1, 600, bloque), "lunes 10:00: ya no hay mas clases ese dia");
      verificarIgual("Bloque D", bloque, "la proxima es el lunes siguiente (14872)");
      verificar(s.rutaProximaClase(CARLOS, 6, 600, bloque), "sabado: la proxima es el lunes");
      verificarIgual("Bloque D", bloque, "desde el sabado tambien es el 14872");
      verificar(!s.rutaProximaClase(ANA, 1, 360, bloque), "el NRC de Ana no tiene bloque");
      verificar(contiene(s.getMensaje(), "no tiene un bloque"), "mensaje de NRC sin bloque");
      verificarIgual("", bloque, "sin ruta no hay bloque");
      verificar(!s.rutaProximaClase(ETHAM, 1, 360, bloque), "docente inexistente");
      s.registrarDocente(ETHAM, "Etham", "Paredes");
      verificar(!s.rutaProximaClase(ETHAM, 1, 360, bloque), "docente sin clases");
      verificar(contiene(s.getMensaje(), "No tiene clases asignadas"), "mensaje de docente sin clases");

      // --- Feriados: la proxima clase no puede caer en uno ---
      s.cargarFeriados();
      verificar(s.agregarFeriado("09/11/2026", "Aniversario"), "lunes 09/11/2026 declarado feriado");
      verificar(s.rutaProximaClase(CARLOS, 0, 600, bloque, "DCCO", "08/11/2026"), "domingo: ruta con fecha");
      verificar(!contiene(s.getMensaje(), "09/11/2026"), "la proxima clase no es el dia feriado");
      verificar(s.rutaProximaClase(CARLOS, 0, 600, bloque, "DCCO", "15/11/2026"), "domingo siguiente");
      verificar(contiene(s.getMensaje(), "Lunes 16/11/2026 07:00"), "la proxima clase es el lunes 16");

      // --- Asignar y quitar el bloque de un NRC ---
      verificar(s.asignarBloque("15033", "Bloque A"), "asignar Bloque A al 15033");
      verificar(s.rutaProximaClase(ANA, 1, 360, bloque), "ahora Ana si tiene ruta");
      verificar(s.asignarBloque("15033", ""), "quitar el bloque");
      verificar(!s.obtenerCurso("15033")->tieneBloque(), "el NRC quedo sin bloque");
      s.asignarBloque("15033", "Bloque A");

      // --- El bloque se guarda y se carga ---
      s.guardar();
   }
   {
      Sistema s(ARCHIVO, FERIADOS, CAMPUS);
      verificarIgual(0, s.cargar(), "archivo con bloques cargado sin errores");
      verificarIgual("Bloque D", s.obtenerCurso("14872")->getBloque(), "se cargo el bloque del 14872");
      verificarIgual("Bloque A", s.obtenerCurso("15033")->getBloque(), "se cargo el bloque del 15033");
   }
   std::remove(CAMPUS.c_str());
   std::remove(ARCHIVO.c_str());

   cerrarSeccion();
}

// =====================================================================
// 8f. Memoria: todo lo creado con new se libera
// =====================================================================
void pruebasMemoria() {
   seccion("Memoria: sin fugas (todo lo creado con new se libera)");

   const std::string CAMPUS = "pruebas_campus_tmp.txt";
   const std::string FERIADOS = "pruebas_feriados_tmp.txt";
   std::remove(CAMPUS.c_str());
   std::remove(FERIADOS.c_str());

   // --- Uso completo: arbol, hash, consultas, grafo, eliminar y destruir ---
   long long sinLiberar = 0;
   long long antes = bloquesVivos;
   {
      Sistema s(ARCHIVO, FERIADOS, CAMPUS);
      s.cargarFeriados();
      s.cargarCampus();
      cargarBase(s);
      for (int i = 1; i <= 40; ++i) s.registrarDocente(cedulaNumero(i), "Docente", "Prueba");
      s.asignarBloque("14872", "Bloque D");
      s.registrarIngreso(CARLOS, 1, 425, "09/11/2026");
      s.registrarSalida(CARLOS, 1, 535, "09/11/2026");
      s.registrarIngreso(ANA, 1, 425, "09/11/2026");
      s.cerrarRegistrosVencidos("10/11/2026", 420);
      s.consultarAsistencia(CARLOS);              // deja una consulta guardada (cadena de NodoHash)
      std::string bloque;
      s.rutaProximaClase(CARLOS, 1, 360, bloque);
      for (int i = 1; i <= 40; i += 3) s.eliminarDocente(cedulaNumero(i));   // hojas y nodos internos
      s.guardar();
   }
   sinLiberar = bloquesVivos - antes;     // se calcula antes de crear el texto de la verificacion
   verificarIgual(0, static_cast<int>(sinLiberar), "al destruir el Sistema no queda memoria sin liberar");

   // --- Cargar desde archivo y destruir con todo lleno ---
   antes = bloquesVivos;
   {
      Sistema s(ARCHIVO, FERIADOS, CAMPUS);
      s.cargar();
      s.cargarFeriados();
      s.cargarCampus();
      s.consultarAsistencia(ANA);
   }
   sinLiberar = bloquesVivos - antes;     // se calcula antes de crear el texto de la verificacion
   verificarIgual(0, static_cast<int>(sinLiberar), "cargar archivos y destruir: sin fugas");

   // --- Formatear libera arbol, hash y consulta; el destructor libera el resto ---
   antes = bloquesVivos;
   {
      Sistema s(ARCHIVO, FERIADOS, CAMPUS);
      s.cargar();
      s.consultarAsistencia(CARLOS);
      s.formatear();
      verificar(s.getRaizArbol() == nullptr && s.getConsulta() == nullptr, "formatear vacia arbol y consulta");
      cargarBase(s);
   }
   sinLiberar = bloquesVivos - antes;     // se calcula antes de crear el texto de la verificacion
   verificarIgual(0, static_cast<int>(sinLiberar), "formatear y volver a usar: sin fugas");

   // --- Volver a cargar el campus y los feriados no acumula memoria ---
   antes = bloquesVivos;
   {
      Sistema s(ARCHIVO, FERIADOS, CAMPUS);
      for (int i = 0; i < 5; ++i) {
         s.cargarCampus();
         s.cargarFeriados();
         s.dijkstra(VERTICE_ORIGEN);
      }
   }
   sinLiberar = bloquesVivos - antes;     // se calcula antes de crear el texto de la verificacion
   verificarIgual(0, static_cast<int>(sinLiberar), "recargar campus y feriados: sin fugas");

   std::remove(CAMPUS.c_str());
   std::remove(FERIADOS.c_str());
   std::remove(ARCHIVO.c_str());
   cerrarSeccion();
}

// =====================================================================
// 9. Sistema: eliminar docentes y cursos
// =====================================================================
void pruebasSistemaEliminar() {
   seccion("Sistema: eliminar docentes y cursos");

   Sistema s(ARCHIVO);
   cargarBase(s);
   const std::string lunes = "02/11/2026";
   s.registrarIngreso(CARLOS, 1, 425, lunes);     // registro de Carlos en 14872
   s.registrarIngreso(ANA, 1, 425, lunes);        // registro de Ana en 15033

   // --- Contadores (lo que muestra el menu antes de confirmar) ---
   verificarIgual(2, s.contarCursosDeDocente(CARLOS), "Carlos tiene 2 cursos");
   verificarIgual(1, s.contarCursosDeDocente(ANA), "Ana tiene 1 curso");
   verificarIgual(1, s.contarRegistros(CARLOS, ""), "Carlos tiene 1 registro");
   verificarIgual(1, s.contarRegistros("", "15033"), "15033 tiene 1 registro");
   verificarIgual(0, s.contarRegistros("", "16210"), "16210 no tiene registros");

   // --- Eliminar docente ---
   verificar(s.eliminarDocente(CARLOS), "eliminar a Carlos");
   verificar(contiene(s.getMensaje(), "eliminado"), "mensaje de docente eliminado");
   verificar(s.obtenerDocente(CARLOS) == nullptr, "Carlos ya no existe");
   verificarIgual(1, static_cast<int>(s.getDocentes().obtenerTamanio()), "queda 1 docente");
   verificar(s.obtenerCurso("14872") != nullptr, "el curso 14872 sigue existiendo");
   verificar(!s.obtenerCurso("14872")->tieneDocente(), "14872 quedo sin docente");
   verificar(!s.obtenerCurso("16210")->tieneDocente(), "16210 quedo sin docente");
   verificar(s.obtenerCurso("14872")->tieneHorario(1, 1), "14872 conserva sus horarios");
   verificarIgual(0, s.contarRegistros(CARLOS, ""), "los registros de Carlos se borraron");
   verificarIgual(1, static_cast<int>(s.getRegistros().obtenerTamanio()), "el registro de Ana sigue");
   verificar(s.obtenerCurso("15033")->tieneDocente(), "Ana conserva su curso");
   verificar(!s.eliminarDocente(CARLOS), "eliminar otra vez falla");
   verificar(contiene(s.getMensaje(), "No existe un docente"), "mensaje de docente inexistente");
   verificar(!s.eliminarDocente("123"), "eliminar con cedula invalida falla");

   // --- Eliminar curso ---
   verificar(s.eliminarCurso("15033"), "eliminar el curso 15033");
   verificar(contiene(s.getMensaje(), "eliminado"), "mensaje de curso eliminado");
   verificar(s.obtenerCurso("15033") == nullptr, "15033 ya no existe");
   verificarIgual(2, static_cast<int>(s.getCursos().obtenerTamanio()), "quedan 2 cursos");
   verificarIgual(0, static_cast<int>(s.getRegistros().obtenerTamanio()), "los registros del curso se borraron");
   verificar(s.obtenerDocente(ANA) != nullptr, "Ana sigue registrada");
   verificar(!s.eliminarCurso("15033"), "eliminar otra vez falla");
   verificar(contiene(s.getMensaje(), "No existe un curso"), "mensaje de curso inexistente");
   verificar(!s.eliminarCurso("12"), "eliminar con NRC invalido falla");

   // --- Despues de eliminar se puede volver a crear lo mismo ---
   verificar(s.crearCurso("15033", "Programacion Avanzada"), "se puede volver a crear 15033");
   verificar(s.registrarDocente(CARLOS, "Carlos", "Mendoza"), "se puede volver a registrar a Carlos");

   // --- Eliminar todos los cursos uno por uno (cabeza, medio y cola) ---
   Sistema t(ARCHIVO);
   t.crearCurso("1111", "Uno");
   t.crearCurso("2222", "Dos");
   t.crearCurso("3333", "Tres");
   verificar(t.eliminarCurso("2222"), "eliminar el curso del medio");
   verificar(t.eliminarCurso("1111"), "eliminar el curso de la cabeza");
   verificar(t.eliminarCurso("3333"), "eliminar el ultimo curso");
   verificar(t.getCursos().estaVacia(), "la lista de cursos queda vacia");

   cerrarSeccion();
}

// =====================================================================
// 10. Sistema: guardar, cargar y formatear
// =====================================================================
void pruebasSistemaArchivo() {
   seccion("Sistema: guardar, cargar y formatear");

   std::remove(ARCHIVO.c_str());

   // --- Cargar un archivo que no existe ---
   {
      Sistema s(ARCHIVO);
      verificarIgual(-1, s.cargar(), "cargar sin archivo devuelve -1");
   }

   // --- Guardar y volver a cargar: los datos deben ser los mismos ---
   {
      Sistema s(ARCHIVO);
      cargarBase(s);
      s.registrarIngreso(CARLOS, 1, 425, "02/11/2026");
      s.registrarSalida(CARLOS, 1, 535, "02/11/2026");
      s.registrarIngreso(ANA, 1, 440, "02/11/2026");
      verificar(s.guardar(), "guardar el archivo");
   }
   {
      Sistema s(ARCHIVO);
      verificarIgual(0, s.cargar(), "cargar el archivo guardado: 0 lineas ignoradas");
      verificarIgual(2, static_cast<int>(s.getDocentes().obtenerTamanio()), "se cargaron 2 docentes");
      verificarIgual(3, static_cast<int>(s.getCursos().obtenerTamanio()), "se cargaron 3 cursos");
      verificarIgual(2, static_cast<int>(s.getRegistros().obtenerTamanio()), "se cargaron 2 registros");
      verificar(s.obtenerCurso("14872")->tieneHorario(1, 1), "se cargaron los horarios");
      verificarIgual(CARLOS, s.obtenerCurso("14872")->getCedulaDocente(), "se cargo el docente del curso");
      const RegistroAsistencia* r1 = s.getRegistros().getCabeza()->dato;
      verificarIgual(425, r1->getHoraIngreso(), "ingreso del primer registro");
      verificarIgual(535, r1->getHoraSalida(), "salida del primer registro");
      verificarIgual("PUNTUAL", r1->getEstado(), "estado del primer registro");
      const RegistroAsistencia* r2 = s.getRegistros().getCola()->dato;
      verificarIgual(-1, r2->getHoraSalida(), "el segundo registro no tiene salida");
      verificarIgual("ATRASO", r2->getEstado(), "estado del segundo registro");
   }

   // --- Cargar un archivo con lineas danadas: se ignoran y el programa no falla ---
   escribirArchivo(ARCHIVO,
      "# comentario\n"
      "VERSION|1\n"
      "\n"
      "D|1710034065|Carlos|Mendoza\n"
      "D|0912345675|Ana|Paredes\r\n"          // termina con \r (archivo de Windows): debe aceptarse
      "D|123|Mal|Dato\n"                      // cedula invalida
      "D|1005084395|Etham|Paredes2\n"         // apellido con numero
      "D|1005084395|Etham\n"                  // faltan campos
      "C|14872|Estructura de Datos|1710034065\n"
      "C|99|Corto|-\n"                        // NRC invalido
      "H|14872|9|1\n"                         // dia invalido
      "H|14872|1|1\n"
      "R|31/02/2026|14872|1710034065|1|425|-|PUNTUAL\n"   // fecha que no existe
      "R|02/11/2026|14872|1710034065|1|425|-|ATRASO\n"    // estado que no coincide con la hora
      "X|algo desconocido\n");
   {
      Sistema s(ARCHIVO);
      verificarIgual(8, s.cargar(), "8 lineas danadas ignoradas");
      verificarIgual(2, static_cast<int>(s.getDocentes().obtenerTamanio()), "los 2 docentes validos se cargaron");
      verificarIgual(1, static_cast<int>(s.getCursos().obtenerTamanio()), "el curso valido se cargo");
      verificar(s.obtenerCurso("14872")->tieneHorario(1, 1), "el horario valido se cargo");
      verificarIgual(0, static_cast<int>(s.getRegistros().obtenerTamanio()), "ningun registro danado se cargo");
      verificarIgual(5, static_cast<int>(s.getAvisos().obtenerTamanio()), "solo se guardan los primeros 5 avisos");
      verificar(contiene(*(s.getAvisos().getCabeza()->dato), "Linea"), "el aviso indica la linea");
   }

   // --- Formatear: vacia la memoria y borra el archivo ---
   {
      Sistema s(ARCHIVO);
      cargarBase(s);
      s.guardar();
      verificar(s.formatear(), "formatear borra el archivo");
      verificar(s.getDocentes().estaVacia(), "formatear vacia los docentes");
      verificar(s.getCursos().estaVacia(), "formatear vacia los cursos");
      verificar(s.getRegistros().estaVacia(), "formatear vacia los registros");
      Sistema nuevo(ARCHIVO);
      verificarIgual(-1, nuevo.cargar(), "despues de formatear el archivo ya no existe");
      verificar(!s.formatear(), "formatear sin archivo devuelve false (no hay nada que borrar)");
   }

   std::remove(ARCHIVO.c_str());
   cerrarSeccion();
}

// =====================================================================
// Programa principal de las pruebas
// =====================================================================
int main() {
   std::cout << "PRUEBAS UNITARIAS - CONTROL DE ASISTENCIA DOCENTE\n";

   pruebasListaDoble();
   pruebasUtilidadesHorario();
   pruebasValidaciones();
   pruebasHoraYFecha();
   pruebasEntidades();
   pruebasSistemaDocentesYCursos();
   pruebasSistemaHorarios();
   pruebasSistemaAsistencia();
   pruebasControlesFecha();
   pruebasArbol();
   pruebasHash();
   pruebasGrafo();
   pruebasMemoria();
   pruebasSistemaEliminar();
   pruebasSistemaArchivo();

   std::cout << "\n==========================================\n"
             << "  Verificaciones: " << total << "   Correctas: " << (total - fallidas)
             << "   Fallidas: " << fallidas << "\n"
             << "==========================================\n";
   return fallidas == 0 ? 0 : 1;
}
