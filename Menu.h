/***********************************************************************
 * Module:  Menu.h
 * Author:  Usuario
 * Purpose: Declaration of the class Menu
 ***********************************************************************/

#if !defined(__Asistencia_Menu_h)
#define __Asistencia_Menu_h

#include <string>
#include "Sistema.h"

// Interfaz de consola. Solo pide datos, llama a Sistema y muestra los resultados.
// Todo el dibujo de la consola (banner, marcos, secciones, opciones y mensajes con
// color) esta en los metodos "dibujar..." y "mostrar...": no se repite en el codigo.
// Solo se usan caracteres ASCII (sin tildes ni cajas Unicode) para que se vea bien
// en la terminal de VS Code y en cmd.
class Menu
{
public:
   explicit Menu(const std::string& rutaArchivo = "datos_asistencia.txt");
   void ejecutar();

private:
   Sistema sistema;
   bool horaSimulada;       // true si se esta usando una fecha/hora de prueba
   std::string fecha;       // fecha "dd/mm/aaaa" vigente (real o simulada)
   int minutos;             // hora vigente en minutos desde la medianoche
   int dia;                 // 0 = domingo ... 6 = sabado
   std::string ultimaCedulaBuscada;   // ultima cedula buscada en el arbol (para resaltar su camino)
   std::string ultimoDestino;         // ultimo bloque calculado con Dijkstra (para resaltar la ruta)

   // Dibujo de la consola (ANCHO_MARCO columnas)
   void dibujarBanner() const;                                   // "ESPE" en arte ASCII y bienvenida
   void dibujarLinea(char relleno) const;                        // +=====+ o +-----+
   void dibujarTexto(const std::string& texto, const char* color, bool centrado) const;   // | texto |
   void dibujarMarco(const std::string& titulo) const;           // titulo de una pantalla
   void dibujarSeccion(const std::string& nombre) const;         // +-- ASISTENCIA -----+
   void dibujarOpcion(int numero, const std::string& texto) const;   // |  [1]  Registrar ingreso |
   void mostrarExito(const std::string& texto) const;            // [OK] en verde
   void mostrarError(const std::string& texto) const;            // [ERROR] en rojo
   void mostrarAviso(const std::string& texto) const;            // [AVISO] en amarillo
   std::string estadoDelDia(const char*& color) const;           // "Dia laborable", "Feriado: Navidad"...

   void actualizarReloj();                 // si no hay simulacion, lee la hora real
   void mostrarResultado(bool exito);      // muestra el mensaje y, si salio bien, guarda en el archivo
   void cargarDatos();
   void guardarCambios();
   const Curso* pedirCurso(std::string& nrc);
   void mostrarFila(const RegistroAsistencia* registro) const;
   void contarResultado(bool exito, int& correctos, int& omitidos);
   std::string nrcsDeDocente(const std::string& cedula) const;     // "14872 16210 " o ""
   std::string horariosTexto(const Curso* curso) const;            // "Lunes 07:00-09:00, ..."
   void mostrarDocente(const Docente* docente) const;
   void mostrarCurso(const Curso* curso) const;

   // Menu principal
   void registrarMarca(bool esIngreso);
   void simularFechaHora();
   void buscarDocenteArbol();                                        // BUSCAR en el arbol AVL
   void imprimirArbol(const NodoArbol* nodo, int nivel, const std::string& camino) const;
   void consultarAsistencia(bool conRango);                         // CONSULTA en la tabla hash
   void mostrarConsulta() const;                                    // tabla y resumen del resultado
   void rutaProximaClase();                                         // Dijkstra desde el DCCO
   void verArbolGrafico();                                          // ventana de raylib
   void verGrafoGrafico();                                          // ventana de raylib
   void consultarFeriado();                                         // dia laborable, fin de semana o feriado

   // Menu de administrador
   void menuAdministrador();
   void asignarDocente();
   void agregarHorario();
   void reporteAsistencia() const;
   void formatearInformacion();
   void cargarDatosEjemplo();
   void verTablaHash() const;
   void rutasDesdeDcco();

   // Gestion de docentes: buscar, insertar, eliminar, imprimir
   void menuDocentes();
   void buscarDocente();
   void registrarDocente();          // insertar
   void eliminarDocente();
   void modificarDocente();
   void listarDocentes() const;      // imprimir

   // Gestion de NRC: buscar, insertar, eliminar, imprimir
   void menuCursos();
   void buscarCurso();
   void crearCurso();                // insertar
   void eliminarCurso();
   void listarCursos() const;        // imprimir
   void modificarCurso();
   std::string pedirLugar(const char* titulo, const char* ninguno);   // lugar del campus ("" = ninguno)
};

#endif
