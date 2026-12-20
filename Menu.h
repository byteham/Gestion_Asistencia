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
   void ejecutar();                                 // carga los datos y repite el menu principal hasta Salir

private:
   Sistema sistema;                                 // logica y datos del programa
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

   void actualizarReloj();                                               // hora real (si no se simula), ausencias y SIN SALIDA
   void mostrarResultado(bool exito);                                    // muestra el mensaje y, si salio bien, guarda en el archivo
   void cargarDatos();                                                   // lee datos, feriados y campus al iniciar; solo muestra avisos
   void guardarCambios();                                                // guarda en el archivo (en simulacion solo avisa)
   const Curso* pedirCurso(const char* mensaje, std::string& nrc);       // nullptr si no existe
   const Docente* pedirDocente(const char* mensaje, std::string& cedula); // nullptr si no existe
   void mostrarFila(const RegistroAsistencia* registro) const;           // una fila del reporte
   void contarResultado(bool exito, int& correctos, int& omitidos);      // para cargarDatosEjemplo
   std::string nrcsDeDocente(const std::string& cedula) const;           // "14872 16210 " o ""
   std::string horariosTexto(const Curso* curso) const;                  // "Lunes 07:00-09:00, ..."
   void mostrarDocente(const Docente* docente) const;                    // todos los datos de un docente
   void mostrarCurso(const Curso* curso) const;                          // todos los datos de un NRC

   // Menu principal
   void registrarMarca(bool esIngreso);                                  // true = ingreso, false = salida
   void simularFechaHora();                                              // hora de prueba: los cambios son temporales
   void buscarDocenteArbol();                                            // BUSCAR en el arbol AVL
   void consultarAsistencia();                                           // CONSULTA en la tabla hash
   void mostrarConsulta() const;                                         // tabla y resumen del resultado
   void rutaProximaClase();                                              // Dijkstra desde donde esta el docente
   void verArbolGrafico();                                               // ventana de raylib
   void verGrafoGrafico();                                               // ventana de raylib
   void consultarFeriado();                                              // dia laborable, fin de semana o feriado

   // Menu de administrador
   void menuAdministrador();                                             // submenu con las opciones de abajo
   void asignarDocente();                                                // asigna (o reemplaza) el docente de un NRC
   void agregarHorario();                                                // agrega dia y franja a un NRC
   void asignarFeriado();                                                // dia sin clases por decreto de la universidad
   void reporteAsistencia() const;                                       // todos los registros, en el orden elegido
   void formatearInformacion();                                          // borra todo (pide escribir "delete")
   void cargarDatosEjemplo();                                            // docentes, cursos y horarios de prueba
   void verTablaHash() const;                                            // cubetas, cedulas y colisiones

   // Gestion de docentes: buscar, insertar, eliminar, imprimir
   void menuDocentes();                                                  // submenu de docentes
   void buscarDocente();                                                 // busca por cedula en el arbol
   void registrarDocente();                                              // insertar
   void eliminarDocente();                                               // muestra las consecuencias y pide confirmacion
   void listarDocentes() const;                                          // imprimir

   // Gestion de NRC: buscar, insertar, eliminar, imprimir
   void menuCursos();                                                    // submenu de NRC
   void buscarCurso();                                                   // busca por NRC
   void crearCurso();                                                    // insertar
   void eliminarCurso();                                                 // muestra las consecuencias y pide confirmacion
   void listarCursos() const;                                            // imprimir
   std::string pedirBloque();                                            // bloque donde se dicta un NRC (A, B, C, D, G o H)
   std::string pedirLugar(const char* titulo, const char* ninguno);      // "" = ninguno; con nullptr es obligatorio
   std::string pedirOrigen();                                            // lugar donde esta el docente (punto de partida de Dijkstra)
};

#endif
