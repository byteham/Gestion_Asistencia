/***********************************************************************
 * Module:  Graficos.h
 * Author:  Usuario
 * Purpose: Declaration of the namespace Graficos (dibujos con raylib)
 ***********************************************************************/

#if !defined(__Asistencia_Graficos_h)
#define __Asistencia_Graficos_h

#include <string>
#include "Entidades.h"

// Dibujo del arbol de busqueda y del grafo del campus en una ventana de raylib.
// Es un namespace de funciones libres (como Utilidades), NO una clase: solo lee
// los nodos que Sistema expone con getRaizArbol() y getVertices(); no cambia nada.
// La ventana es redimensionable: todo se calcula en cada cuadro a partir de
// GetScreenWidth() y GetScreenHeight(). ESC o cerrar la ventana vuelve al menu.
// (raylib.h solo se incluye en Graficos.cpp, y ahi NO se incluye windows.h,
// porque ambos definen Rectangle, CloseWindow y DrawText.)
namespace Graficos {

// Dibuja el arbol: circulos con la cedula (y el nombre completo debajo), lineas a los
// hijos, x segun el orden inorden e y segun el nivel. Si cedulaBuscada no esta
// vacia, resalta el camino que recorre la busqueda desde la raiz.
// "cantidad" y "altura" las calcula Sistema.
void mostrarArbol(const NodoArbol* raiz, int cantidad, int altura, const std::string& cedulaBuscada);

// Dibuja el grafo del campus: vertices en sus coordenadas y aristas con su peso
// en minutos. Usa las distancias y punteros "anterior" del ultimo Dijkstra (quien
// llama debe ejecutar antes Sistema::dijkstra). Si destino no esta vacio, resalta
// el camino mas corto hasta el y muestra la distancia total. "origen" es el lugar
// desde el que se calculo ese Dijkstra.
// "ruta" es el texto de Sistema::caminoA(destino).
void mostrarGrafo(const Vertice* vertices, const std::string& origen, const std::string& destino,
                  const std::string& ruta);

}  // namespace Graficos

#endif
