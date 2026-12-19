/***********************************************************************
 * Module:  Menu.cpp
 * Author:  Usuario
 * Purpose: Implementation of the class Menu
 ***********************************************************************/

#include "Menu.h"
#include "Graficos.h"
#include <iomanip>
#include <iostream>

using std::cout;
using namespace Utilidades;

namespace {

const int ANCHO_MARCO = 66;          // columnas del marco, incluidos los bordes

}  // namespace

////////////////////////////////////////////////////////////////////////
// Name:       Menu::Menu(ruta)
// Purpose:    Implementation of Menu::Menu()
// Parameters:
// - ruta
// Return:     
////////////////////////////////////////////////////////////////////////
Menu::Menu(const std::string& ruta) : sistema(ruta), horaSimulada(false), minutos(0), dia(0) {}

// ---------------------------------------------------------------- dibujo de la consola

////////////////////////////////////////////////////////////////////////
// Name:       Menu::dibujarBanner()
// Purpose:    Implementation of Menu::dibujarBanner()
// Return:     void
////////////////////////////////////////////////////////////////////////
// Banner grande con las letras ESPE en arte ASCII y el mensaje de bienvenida.
void Menu::dibujarBanner() const {
   cout << "\n";
   cout << colorear("     ########    ######    ########    ########", COLOR_VERDE) << "\n"
        << colorear("     ##         ##    ##   ##     ##   ##", COLOR_VERDE) << "\n"
        << colorear("     ##         ##         ##     ##   ##", COLOR_VERDE) << "\n"
        << colorear("     ######      ######    ########    ######", COLOR_VERDE) << "\n"
        << colorear("     ##               ##   ##          ##", COLOR_VERDE) << "\n"
        << colorear("     ##         ##    ##   ##          ##", COLOR_VERDE) << "\n"
        << colorear("     ########    ######    ##          ########", COLOR_VERDE) << "\n\n"
        << "  " << colorear("Bienvenido al sistema de control de asistencia docente", COLOR_CIAN) << "\n"
        << "  Universidad de las Fuerzas Armadas ESPE\n";
}

////////////////////////////////////////////////////////////////////////
// Name:       Menu::dibujarLinea(relleno)
// Purpose:    Implementation of Menu::dibujarLinea()
// Parameters:
// - relleno
// Return:     void
////////////////////////////////////////////////////////////////////////
// Linea horizontal del marco: "+" + relleno + "+" (por ejemplo +=====+ o +-----+).
void Menu::dibujarLinea(char relleno) const {
   cout << "  " << colorear("+" + std::string(ANCHO_MARCO - 2, relleno) + "+", COLOR_GRIS) << "\n";
}

////////////////////////////////////////////////////////////////////////
// Name:       Menu::dibujarTexto(texto, color, centrado)
// Purpose:    Implementation of Menu::dibujarTexto()
// Parameters:
// - texto
// - color
// - centrado
// Return:     void
////////////////////////////////////////////////////////////////////////
// Una linea dentro del marco: "| texto |". El relleno con espacios se calcula con el
// texto SIN color (los codigos ANSI no ocupan columnas); si no cabe, se recorta.
void Menu::dibujarTexto(const std::string& texto, const char* color, bool centrado) const {
   const int interior = ANCHO_MARCO - 4;                        // "| " + texto + " |"
   std::string visible = texto;
   if (static_cast<int>(visible.size()) > interior) visible.resize(interior);
   const int sobra = interior - static_cast<int>(visible.size());
   const int izquierda = centrado ? sobra / 2 : 0;
   const std::string borde = colorear("|", COLOR_GRIS);
   cout << "  " << borde << " " << std::string(izquierda, ' ')
        << (color != nullptr ? colorear(visible, color) : visible)
        << std::string(sobra - izquierda, ' ') << " " << borde << "\n";
}

////////////////////////////////////////////////////////////////////////
// Name:       Menu::dibujarMarco(titulo)
// Purpose:    Implementation of Menu::dibujarMarco()
// Parameters:
// - titulo
// Return:     void
////////////////////////////////////////////////////////////////////////
// Titulo de una pantalla dentro de un marco doble:
//   +================================================================+
//   |                       REGISTRAR INGRESO                        |
//   +================================================================+
void Menu::dibujarMarco(const std::string& titulo) const {
   cout << "\n";
   dibujarLinea('=');
   dibujarTexto(titulo, COLOR_CIAN, true);
   dibujarLinea('=');
}

////////////////////////////////////////////////////////////////////////
// Name:       Menu::dibujarSeccion(nombre)
// Purpose:    Implementation of Menu::dibujarSeccion()
// Parameters:
// - nombre
// Return:     void
////////////////////////////////////////////////////////////////////////
// Separador de una seccion del menu: "+-- ASISTENCIA ------------------+".
void Menu::dibujarSeccion(const std::string& nombre) const {
   const std::string inicio = "+-- ";
   const std::string resto(ANCHO_MARCO - static_cast<int>(inicio.size() + nombre.size()) - 2, '-');
   cout << "  " << colorear(inicio, COLOR_GRIS) << colorear(nombre, COLOR_CIAN)
        << colorear(" " + resto + "+", COLOR_GRIS) << "\n";
}

////////////////////////////////////////////////////////////////////////
// Name:       Menu::dibujarOpcion(numero, texto)
// Purpose:    Implementation of Menu::dibujarOpcion()
// Parameters:
// - numero
// - texto
// Return:     void
////////////////////////////////////////////////////////////////////////
// Una opcion del menu dentro del marco: "|  [1]  Registrar ingreso   |".
void Menu::dibujarOpcion(int numero, const std::string& texto) const {
   std::string etiqueta = "[" + std::to_string(numero) + "]";
   etiqueta += std::string(etiqueta.size() < 5 ? 5 - etiqueta.size() : 1, ' ');   // alinea [1] y [10]
   dibujarTexto(" " + etiqueta + texto, nullptr, false);
}

////////////////////////////////////////////////////////////////////////
// Name:       Menu::mostrarExito(texto)
// Purpose:    Implementation of Menu::mostrarExito()
// Parameters:
// - texto
// Return:     void
////////////////////////////////////////////////////////////////////////
// Mensaje de exito en verde: "[OK] texto".
void Menu::mostrarExito(const std::string& texto) const {
   cout << "\n  " << colorear("[OK] " + texto, COLOR_VERDE) << "\n";
}

////////////////////////////////////////////////////////////////////////
// Name:       Menu::mostrarError(texto)
// Purpose:    Implementation of Menu::mostrarError()
// Parameters:
// - texto
// Return:     void
////////////////////////////////////////////////////////////////////////
// Mensaje de error en rojo: "[ERROR] texto". Los mensajes de fecha de Sistema ya
// empiezan con "Error:" ("Error: es sabado, no hay clases"), y no se repite la etiqueta.
void Menu::mostrarError(const std::string& texto) const {
   const bool yaTieneEtiqueta = texto.compare(0, 6, "Error:") == 0;
   cout << "\n  " << colorear((yaTieneEtiqueta ? "" : "[ERROR] ") + texto, COLOR_ROJO) << "\n";
}

////////////////////////////////////////////////////////////////////////
// Name:       Menu::mostrarAviso(texto)
// Purpose:    Implementation of Menu::mostrarAviso()
// Parameters:
// - texto
// Return:     void
////////////////////////////////////////////////////////////////////////
// Aviso en amarillo: "[AVISO] texto".
void Menu::mostrarAviso(const std::string& texto) const {
   cout << "  " << colorear("[AVISO] " + texto, COLOR_AMARILLO) << "\n";
}

////////////////////////////////////////////////////////////////////////
// Name:       Menu::estadoDelDia(color)
// Purpose:    Implementation of Menu::estadoDelDia()
// Parameters:
// - color
// Return:     std::string
////////////////////////////////////////////////////////////////////////
// Estado del dia vigente (real o simulado): "Dia laborable", "Fin de semana: no hay
// clases" o "Feriado: Navidad". Por referencia devuelve el color con que se muestra.
std::string Menu::estadoDelDia(const char*& color) const {
   std::string nombre;
   if (dia == 0 || dia == 6) {
      color = COLOR_AMARILLO;
      return "Fin de semana: no hay clases";
   }
   if (sistema.esFeriado(fecha, nombre)) {
      color = COLOR_AMARILLO;
      return "Feriado: " + nombre;
   }
   color = COLOR_VERDE;
   return "Dia laborable";
}

////////////////////////////////////////////////////////////////////////
// Name:       Menu::actualizarReloj()
// Purpose:    Implementation of Menu::actualizarReloj()
// Return:     void
////////////////////////////////////////////////////////////////////////
// Si no hay una hora simulada, toma la fecha y hora reales del computador.
// Luego cierra como SIN SALIDA los registros cuya tolerancia ya paso (vale igual
// con la hora simulada) y, si cerro alguno, guarda el archivo.
void Menu::actualizarReloj() {
   if (!horaSimulada) ahora(fecha, minutos, dia);
   if (sistema.cerrarRegistrosVencidos(fecha, minutos) > 0) sistema.guardar();
}

////////////////////////////////////////////////////////////////////////
// Name:       Menu::mostrarResultado(exito)
// Purpose:    Implementation of Menu::mostrarResultado()
// Parameters:
// - exito
// Return:     void
////////////////////////////////////////////////////////////////////////
// Muestra el mensaje que dejo Sistema ([OK] o [ERROR]). Si salio bien, guarda en el archivo.
void Menu::mostrarResultado(bool exito) {
   if (exito) mostrarExito(sistema.getMensaje());
   else mostrarError(sistema.getMensaje());
   if (exito) guardarCambios();
}

////////////////////////////////////////////////////////////////////////
// Name:       Menu::cargarDatos()
// Purpose:    Implementation of Menu::cargarDatos()
// Return:     void
////////////////////////////////////////////////////////////////////////
// Carga el archivo de datos y el de feriados al iniciar, y muestra cuantos datos
// entraron y que lineas se ignoraron.
void Menu::cargarDatos() {
   const int ignorados = sistema.cargar();
   if (ignorados < 0) {
      cout << "\n  No existe " << sistema.getRuta() << ": se creara al guardar el primer cambio.\n";
   } else {
      cout << "\n  Datos cargados desde " << sistema.getRuta() << ": " << sistema.getDocentes().obtenerTamanio()
           << " docente(s), " << sistema.getCursos().obtenerTamanio() << " curso(s), "
           << sistema.getRegistros().obtenerTamanio() << " registro(s).\n";
      if (ignorados > 0) mostrarAviso(std::to_string(ignorados) + " linea(s) del archivo se ignoraron.");
   }

   const int cantidadFeriados = sistema.cargarFeriados();
   if (cantidadFeriados < 0)
      mostrarAviso("No se pudo leer ni crear " + sistema.getRutaFeriados() + ": no se validaran feriados.");
   else
      cout << "  Feriados cargados desde " << sistema.getRutaFeriados() << ": " << cantidadFeriados << ".\n";

   const int lugares = sistema.cargarCampus();
   if (lugares < 0)
      mostrarAviso("No se pudo leer ni crear " + sistema.getRutaCampus() + ": no habra rutas.");
   else
      cout << "  Campus cargado desde " << sistema.getRutaCampus() << ": " << lugares << " lugar(es), "
           << sistema.contarAristas() << " camino(s).\n";

   // Lineas rechazadas del archivo de datos, del de feriados y del campus.
   for (Nodo<std::string>* n = sistema.getAvisos().getCabeza(); n != nullptr; n = n->siguiente)
      cout << "    - " << colorear(*(n->dato), COLOR_AMARILLO) << "\n";
}

////////////////////////////////////////////////////////////////////////
// Name:       Menu::guardarCambios()
// Purpose:    Implementation of Menu::guardarCambios()
// Return:     void
////////////////////////////////////////////////////////////////////////
// Guarda todo en el archivo e informa si hubo algun problema.
void Menu::guardarCambios() {
   if (sistema.guardar()) cout << "  Datos guardados en " << sistema.getRuta() << ".\n";
   else mostrarAviso("No se pudieron guardar los datos: " + sistema.getMensaje());
}

////////////////////////////////////////////////////////////////////////
// Name:       Menu::ejecutar()
// Purpose:    Implementation of Menu::ejecutar()
// Return:     void
////////////////////////////////////////////////////////////////////////
// Bucle del menu principal: se repite hasta que el usuario elige 0 (Salir).
void Menu::ejecutar() {
   activarColores();                 // modo de terminal virtual de Windows (colores ANSI)
   limpiarPantalla();
   dibujarBanner();
   cargarDatos();
   pausar();
   while (true) {
      actualizarReloj();
      limpiarPantalla();
      dibujarBanner();

      // Encabezado: titulo, fecha y hora del sistema y estado del dia.
      const char* colorEstado = COLOR_VERDE;
      const std::string estado = estadoDelDia(colorEstado);
      cout << "\n";
      dibujarLinea('=');
      dibujarTexto("CONTROL DE ASISTENCIA DOCENTE - ESPE", COLOR_CIAN, true);
      dibujarTexto(nombreDia(dia) + " " + fecha + "  " + formatoHora(minutos) +
                   (horaSimulada ? "  (HORA SIMULADA)" : ""), horaSimulada ? COLOR_AMARILLO : nullptr, true);
      dibujarTexto(estado, colorEstado, true);
      dibujarLinea('=');

      dibujarSeccion("ASISTENCIA");
      dibujarOpcion(1, "Registrar ingreso");
      dibujarOpcion(2, "Registrar salida");
      dibujarOpcion(3, "Ruta a mi proxima clase (Dijkstra desde el DCCO)");
      dibujarSeccion("BUSQUEDA Y CONSULTAS");
      dibujarOpcion(4, "Buscar docente por cedula (arbol binario)");
      dibujarOpcion(5, "Consultar asistencia de un docente (tabla hash)");
      dibujarOpcion(6, "Consultar asistencia en un rango de fechas");
      dibujarOpcion(7, "Consultar si una fecha es feriado");
      dibujarOpcion(8, "Ver arbol grafico");
      dibujarOpcion(9, "Ver grafo / ruta grafica");
      dibujarSeccion("SISTEMA");
      dibujarOpcion(10, "Menu de administrador");
      dibujarOpcion(11, "Simular fecha y hora (para pruebas)");
      dibujarOpcion(0, "Salir");
      dibujarLinea('=');
      cout << "\n";

      switch (leerOpcion("  Seleccione una opcion: ", 0, 11)) {
         case 1: registrarMarca(true); break;
         case 2: registrarMarca(false); break;
         case 3: rutaProximaClase(); break;
         case 4: buscarDocenteArbol(); break;
         case 5: consultarAsistencia(false); break;
         case 6: consultarAsistencia(true); break;
         case 7: consultarFeriado(); break;
         case 8: verArbolGrafico(); break;
         case 9: verGrafoGrafico(); break;
         case 10: menuAdministrador(); break;
         case 11: simularFechaHora(); break;
         case 0: cout << "\n  " << colorear("Hasta luego.", COLOR_CIAN) << "\n"; return;
      }
   }
}

// ---------------------------------------------------------------- docente

////////////////////////////////////////////////////////////////////////
// Name:       Menu::registrarMarca(esIngreso)
// Purpose:    Implementation of Menu::registrarMarca()
// Parameters:
// - esIngreso
// Return:     void
////////////////////////////////////////////////////////////////////////
// Pide la cedula del docente y registra su ingreso (true) o su salida (false).
void Menu::registrarMarca(bool esIngreso) {
   dibujarMarco(esIngreso ? "REGISTRAR INGRESO" : "REGISTRAR SALIDA");
   actualizarReloj();
   // Sabados, domingos y feriados los rechaza Sistema (tambien con la hora simulada).
   if (!sistema.validarDiaLaborable(fecha, dia)) {
      mostrarError(sistema.getMensaje());
      pausar();
      return;
   }
   const std::string cedula = leerCedula("  Ingrese su cedula: ");
   mostrarResultado(esIngreso ? sistema.registrarIngreso(cedula, dia, minutos, fecha)
                              : sistema.registrarSalida(cedula, dia, minutos, fecha));
   pausar();
}

////////////////////////////////////////////////////////////////////////
// Name:       Menu::simularFechaHora()
// Purpose:    Implementation of Menu::simularFechaHora()
// Return:     void
////////////////////////////////////////////////////////////////////////
// Permite probar el sistema con una fecha y hora inventadas, o volver a la hora real.
void Menu::simularFechaHora() {
   dibujarMarco("SIMULAR FECHA Y HORA");
   dibujarOpcion(1, "Usar una fecha y hora de prueba");
   dibujarOpcion(2, "Volver a la hora real");
   dibujarOpcion(0, "Cancelar");
   dibujarLinea('=');
   cout << "\n";
   const int opcion = leerOpcion("  Seleccione una opcion: ", 0, 2);
   if (opcion == 0) return;
   if (opcion == 2) {
      horaSimulada = false;
      mostrarExito("Se usa la hora real del equipo.");
      pausar();
      return;
   }
   const int nuevosMinutos = leerHora("  Hora (HH:MM, 24 horas): ");
   int nuevoDia = 0;
   fecha = leerFecha("  Fecha (dd/mm/aaaa): ", nuevoDia);
   minutos = nuevosMinutos;
   dia = nuevoDia;
   horaSimulada = true;
   mostrarExito("Fecha y hora simuladas configuradas. Las validaciones de dia y hora se aplican igual.");
   pausar();
}

////////////////////////////////////////////////////////////////////////
// Name:       Menu::buscarDocenteArbol()
// Purpose:    Implementation of Menu::buscarDocenteArbol()
// Return:     void
////////////////////////////////////////////////////////////////////////
// BUSCAR en el arbol binario: muestra los datos del docente, cuantas comparaciones
// hizo el arbol y el camino recorrido desde la raiz, y dibuja el arbol en texto.
void Menu::buscarDocenteArbol() {
   dibujarMarco("BUSCAR DOCENTE EN EL ARBOL");
   const NodoArbol* raiz = sistema.getRaizArbol();
   if (raiz == nullptr) {
      cout << "  El arbol esta vacio: no hay docentes registrados.\n";
      pausar();
      return;
   }
   const std::string cedula = leerCedula("  Cedula a buscar: ");
   ultimaCedulaBuscada = cedula;
   int comparaciones = 0;
   const Docente* docente = sistema.buscarEnArbol(cedula, comparaciones);

   if (docente == nullptr) mostrarError("No existe un docente con la cedula " + cedula + ".");
   else {
      cout << "\n  Docente encontrado:\n";
      mostrarDocente(docente);
   }
   const std::string camino = sistema.caminoEnArbol(cedula);
   cout << "\n  Comparaciones en el arbol: " << comparaciones
        << "  (docentes: " << sistema.contarNodosArbol(raiz) << ", altura: " << sistema.alturaArbol(raiz) << ")\n"
        << "  Camino desde la raiz: " << camino << "\n"
        << "\n  Arbol (girado: la raiz a la izquierda, los mayores arriba; * = camino recorrido):\n\n";
   imprimirArbol(raiz, 0, camino);
   pausar();
}

////////////////////////////////////////////////////////////////////////
// Name:       Menu::imprimirArbol(nodo, nivel, camino)
// Purpose:    Implementation of Menu::imprimirArbol()
// Parameters:
// - nodo
// - nivel
// - camino
// Return:     void
////////////////////////////////////////////////////////////////////////
// Dibuja el arbol en la consola girado 90 grados (recorrido inorden inverso:
// derecho, nodo, izquierdo). Cada nivel se sangra 6 espacios. Los nodos del
// camino de la ultima busqueda se marcan con *.
void Menu::imprimirArbol(const NodoArbol* nodo, int nivel, const std::string& camino) const {
   if (nodo == nullptr) return;
   imprimirArbol(nodo->getDerecho(), nivel + 1, camino);
   const std::string& cedula = nodo->getDocente()->getCedula();
   const bool enCamino = camino.find(cedula) != std::string::npos;
   cout << "  " << std::string(nivel * 6, ' ') << (enCamino ? "*" : " ") << cedula << " ("
        << nodo->getDocente()->getApellidos() << ")\n";
   imprimirArbol(nodo->getIzquierdo(), nivel + 1, camino);
}

////////////////////////////////////////////////////////////////////////
// Name:       Menu::consultarAsistencia(conRango)
// Purpose:    Implementation of Menu::consultarAsistencia()
// Parameters:
// - conRango
// Return:     void
////////////////////////////////////////////////////////////////////////
// CONSULTA en la tabla hash: pide la cedula (y, si conRango, dos fechas) y muestra
// todos los registros del docente con su resumen.
void Menu::consultarAsistencia(bool conRango) {
   dibujarMarco(conRango ? "CONSULTAR ASISTENCIA EN UN RANGO DE FECHAS" : "CONSULTAR ASISTENCIA DE UN DOCENTE");
   actualizarReloj();                 // cierra como SIN SALIDA lo que ya vencio antes de consultar
   const std::string cedula = leerCedula("  Cedula del docente: ");
   std::string desde, hasta;
   if (conRango) {
      int diaSemana = 0;
      desde = leerFecha("  Desde (dd/mm/aaaa): ", diaSemana);
      hasta = leerFecha("  Hasta (dd/mm/aaaa): ", diaSemana);
   }
   if (!sistema.consultarAsistencia(cedula, desde, hasta)) {
      mostrarError(sistema.getMensaje());
      pausar();
      return;
   }
   cout << "\n  Indice en la tabla hash: " << sistema.funcionHash(cedula) << " (de 0 a " << TAMANIO_HASH - 1 << ")\n"
        << "  " << sistema.getMensaje() << "\n";
   mostrarConsulta();
   pausar();
}

////////////////////////////////////////////////////////////////////////
// Name:       Menu::mostrarConsulta()
// Purpose:    Implementation of Menu::mostrarConsulta()
// Return:     void
////////////////////////////////////////////////////////////////////////
// Imprime los registros de la ultima consulta (fecha, NRC, ingreso, salida, estado)
// y el resumen: total, puntuales, atrasos, ausencias, sin salida y % de puntualidad.
void Menu::mostrarConsulta() const {
   if (sistema.getConsultaTotal() == 0) return;
   cout << "\n  " << std::left << std::setw(12) << "Fecha" << std::setw(8) << "NRC" << std::setw(13) << "Franja"
        << std::setw(9) << "Ingreso" << std::setw(8) << "Salida" << "Estado\n";
   for (const NodoHash* n = sistema.getConsulta(); n != nullptr; n = n->getSiguiente()) {
      const RegistroAsistencia* r = n->getRegistro();
      cout << "  " << std::left << std::setw(12) << r->getFecha() << std::setw(8) << r->getNrc()
           << std::setw(13) << textoFranja(r->getFranja())
           << std::setw(9) << (r->tieneIngreso() ? formatoHora(r->getHoraIngreso()) : "--")
           << std::setw(8) << (r->tieneSalida() ? formatoHora(r->getHoraSalida()) : "--") << r->getEstado()
           << (r->esSinSalida() ? " / SIN SALIDA" : (r->isActivo() ? " / EN CLASE" : "")) << "\n";
   }
   cout << "\n  Resumen:\n"
        << "    Total de clases: " << sistema.getConsultaTotal() << "\n"
        << "    Puntuales:       " << sistema.getConsultaPuntuales() << "\n"
        << "    Atrasos:         " << sistema.getConsultaAtrasos() << "\n"
        << "    Ausencias:       " << sistema.getConsultaAusencias() << "\n"
        << "    Sin salida:      " << sistema.getConsultaSinSalida() << "\n"
        << "    Puntualidad:     " << std::fixed << std::setprecision(1) << sistema.getPorcentajePuntualidad()
        << " %\n";
   cout.unsetf(std::ios::fixed);
}

////////////////////////////////////////////////////////////////////////
// Name:       Menu::rutaProximaClase()
// Purpose:    Implementation of Menu::rutaProximaClase()
// Return:     void
////////////////////////////////////////////////////////////////////////
// Pide la cedula, busca la proxima clase del docente y muestra la ruta mas corta
// desde el DCCO hasta su bloque: "DCCO -> Bloque B -> Bloque D: 7 min".
void Menu::rutaProximaClase() {
   dibujarMarco("RUTA A MI PROXIMA CLASE");
   actualizarReloj();
   const std::string cedula = leerCedula("  Ingrese su cedula: ");
   std::string bloque;
   const bool exito = sistema.rutaProximaClase(cedula, dia, minutos, bloque);
   if (exito) mostrarExito(sistema.getMensaje());
   else mostrarError(sistema.getMensaje());
   if (exito) ultimoDestino = bloque;
   pausar();
}

////////////////////////////////////////////////////////////////////////
// Name:       Menu::verArbolGrafico()
// Purpose:    Implementation of Menu::verArbolGrafico()
// Return:     void
////////////////////////////////////////////////////////////////////////
// Abre la ventana de raylib con el arbol. Pide una cedula para resaltar su camino
// (ENTER = la ultima buscada). Al cerrar la ventana se vuelve a este menu.
void Menu::verArbolGrafico() {
   dibujarMarco("VER ARBOL GRAFICO");
   if (!ultimaCedulaBuscada.empty()) cout << "  Ultima cedula buscada: " << ultimaCedulaBuscada << "\n";
   std::string cedula = leerTexto("  Cedula a resaltar (ENTER = la ultima buscada, 0 = ninguna): ");
   if (cedula.empty()) cedula = ultimaCedulaBuscada;
   else if (cedula == "0") cedula.clear();
   else if (!motivoCedulaInvalida(cedula).empty()) {
      mostrarError(motivoCedulaInvalida(cedula) + " Se mostrara el arbol sin resaltar.");
      cedula.clear();
   }
   if (!cedula.empty()) ultimaCedulaBuscada = cedula;
   cout << "\n  Abriendo la ventana... (ESC o cerrarla para volver)\n";
   Graficos::mostrarArbol(sistema.getRaizArbol(), cedula);
}

////////////////////////////////////////////////////////////////////////
// Name:       Menu::verGrafoGrafico()
// Purpose:    Implementation of Menu::verGrafoGrafico()
// Return:     void
////////////////////////////////////////////////////////////////////////
// Calcula Dijkstra desde el DCCO y abre la ventana de raylib con el grafo. Pide el
// lugar cuyo camino mas corto se resalta (0 = solo distancias).
void Menu::verGrafoGrafico() {
   dibujarMarco("VER GRAFO / RUTA GRAFICA");
   if (!sistema.dijkstra(VERTICE_ORIGEN)) {
      mostrarError(sistema.getMensaje());
      pausar();
      return;
   }
   if (!ultimoDestino.empty()) cout << "  Ultimo destino calculado: " << ultimoDestino << "\n";
   const std::string destino = pedirLugar("Lugar a resaltar (ruta desde el DCCO)", "Ninguno: solo distancias");
   if (!destino.empty()) {
      ultimoDestino = destino;
      cout << "\n  Ruta: " << sistema.caminoA(destino) << "\n";
   }
   cout << "\n  Abriendo la ventana... (ESC o cerrarla para volver)\n";
   Graficos::mostrarGrafo(sistema.getVertices(), destino);
}

////////////////////////////////////////////////////////////////////////
// Name:       Menu::consultarFeriado()
// Purpose:    Implementation of Menu::consultarFeriado()
// Return:     void
////////////////////////////////////////////////////////////////////////
// Pide una fecha y dice si ese dia hay clases: dia laborable, fin de semana o feriado
// (usa la lista de feriados de Sistema). Al final muestra todos los feriados cargados.
void Menu::consultarFeriado() {
   dibujarMarco("CONSULTAR SI UNA FECHA ES FERIADO");
   int diaSemana = 0;
   const std::string consultada = leerFecha("  Fecha (dd/mm/aaaa): ", diaSemana);
   std::string nombre;
   const std::string texto = consultada + " (" + nombreDia(diaSemana) + "): ";
   if (sistema.esFeriado(consultada, nombre))
      cout << "\n  " << colorear(texto + "Feriado: " + nombre + ". No hay clases.", COLOR_AMARILLO) << "\n";
   else if (diaSemana == 0 || diaSemana == 6)
      cout << "\n  " << colorear(texto + "Fin de semana: no hay clases.", COLOR_AMARILLO) << "\n";
   else
      cout << "\n  " << colorear(texto + "Dia laborable.", COLOR_VERDE) << "\n";

   cout << "\n  Feriados cargados desde " << sistema.getRutaFeriados() << " ("
        << sistema.getFeriados().obtenerTamanio() << "):\n";
   for (Nodo<std::string>* n = sistema.getFeriados().getCabeza(); n != nullptr; n = n->siguiente) {
      const std::string& linea = *(n->dato);
      const std::size_t separador = linea.find('|');
      cout << "    " << std::left << std::setw(12) << linea.substr(0, separador) << linea.substr(separador + 1) << "\n";
   }
   pausar();
}

// ---------------------------------------------------------------- administrador

////////////////////////////////////////////////////////////////////////
// Name:       Menu::menuAdministrador()
// Purpose:    Implementation of Menu::menuAdministrador()
// Return:     void
////////////////////////////////////////////////////////////////////////
// Submenu del administrador. Se repite hasta que el usuario elige 0 (Volver).
void Menu::menuAdministrador() {
   while (true) {
      limpiarPantalla();
      dibujarMarco("MENU DE ADMINISTRADOR");
      dibujarSeccion("GESTION");
      dibujarOpcion(1, "Gestion de docentes (buscar, insertar, eliminar...)");
      dibujarOpcion(2, "Gestion de NRC (buscar, insertar, eliminar...)");
      dibujarOpcion(3, "Asignar docente a un NRC");
      dibujarOpcion(4, "Agregar horario a un NRC");
      dibujarSeccion("REPORTES Y ESTRUCTURAS");
      dibujarOpcion(5, "Reporte de asistencia");
      dibujarOpcion(6, "Ver tabla hash de asistencia");
      dibujarOpcion(7, "Rutas desde el DCCO a todos los bloques");
      dibujarSeccion("DATOS");
      dibujarOpcion(8, "Cargar datos de ejemplo");
      dibujarOpcion(9, "Formatear informacion");
      dibujarOpcion(0, "Volver");
      dibujarLinea('=');
      cout << "\n";

      switch (leerOpcion("  Seleccione una opcion: ", 0, 9)) {
         case 1: menuDocentes(); break;
         case 2: menuCursos(); break;
         case 3: asignarDocente(); break;
         case 4: agregarHorario(); break;
         case 5: reporteAsistencia(); break;
         case 6: verTablaHash(); break;
         case 7: rutasDesdeDcco(); break;
         case 8: cargarDatosEjemplo(); break;
         case 9: formatearInformacion(); break;
         case 0: return;
      }
   }
}

////////////////////////////////////////////////////////////////////////
// Name:       Menu::registrarDocente()
// Purpose:    Implementation of Menu::registrarDocente()
// Return:     void
////////////////////////////////////////////////////////////////////////
// Pide cedula, nombres y apellidos. Cada dato se vuelve a pedir si es invalido.
void Menu::registrarDocente() {
   dibujarMarco("INSERTAR DOCENTE");
   std::string cedula;
   while (true) {
      cedula = leerCedula("  Cedula: ");
      if (sistema.obtenerDocente(cedula) == nullptr) break;      // no existe: se puede usar
      cout << "  " << colorear("Error: ya existe un docente registrado con la cedula " + cedula + ". Ingrese otra cedula.", COLOR_ROJO) << "\n";
   }
   const std::string nombres = leerTextoLetras("  Nombres: ", "Nombres", MAX_NOMBRE, "Carlos");
   const std::string apellidos = leerTextoLetras("  Apellidos: ", "Apellidos", MAX_NOMBRE, "Mendoza");
   mostrarResultado(sistema.registrarDocente(cedula, nombres, apellidos));
   pausar();
}

////////////////////////////////////////////////////////////////////////
// Name:       Menu::crearCurso()
// Purpose:    Implementation of Menu::crearCurso()
// Return:     void
////////////////////////////////////////////////////////////////////////
// Pide el NRC (que no debe existir) y el nombre de la materia.
void Menu::crearCurso() {
   dibujarMarco("INSERTAR NRC");
   std::string nrc;
   while (true) {
      nrc = leerNrc("  NRC: ");
      if (sistema.obtenerCurso(nrc) == nullptr) break;           // no existe: se puede usar
      cout << "  " << colorear("Error: ya existe un curso con el NRC " + nrc + ". Ingrese otro NRC.", COLOR_ROJO) << "\n";
   }
   const std::string materia = leerTextoLetras("  Materia: ", "Materia", MAX_MATERIA, "Estructura de Datos");
   const std::string bloque = pedirLugar("Bloque donde se dicta", "Sin bloque");
   if (sistema.crearCurso(nrc, materia) && !bloque.empty()) sistema.asignarBloque(nrc, bloque);
   const bool exito = sistema.obtenerCurso(nrc) != nullptr;
   if (exito) mostrarCurso(sistema.obtenerCurso(nrc));
   mostrarResultado(exito);
   pausar();
}

////////////////////////////////////////////////////////////////////////
// Name:       Menu::pedirLugar(titulo, ninguno)
// Purpose:    Implementation of Menu::pedirLugar()
// Parameters:
// - titulo
// - ninguno
// Return:     std::string
////////////////////////////////////////////////////////////////////////
// Muestra los lugares del campus numerados y pide uno. La opcion 0 ("ninguno") devuelve "".
std::string Menu::pedirLugar(const char* titulo, const char* ninguno) {
   if (sistema.getVertices() == nullptr) {
      cout << "  (No hay mapa del campus cargado.)\n";
      return "";
   }
   cout << "\n  " << titulo << ":\n  [0] " << ninguno << "\n";
   int cantidad = 0;
   for (const Vertice* v = sistema.getVertices(); v != nullptr; v = v->getSiguiente())
      cout << "  [" << ++cantidad << "] " << v->getNombre() << "\n";
   const int opcion = leerOpcion("  Opcion: ", 0, cantidad);
   const Vertice* v = sistema.getVertices();
   for (int i = 1; v != nullptr && i < opcion; ++i) v = v->getSiguiente();
   return (opcion == 0 || v == nullptr) ? "" : v->getNombre();
}

////////////////////////////////////////////////////////////////////////
// Name:       Menu::pedirCurso(nrc)
// Purpose:    Implementation of Menu::pedirCurso()
// Parameters:
// - nrc
// Return:     const Curso*
////////////////////////////////////////////////////////////////////////
// Pide un NRC. Si no existe, avisa, espera ENTER y devuelve nullptr.
const Curso* Menu::pedirCurso(std::string& nrc) {
   nrc = leerNrc("  NRC: ");
   const Curso* curso = sistema.obtenerCurso(nrc);
   if (curso == nullptr) {
      mostrarError("No existe un curso con el NRC " + nrc + ". Ingrese un NRC registrado (use Gestion de NRC > Imprimir para verlos).");
      pausar();
   }
   return curso;
}

////////////////////////////////////////////////////////////////////////
// Name:       Menu::asignarDocente()
// Purpose:    Implementation of Menu::asignarDocente()
// Return:     void
////////////////////////////////////////////////////////////////////////
// Asigna un docente a un NRC. Si el curso ya tenia otro docente, pide confirmacion.
void Menu::asignarDocente() {
   dibujarMarco("ASIGNAR DOCENTE A UN NRC");
   std::string nrc;
   const Curso* curso = pedirCurso(nrc);
   if (curso == nullptr) return;
   cout << "  Curso: " << curso->getMateria() << "\n";
   const std::string cedula = leerCedula("  Cedula del docente: ");

   if (sistema.obtenerDocente(cedula) == nullptr) {
      mostrarError("No existe un docente con la cedula " + cedula + ". Ingrese una cedula registrada (use Gestion de docentes > Imprimir) o registrelo primero.");
      pausar();
      return;
   }
   // Si el curso ya tiene otro docente, se pide confirmacion antes de reemplazarlo.
   if (curso->tieneDocente() && curso->getCedulaDocente() != cedula) {
      const Docente* actual = sistema.obtenerDocente(curso->getCedulaDocente());
      cout << "\n  Este NRC ya tiene asignado a "
           << (actual != nullptr ? actual->nombreCompleto() : curso->getCedulaDocente()) << ".\n";
      if (!leerConfirmacion("  Desea reemplazarlo? (s/n): ")) {
         cout << "\n  Operacion cancelada.\n";
         pausar();
         return;
      }
   }
   mostrarResultado(sistema.asignarDocente(nrc, cedula));
   pausar();
}

////////////////////////////////////////////////////////////////////////
// Name:       Menu::agregarHorario()
// Purpose:    Implementation of Menu::agregarHorario()
// Return:     void
////////////////////////////////////////////////////////////////////////
// Pide un NRC, un dia (1 a 5, de lunes a viernes) y una franja (1 a 7) y agrega ese horario al curso.
void Menu::agregarHorario() {
   dibujarMarco("AGREGAR HORARIO A UN NRC");
   std::string nrc;
   const Curso* curso = pedirCurso(nrc);
   if (curso == nullptr) return;
   cout << "  Curso: " << curso->getMateria() << "\n\n";
   for (int d = 1; d <= 5; ++d) cout << "  [" << d << "] " << nombreDia(d) << "\n";
   const int numeroDia = leerOpcion("  Dia: ", 1, 5);
   cout << "\n";
   for (int f = 1; f <= FRANJAS; ++f) cout << "  [" << f << "] " << textoFranja(f) << "\n";
   const int numeroFranja = leerOpcion("  Franja: ", 1, FRANJAS);
   mostrarResultado(sistema.agregarHorario(nrc, numeroDia, numeroFranja));
   pausar();
}

////////////////////////////////////////////////////////////////////////
// Name:       Menu::listarDocentes()
// Purpose:    Implementation of Menu::listarDocentes()
// Return:     void
////////////////////////////////////////////////////////////////////////
// Muestra una tabla con cada docente y los NRC que dicta.
void Menu::listarDocentes() const {
   dibujarMarco("IMPRIMIR DOCENTES");
   if (sistema.getDocentes().estaVacia()) {
      cout << "  No hay docentes registrados. Use la opcion Insertar docente.\n";
   } else {
      cout << "  " << std::left << std::setw(12) << "Cedula" << std::setw(30) << "Docente" << "NRC asignados\n";
      for (Nodo<Docente>* n = sistema.getDocentes().getCabeza(); n != nullptr; n = n->siguiente) {
         const Docente* d = n->dato;
         const std::string nrcs = nrcsDeDocente(d->getCedula());
         cout << "  " << std::left << std::setw(12) << d->getCedula() << std::setw(30) << d->nombreCompleto()
              << (nrcs.empty() ? "-" : nrcs) << "\n";
      }
      cout << "\n  Total: " << sistema.getDocentes().obtenerTamanio() << " docente(s).\n";
   }
   pausar();
}

////////////////////////////////////////////////////////////////////////
// Name:       Menu::mostrarFila(registro)
// Purpose:    Implementation of Menu::mostrarFila()
// Parameters:
// - registro
// Return:     void
////////////////////////////////////////////////////////////////////////
// Imprime una fila del reporte de asistencia (un registro).
void Menu::mostrarFila(const RegistroAsistencia* r) const {
   const Docente* d = sistema.obtenerDocente(r->getCedulaDocente());
   std::string nombre = (d != nullptr) ? d->nombreCompleto() : r->getCedulaDocente();
   if (nombre.size() > 20) nombre.resize(20);        // se recorta para que la tabla no se desalinee
   cout << "  " << std::left << std::setw(12) << r->getFecha() << std::setw(8) << r->getNrc()
        << std::setw(22) << nombre << std::setw(13) << textoFranja(r->getFranja())
        << std::setw(8) << (r->tieneIngreso() ? formatoHora(r->getHoraIngreso()) : "--")
        << std::setw(8) << (r->tieneSalida() ? formatoHora(r->getHoraSalida()) : "--")
        << r->getEstado() << (r->esSinSalida() ? " / SIN SALIDA" : (r->isActivo() ? " / EN CLASE" : "")) << "\n";
}

////////////////////////////////////////////////////////////////////////
// Name:       Menu::reporteAsistencia()
// Purpose:    Implementation of Menu::reporteAsistencia()
// Return:     void
////////////////////////////////////////////////////////////////////////
// Muestra todos los registros recorriendo la lista hacia adelante (antiguo a reciente)
// o hacia atras (reciente a antiguo), segun lo que elija el usuario.
void Menu::reporteAsistencia() const {
   dibujarMarco("REPORTE DE ASISTENCIA");
   if (sistema.getRegistros().estaVacia()) {
      cout << "  Aun no hay registros de asistencia.\n";
      pausar();
      return;
   }
   dibujarOpcion(1, "Del mas antiguo al mas reciente");
   dibujarOpcion(2, "Del mas reciente al mas antiguo");
   dibujarLinea('=');
   cout << "\n";
   const int orden = leerOpcion("  Recorrido: ", 1, 2);

   cout << "\n  " << std::left << std::setw(12) << "Fecha" << std::setw(8) << "NRC" << std::setw(22) << "Docente"
        << std::setw(13) << "Franja" << std::setw(8) << "Ingr." << std::setw(8) << "Sal." << "Estado\n";

   if (orden == 1) {
      // Hacia adelante: de la cabeza a la cola, usando "siguiente".
      for (Nodo<RegistroAsistencia>* n = sistema.getRegistros().getCabeza(); n != nullptr; n = n->siguiente)
         mostrarFila(n->dato);
   } else {
      // Hacia atras: de la cola a la cabeza, usando "anterior".
      for (Nodo<RegistroAsistencia>* n = sistema.getRegistros().getCola(); n != nullptr; n = n->anterior)
         mostrarFila(n->dato);
   }

   cout << "\n  Total de registros: " << sistema.getRegistros().obtenerTamanio() << "\n";
   pausar();
}

////////////////////////////////////////////////////////////////////////
// Name:       Menu::verTablaHash()
// Purpose:    Implementation of Menu::verTablaHash()
// Return:     void
////////////////////////////////////////////////////////////////////////
// Muestra cada indice de la tabla hash con sus cedulas (y cuantos registros tiene cada
// una) y el numero de colisiones. Al final, el total de colisiones y de cubetas usadas.
void Menu::verTablaHash() const {
   dibujarMarco("TABLA HASH DE ASISTENCIA (por cedula)");
   cout << "  Tamanio: " << TAMANIO_HASH << " cubetas. Funcion: h = (h * 37 + digito) % " << TAMANIO_HASH << "\n\n"
        << "  " << std::left << std::setw(8) << "Indice" << std::setw(11) << "Colision." << "Cedulas (registros)\n";
   int usadas = 0, colisiones = 0, registros = 0;
   for (int i = 0; i < TAMANIO_HASH; ++i) {
      const int enCubeta = sistema.contarEnCubeta(i);
      const int colisionesCubeta = sistema.contarColisiones(i);
      registros += enCubeta;
      colisiones += colisionesCubeta;
      if (enCubeta > 0) ++usadas;
      cout << "  [" << std::right << std::setw(2) << i << "]    " << std::left << std::setw(11) << colisionesCubeta
           << (enCubeta > 0 ? sistema.cedulasEnCubeta(i) : "-") << "\n";
   }
   cout << "\n  Registros: " << registros << "   Cubetas usadas: " << usadas << " de " << TAMANIO_HASH
        << "   Colisiones: " << colisiones << "\n";
   pausar();
}

////////////////////////////////////////////////////////////////////////
// Name:       Menu::rutasDesdeDcco()
// Purpose:    Implementation of Menu::rutasDesdeDcco()
// Return:     void
////////////////////////////////////////////////////////////////////////
// Calcula Dijkstra desde el DCCO y muestra la ruta mas corta a cada lugar del campus,
// y cuantos NRC se dictan en cada uno.
void Menu::rutasDesdeDcco() {
   dibujarMarco("RUTAS DESDE EL DCCO");
   if (!sistema.dijkstra(VERTICE_ORIGEN)) {
      mostrarError(sistema.getMensaje());
      pausar();
      return;
   }
   cout << "  Campus: " << sistema.contarVertices() << " lugares, " << sistema.contarAristas() << " caminos.\n\n";
   for (const Vertice* v = sistema.getVertices(); v != nullptr; v = v->getSiguiente()) {
      if (v->getNombre() == VERTICE_ORIGEN) continue;
      int cursosAqui = 0;
      for (Nodo<Curso>* n = sistema.getCursos().getCabeza(); n != nullptr; n = n->siguiente)
         if (n->dato->getBloque() == v->getNombre()) ++cursosAqui;
      const std::string camino = sistema.caminoA(v->getNombre());
      cout << "  " << std::left << std::setw(19) << v->getNombre()
           << (camino.empty() ? "sin camino desde el DCCO" : camino);
      if (cursosAqui > 0) cout << "   (" << cursosAqui << " NRC)";
      cout << "\n";
   }
   ultimoDestino.clear();
   pausar();
}

// ---------------------------------------------------------------- funciones de apoyo

////////////////////////////////////////////////////////////////////////
// Name:       Menu::nrcsDeDocente(cedula)
// Purpose:    Implementation of Menu::nrcsDeDocente()
// Parameters:
// - cedula
// Return:     std::string
////////////////////////////////////////////////////////////////////////
// Junta en un texto los NRC que dicta un docente: "14872 16210 ". Vacio si no tiene ninguno.
std::string Menu::nrcsDeDocente(const std::string& cedula) const {
   std::string nrcs;
   for (Nodo<Curso>* n = sistema.getCursos().getCabeza(); n != nullptr; n = n->siguiente)
      if (n->dato->getCedulaDocente() == cedula) nrcs += n->dato->getNrc() + " ";
   return nrcs;
}

////////////////////////////////////////////////////////////////////////
// Name:       Menu::horariosTexto(curso)
// Purpose:    Implementation of Menu::horariosTexto()
// Parameters:
// - curso
// Return:     std::string
////////////////////////////////////////////////////////////////////////
// Arma un texto con todos los horarios del curso: "Lunes 07:00-09:00, Martes 09:00-11:00".
std::string Menu::horariosTexto(const Curso* curso) const {
   std::string texto;
   for (Nodo<Horario>* n = curso->getHorarios().getCabeza(); n != nullptr; n = n->siguiente) {
      if (!texto.empty()) texto += ", ";
      texto += nombreDia(n->dato->getDia()) + " " + textoFranja(n->dato->getFranja());
   }
   return texto.empty() ? "Sin horarios" : texto;
}

////////////////////////////////////////////////////////////////////////
// Name:       Menu::mostrarDocente(docente)
// Purpose:    Implementation of Menu::mostrarDocente()
// Parameters:
// - docente
// Return:     void
////////////////////////////////////////////////////////////////////////
// Imprime todos los datos de un docente.
void Menu::mostrarDocente(const Docente* docente) const {
   const std::string nrcs = nrcsDeDocente(docente->getCedula());
   cout << "    Cedula:    " << docente->getCedula() << "\n"
        << "    Nombres:   " << docente->getNombres() << "\n"
        << "    Apellidos: " << docente->getApellidos() << "\n"
        << "    NRC:       " << (nrcs.empty() ? "Sin NRC asignados" : nrcs) << "\n";
}

////////////////////////////////////////////////////////////////////////
// Name:       Menu::mostrarCurso(curso)
// Purpose:    Implementation of Menu::mostrarCurso()
// Parameters:
// - curso
// Return:     void
////////////////////////////////////////////////////////////////////////
// Imprime todos los datos de un curso, incluido su docente y sus horarios.
void Menu::mostrarCurso(const Curso* curso) const {
   std::string docente = "Sin docente asignado";
   if (curso->tieneDocente()) {
      const Docente* d = sistema.obtenerDocente(curso->getCedulaDocente());
      docente = (d != nullptr ? d->nombreCompleto() : "Desconocido") + " (cedula " + curso->getCedulaDocente() + ")";
   }
   cout << "    NRC:       " << curso->getNrc() << "\n"
        << "    Materia:   " << curso->getMateria() << "\n"
        << "    Docente:   " << docente << "\n"
        << "    Bloque:    " << (curso->tieneBloque() ? curso->getBloque() : "Sin bloque") << "\n"
        << "    Horarios:  " << horariosTexto(curso) << "\n";
}

// ---------------------------------------------------------------- gestion de docentes

////////////////////////////////////////////////////////////////////////
// Name:       Menu::menuDocentes()
// Purpose:    Implementation of Menu::menuDocentes()
// Return:     void
////////////////////////////////////////////////////////////////////////
// Submenu de docentes: buscar, insertar, eliminar, imprimir y modificar.
void Menu::menuDocentes() {
   while (true) {
      limpiarPantalla();
      dibujarMarco("GESTION DE DOCENTES");
      dibujarOpcion(1, "Buscar docente");
      dibujarOpcion(2, "Insertar docente");
      dibujarOpcion(3, "Eliminar docente");
      dibujarOpcion(4, "Imprimir docentes");
      dibujarOpcion(5, "Modificar docente");
      dibujarOpcion(0, "Volver");
      dibujarLinea('=');
      cout << "\n";

      switch (leerOpcion("  Seleccione una opcion: ", 0, 5)) {
         case 1: buscarDocente(); break;
         case 2: registrarDocente(); break;
         case 3: eliminarDocente(); break;
         case 4: listarDocentes(); break;
         case 5: modificarDocente(); break;
         case 0: return;
      }
   }
}

////////////////////////////////////////////////////////////////////////
// Name:       Menu::buscarDocente()
// Purpose:    Implementation of Menu::buscarDocente()
// Return:     void
////////////////////////////////////////////////////////////////////////
// BUSCAR: pide una cedula y muestra los datos del docente si existe.
void Menu::buscarDocente() {
   dibujarMarco("BUSCAR DOCENTE");
   if (sistema.getDocentes().estaVacia()) {
      cout << "  No hay docentes registrados. Use la opcion Insertar docente.\n";
      pausar();
      return;
   }
   const std::string cedula = leerCedula("  Cedula del docente a buscar: ");
   int comparaciones = 0;
   const Docente* docente = sistema.buscarEnArbol(cedula, comparaciones);   // busca en el arbol
   ultimaCedulaBuscada = cedula;
   if (docente == nullptr) {
      mostrarError("No existe un docente con la cedula " + cedula + ". Ingrese una cedula registrada (use la opcion Imprimir docentes para verlas).");
   } else {
      cout << "\n  Docente encontrado:\n";
      mostrarDocente(docente);
   }
   cout << "  Comparaciones en el arbol: " << comparaciones << "\n";
   pausar();
}

////////////////////////////////////////////////////////////////////////
// Name:       Menu::eliminarDocente()
// Purpose:    Implementation of Menu::eliminarDocente()
// Return:     void
////////////////////////////////////////////////////////////////////////
// ELIMINAR: muestra el docente y lo que se perderia, y pide confirmacion (s/n).
void Menu::eliminarDocente() {
   dibujarMarco("ELIMINAR DOCENTE");
   if (sistema.getDocentes().estaVacia()) {
      cout << "  No hay docentes registrados. No hay nada que eliminar.\n";
      pausar();
      return;
   }
   const std::string cedula = leerCedula("  Cedula del docente a eliminar: ");
   const Docente* docente = sistema.obtenerDocente(cedula);
   if (docente == nullptr) {
      mostrarError("No existe un docente con la cedula " + cedula + ". Ingrese una cedula registrada (use la opcion Imprimir docentes para verlas).");
      pausar();
      return;
   }
   cout << "\n  Se eliminara al siguiente docente:\n";
   mostrarDocente(docente);
   cout << "\n  Consecuencias:\n"
        << "    - " << sistema.contarCursosDeDocente(cedula) << " NRC quedaran sin docente asignado.\n"
        << "    - Se borraran " << sistema.contarRegistrosDeDocente(cedula) << " registro(s) de asistencia.\n\n";
   if (!leerConfirmacion("  Esta seguro de eliminarlo? (s/n): ")) {
      cout << "\n  Operacion cancelada. No se elimino nada.\n";
      pausar();
      return;
   }
   mostrarResultado(sistema.eliminarDocente(cedula));
   pausar();
}

////////////////////////////////////////////////////////////////////////
// Name:       Menu::modificarDocente()
// Purpose:    Implementation of Menu::modificarDocente()
// Return:     void
////////////////////////////////////////////////////////////////////////
// MODIFICAR: pide la cedula (la clave no cambia) y los nuevos nombres y apellidos.
void Menu::modificarDocente() {
   dibujarMarco("MODIFICAR DOCENTE");
   const std::string cedula = leerCedula("  Cedula del docente a modificar: ");
   const Docente* docente = sistema.obtenerDocente(cedula);
   if (docente == nullptr) {
      mostrarError("No existe un docente con la cedula " + cedula + ".");
      pausar();
      return;
   }
   cout << "\n  Datos actuales:\n";
   mostrarDocente(docente);
   cout << "\n  La cedula no se puede cambiar (es la clave del arbol de busqueda).\n";
   const std::string nombres = leerTextoLetras("  Nuevos nombres: ", "Nombres", MAX_NOMBRE, "Carlos");
   const std::string apellidos = leerTextoLetras("  Nuevos apellidos: ", "Apellidos", MAX_NOMBRE, "Mendoza");
   mostrarResultado(sistema.modificarDocente(cedula, nombres, apellidos));
   pausar();
}

// ---------------------------------------------------------------- gestion de NRC

////////////////////////////////////////////////////////////////////////
// Name:       Menu::menuCursos()
// Purpose:    Implementation of Menu::menuCursos()
// Return:     void
////////////////////////////////////////////////////////////////////////
// Submenu de NRC: buscar, insertar, eliminar, imprimir y modificar.
void Menu::menuCursos() {
   while (true) {
      limpiarPantalla();
      dibujarMarco("GESTION DE NRC");
      dibujarOpcion(1, "Buscar NRC");
      dibujarOpcion(2, "Insertar NRC");
      dibujarOpcion(3, "Eliminar NRC");
      dibujarOpcion(4, "Imprimir NRC");
      dibujarOpcion(5, "Modificar NRC (materia y bloque)");
      dibujarOpcion(0, "Volver");
      dibujarLinea('=');
      cout << "\n";

      switch (leerOpcion("  Seleccione una opcion: ", 0, 5)) {
         case 1: buscarCurso(); break;
         case 2: crearCurso(); break;
         case 3: eliminarCurso(); break;
         case 4: listarCursos(); break;
         case 5: modificarCurso(); break;
         case 0: return;
      }
   }
}

////////////////////////////////////////////////////////////////////////
// Name:       Menu::buscarCurso()
// Purpose:    Implementation of Menu::buscarCurso()
// Return:     void
////////////////////////////////////////////////////////////////////////
// BUSCAR: pide un NRC y muestra los datos del curso si existe.
void Menu::buscarCurso() {
   dibujarMarco("BUSCAR NRC");
   if (sistema.getCursos().estaVacia()) {
      cout << "  No hay NRC registrados. Use la opcion Insertar NRC.\n";
      pausar();
      return;
   }
   const std::string nrc = leerNrc("  NRC a buscar: ");
   const Curso* curso = sistema.obtenerCurso(nrc);
   if (curso == nullptr) {
      mostrarError("No existe un curso con el NRC " + nrc + ". Ingrese un NRC registrado (use la opcion Imprimir NRC para verlos).");
   } else {
      cout << "\n  NRC encontrado:\n";
      mostrarCurso(curso);
   }
   pausar();
}

////////////////////////////////////////////////////////////////////////
// Name:       Menu::eliminarCurso()
// Purpose:    Implementation of Menu::eliminarCurso()
// Return:     void
////////////////////////////////////////////////////////////////////////
// ELIMINAR: muestra el curso y lo que se perderia, y pide confirmacion (s/n).
void Menu::eliminarCurso() {
   dibujarMarco("ELIMINAR NRC");
   if (sistema.getCursos().estaVacia()) {
      cout << "  No hay NRC registrados. No hay nada que eliminar.\n";
      pausar();
      return;
   }
   const std::string nrc = leerNrc("  NRC a eliminar: ");
   const Curso* curso = sistema.obtenerCurso(nrc);
   if (curso == nullptr) {
      mostrarError("No existe un curso con el NRC " + nrc + ". Ingrese un NRC registrado (use la opcion Imprimir NRC para verlos).");
      pausar();
      return;
   }
   cout << "\n  Se eliminara el siguiente NRC:\n";
   mostrarCurso(curso);
   cout << "\n  Consecuencias:\n"
        << "    - Se borraran sus " << curso->getHorarios().obtenerTamanio() << " horario(s).\n"
        << "    - Se borraran " << sistema.contarRegistrosDeCurso(nrc) << " registro(s) de asistencia.\n\n";
   if (!leerConfirmacion("  Esta seguro de eliminarlo? (s/n): ")) {
      cout << "\n  Operacion cancelada. No se elimino nada.\n";
      pausar();
      return;
   }
   mostrarResultado(sistema.eliminarCurso(nrc));
   pausar();
}

////////////////////////////////////////////////////////////////////////
// Name:       Menu::listarCursos()
// Purpose:    Implementation of Menu::listarCursos()
// Return:     void
////////////////////////////////////////////////////////////////////////
// IMPRIMIR: tabla con todos los NRC, su materia, su docente y sus horarios.
void Menu::listarCursos() const {
   dibujarMarco("IMPRIMIR NRC");
   if (sistema.getCursos().estaVacia()) {
      cout << "  No hay NRC registrados. Use la opcion Insertar NRC.\n";
   } else {
      cout << "  " << std::left << std::setw(8) << "NRC" << std::setw(26) << "Materia" << std::setw(24) << "Docente"
           << std::setw(12) << "Bloque" << "Horarios\n";
      for (Nodo<Curso>* n = sistema.getCursos().getCabeza(); n != nullptr; n = n->siguiente) {
         const Curso* c = n->dato;
         std::string materia = c->getMateria();
         if (materia.size() > 24) materia.resize(24);       // se recorta para no desalinear la tabla
         std::string docente = "Sin docente";
         if (c->tieneDocente()) {
            const Docente* d = sistema.obtenerDocente(c->getCedulaDocente());
            docente = (d != nullptr) ? d->nombreCompleto() : c->getCedulaDocente();
         }
         if (docente.size() > 22) docente.resize(22);
         std::string bloque = c->tieneBloque() ? c->getBloque() : "-";
         if (bloque.size() > 10) bloque.resize(10);
         cout << "  " << std::left << std::setw(8) << c->getNrc() << std::setw(26) << materia
              << std::setw(24) << docente << std::setw(12) << bloque << horariosTexto(c) << "\n";
      }
      cout << "\n  Total: " << sistema.getCursos().obtenerTamanio() << " NRC.\n";
   }
   pausar();
}

////////////////////////////////////////////////////////////////////////
// Name:       Menu::modificarCurso()
// Purpose:    Implementation of Menu::modificarCurso()
// Return:     void
////////////////////////////////////////////////////////////////////////
// MODIFICAR: cambia la materia y el bloque del campus de un NRC (el NRC no cambia).
void Menu::modificarCurso() {
   dibujarMarco("MODIFICAR NRC");
   std::string nrc;
   const Curso* curso = pedirCurso(nrc);
   if (curso == nullptr) return;
   cout << "\n  Datos actuales:\n";
   mostrarCurso(curso);
   cout << "\n";
   const std::string materia = leerTextoLetras("  Nueva materia: ", "Materia", MAX_MATERIA, "Estructura de Datos");
   const std::string bloque = pedirLugar("Bloque donde se dicta", "Sin bloque");
   mostrarResultado(sistema.modificarCurso(nrc, materia, bloque));
   pausar();
}

////////////////////////////////////////////////////////////////////////
// Name:       Menu::formatearInformacion()
// Purpose:    Implementation of Menu::formatearInformacion()
// Return:     void
////////////////////////////////////////////////////////////////////////
// Borra todos los datos si el usuario escribe exactamente "delete".
void Menu::formatearInformacion() {
   dibujarMarco("FORMATEAR INFORMACION");
   cout << "  Esta opcion borrara de forma irreversible TODA la informacion:\n"
        << "  docentes, NRC's, horarios y registros de asistencia.\n"
        << "  Si esta seguro/a de ejecutar la opcion ingrese la palabra \"delete\"\n\n";
   const std::string confirmacion = leerTexto("  Confirmacion: ");
   if (confirmacion != "delete") {
      mostrarError("Para confirmar debe escribir exactamente la palabra delete (en minusculas). Operacion cancelada.");
   } else if (sistema.formatear()) {
      mostrarExito("Informacion formateada y archivo eliminado.");
   } else {
      mostrarExito("Memoria vaciada. El archivo no existia o no se pudo eliminar.");
   }
   pausar();
}

////////////////////////////////////////////////////////////////////////
// Name:       Menu::contarResultado(exito, correctos, omitidos)
// Purpose:    Implementation of Menu::contarResultado()
// Parameters:
// - exito
// - correctos
// - omitidos
// Return:     void
////////////////////////////////////////////////////////////////////////
// Cuenta el resultado de una operacion; si fallo, muestra el motivo real.
void Menu::contarResultado(bool exito, int& correctos, int& omitidos) {
   if (exito) {
      ++correctos;
   } else {
      ++omitidos;
      cout << "  - Omitido: " << sistema.getMensaje() << "\n";
   }
}

////////////////////////////////////////////////////////////////////////
// Name:       Menu::cargarDatosEjemplo()
// Purpose:    Implementation of Menu::cargarDatosEjemplo()
// Return:     void
////////////////////////////////////////////////////////////////////////
// Carga 8 docentes, 3 cursos y sus horarios para poder probar el sistema.
// Si algo ya existia o falla, se informa en lugar de decir que todo salio bien.
void Menu::cargarDatosEjemplo() {
   dibujarMarco("DATOS DE EJEMPLO");
   int correctos = 0, omitidos = 0;
   contarResultado(sistema.registrarDocente("1710034065", "Carlos", "Mendoza"), correctos, omitidos);
   contarResultado(sistema.registrarDocente("0912345675", "Ana", "Paredes"), correctos, omitidos);
   // Mas docentes para que el arbol de busqueda tenga varios niveles.
   contarResultado(sistema.registrarDocente("0503124786", "Luis", "Andrade"), correctos, omitidos);
   contarResultado(sistema.registrarDocente("1804563219", "Sofia", "Benitez"), correctos, omitidos);
   contarResultado(sistema.registrarDocente("0109234567", "Jorge", "Cevallos"), correctos, omitidos);
   contarResultado(sistema.registrarDocente("1305678904", "Maria", "Duarte"), correctos, omitidos);
   contarResultado(sistema.registrarDocente("1708899123", "Pedro", "Espinoza"), correctos, omitidos);
   contarResultado(sistema.registrarDocente("2301456782", "Lucia", "Fierro"), correctos, omitidos);
   contarResultado(sistema.crearCurso("14872", "Estructura de Datos"), correctos, omitidos);
   contarResultado(sistema.crearCurso("16210", "Redes de Datos"), correctos, omitidos);
   contarResultado(sistema.crearCurso("15033", "Programacion Avanzada"), correctos, omitidos);
   contarResultado(sistema.asignarDocente("14872", "1710034065"), correctos, omitidos);
   contarResultado(sistema.asignarDocente("16210", "1710034065"), correctos, omitidos);
   contarResultado(sistema.asignarDocente("15033", "0912345675"), correctos, omitidos);
   contarResultado(sistema.agregarHorario("14872", 1, 1), correctos, omitidos);
   contarResultado(sistema.agregarHorario("16210", 1, 2), correctos, omitidos);
   contarResultado(sistema.agregarHorario("15033", 1, 1), correctos, omitidos);
   contarResultado(sistema.agregarHorario("14872", 3, 1), correctos, omitidos);
   // Bloques del campus (para la ruta con Dijkstra desde el DCCO).
   contarResultado(sistema.asignarBloque("14872", "Bloque D"), correctos, omitidos);
   contarResultado(sistema.asignarBloque("16210", "Bloque B"), correctos, omitidos);
   contarResultado(sistema.asignarBloque("15033", "Laboratorios"), correctos, omitidos);

   cout << "\n  Operaciones realizadas: " << correctos << " de " << (correctos + omitidos) << ".\n";
   if (omitidos > 0) cout << "  Las omitidas ya existian o tenian un error (ver arriba).\n";
   cout << "  Datos de ejemplo:\n"
        << "    Carlos Mendoza (cedula 1710034065): NRC 14872 (Bloque D) Lunes y Miercoles 07:00-09:00\n"
        << "                                        NRC 16210 (Bloque B) Lunes 09:00-11:00\n"
        << "    Ana Paredes    (cedula 0912345675): NRC 15033 (Laboratorios) Lunes 07:00-09:00\n"
        << "    Y 6 docentes mas sin NRC (para ver el arbol de busqueda con varios niveles).\n"
        << "  Tip: use la opcion 11 del menu principal para simular un lunes laborable a las 07:05\n"
        << "       (por ejemplo 09/11/2026; el 02/11 es feriado).\n";
   if (correctos > 0) guardarCambios();
   pausar();
}
