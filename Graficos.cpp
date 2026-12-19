/***********************************************************************
 * Module:  Graficos.cpp
 * Author:  Usuario
 * Purpose: Implementation of the namespace Graficos (dibujos con raylib)
 ***********************************************************************/

// IMPORTANTE: no incluir windows.h en este archivo (choca con raylib).
#include "Graficos.h"
#include <string>
#include "raylib.h"

// Funciones y valores auxiliares privados de este archivo.
namespace {

// --- Colores ---
const Color FONDO = {245, 247, 250, 255};
const Color AZUL_TITULO = {20, 60, 110, 255};
const Color NODO = {70, 130, 180, 255};
const Color CAMINO = {255, 140, 0, 255};
const Color ENCONTRADO = {46, 160, 67, 255};
const Color ERROR_COLOR = {200, 50, 50, 255};
const Color LINEA = {160, 168, 178, 255};
const Color TEXTO = {40, 40, 40, 255};
const Color TEXTO_SUAVE = {110, 115, 120, 255};

// --- Margenes de la ventana (en pixeles) ---
const int MARGEN = 50;          // izquierda y derecha
const int ARRIBA = 105;         // espacio para el titulo y la informacion
const int ABAJO = 70;           // espacio para la leyenda y la ayuda

// Abre una ventana redimensionable con un tamanio inicial y un minimo.
void abrirVentana(const char* titulo) {
   SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
   SetTraceLogLevel(LOG_WARNING);          // sin mensajes de raylib en la consola
   InitWindow(1100, 700, titulo);
   SetWindowMinSize(560, 380);
   SetTargetFPS(30);
}

// Escribe un texto centrado en x.
void textoCentrado(const std::string& texto, float centroX, float y, int tamanio, Color color) {
   DrawText(texto.c_str(), static_cast<int>(centroX) - MeasureText(texto.c_str(), tamanio) / 2,
            static_cast<int>(y), tamanio, color);
}

// Mayor tamanio de letra (entre minimo y maximo) con el que el texto entra en "ancho" pixeles.
int tamanioQueCabe(const std::string& texto, float ancho, int maximo, int minimo) {
   int tamanio = maximo;
   while (tamanio > minimo && MeasureText(texto.c_str(), tamanio) > ancho) --tamanio;
   return tamanio;
}

// Encabezado comun: franja azul con el titulo y una linea de informacion.
void dibujarEncabezado(const char* titulo, const std::string& informacion) {
   const int ancho = GetScreenWidth();
   DrawRectangle(0, 0, ancho, 70, AZUL_TITULO);
   textoCentrado(titulo, ancho / 2.0f, 12, tamanioQueCabe(titulo, ancho - 20.0f, 26, 12), RAYWHITE);
   textoCentrado(informacion, ancho / 2.0f, 46, tamanioQueCabe(informacion, ancho - 20.0f, 18, 10), RAYWHITE);
}

// Tamanio de letra de la leyenda y del pie: mas chico en ventanas angostas.
int letraLeyenda() { return GetScreenWidth() < 900 ? 12 : 16; }

// Pie comun: como volver al menu.
void dibujarPie() {
   const char* ayuda = "ESC o cerrar la ventana: volver al menu   |   La ventana se puede redimensionar";
   textoCentrado(ayuda, GetScreenWidth() / 2.0f, GetScreenHeight() - 24.0f,
                 tamanioQueCabe(ayuda, GetScreenWidth() - 20.0f, 16, 10), TEXTO_SUAVE);
}

// Un elemento de la leyenda: circulo de color y texto. Devuelve la x donde sigue.
float elementoLeyenda(float x, float y, Color color, const char* texto) {
   const int tam = letraLeyenda();
   DrawCircle(static_cast<int>(x), static_cast<int>(y), tam / 2.0f, color);
   DrawText(texto, static_cast<int>(x) + tam, static_cast<int>(y) - tam / 2, tam, TEXTO);
   return x + tam * 2 + 4 + MeasureText(texto, tam);
}

// ------------------------------------------------------------------ arbol

// Cantidad de nodos del arbol (recursivo).
int contarNodos(const NodoArbol* nodo) {
   if (nodo == nullptr) return 0;
   return 1 + contarNodos(nodo->getIzquierdo()) + contarNodos(nodo->getDerecho());
}

// Altura del arbol (recursivo): 0 si esta vacio, 1 si es una hoja.
int alturaNodo(const NodoArbol* nodo) {
   if (nodo == nullptr) return 0;
   const int izquierda = alturaNodo(nodo->getIzquierdo());
   const int derecha = alturaNodo(nodo->getDerecho());
   return 1 + (izquierda > derecha ? izquierda : derecha);
}

// true si "nodo" esta en el camino que recorre la busqueda de "cedula" desde la raiz.
bool enCamino(const NodoArbol* raiz, const NodoArbol* nodo, const std::string& cedula) {
   if (cedula.empty()) return false;
   const NodoArbol* actual = raiz;
   while (actual != nullptr) {
      if (actual == nodo) return true;
      const std::string& clave = actual->getDocente()->getCedula();
      if (cedula == clave) return false;
      actual = (cedula < clave) ? actual->getIzquierdo() : actual->getDerecho();
   }
   return false;
}

// Distribucion del arbol en la ventana; se recalcula en cada cuadro.
float pasoX = 0;          // ancho de cada columna (una por nodo, en orden inorden)
float pasoY = 0;          // alto de cada nivel
float radio = 0;          // radio de los circulos

// Centro del nodo numero "indice" (orden inorden) en el nivel "nivel".
Vector2 posicionNodo(int indice, int nivel) {
   return Vector2{MARGEN + (indice + 0.5f) * pasoX, ARRIBA + radio + nivel * pasoY};
}

// Primera pasada: dibuja las lineas a los hijos (antes que los circulos, para que
// queden por debajo). "indice" cuenta los nodos en orden inorden; devuelve la
// posicion del nodo para que el padre dibuje su linea.
Vector2 dibujarLineas(const NodoArbol* nodo, int nivel, int& indice, const NodoArbol* raiz,
                      const std::string& cedula) {
   const Vector2 izquierdo = (nodo->getIzquierdo() != nullptr)
                                ? dibujarLineas(nodo->getIzquierdo(), nivel + 1, indice, raiz, cedula) : Vector2{0, 0};
   const Vector2 propio = posicionNodo(indice++, nivel);
   const Vector2 derecho = (nodo->getDerecho() != nullptr)
                              ? dibujarLineas(nodo->getDerecho(), nivel + 1, indice, raiz, cedula) : Vector2{0, 0};
   const bool yoEnCamino = enCamino(raiz, nodo, cedula);
   if (nodo->getIzquierdo() != nullptr) {
      const bool resaltar = yoEnCamino && enCamino(raiz, nodo->getIzquierdo(), cedula);
      DrawLineEx(propio, izquierdo, resaltar ? 5.0f : 2.0f, resaltar ? CAMINO : LINEA);
   }
   if (nodo->getDerecho() != nullptr) {
      const bool resaltar = yoEnCamino && enCamino(raiz, nodo->getDerecho(), cedula);
      DrawLineEx(propio, derecho, resaltar ? 5.0f : 2.0f, resaltar ? CAMINO : LINEA);
   }
   return propio;
}

// Segunda pasada: circulo con la cedula adentro y el apellido debajo.
void dibujarNodos(const NodoArbol* nodo, int nivel, int& indice, const NodoArbol* raiz, const std::string& cedula) {
   if (nodo == nullptr) return;
   dibujarNodos(nodo->getIzquierdo(), nivel + 1, indice, raiz, cedula);
   const Vector2 centro = posicionNodo(indice++, nivel);
   const std::string& clave = nodo->getDocente()->getCedula();

   Color color = NODO;
   if (enCamino(raiz, nodo, cedula)) color = CAMINO;
   if (!cedula.empty() && clave == cedula) color = ENCONTRADO;
   // La letra crece con el radio (10 a 18). Si la cedula no cabe en el circulo, el
   // nodo se ensancha a una elipse para que la cedula siempre se lea completa.
   int tamCedula = static_cast<int>(radio * 0.5f);
   if (tamCedula < 10) tamCedula = 10;
   if (tamCedula > 18) tamCedula = 18;
   const float mitadTexto = MeasureText(clave.c_str(), tamCedula) / 2.0f + 6;
   const float radioX = (mitadTexto > radio) ? mitadTexto : radio;
   DrawEllipse(static_cast<int>(centro.x), static_cast<int>(centro.y), radioX + 3, radio + 3, RAYWHITE);
   DrawEllipse(static_cast<int>(centro.x), static_cast<int>(centro.y), radioX, radio, color);
   textoCentrado(clave, centro.x, centro.y - tamCedula / 2.0f, tamCedula, RAYWHITE);
   const std::string& apellido = nodo->getDocente()->getApellidos();
   const int tamApellido = tamanioQueCabe(apellido, pasoX - 4, 16, 7);
   textoCentrado(apellido, centro.x, centro.y + radio + 4, tamApellido, TEXTO);

   dibujarNodos(nodo->getDerecho(), nivel + 1, indice, raiz, cedula);
}

// ------------------------------------------------------------------ grafo

// Vertice con ese nombre (nullptr si no existe).
const Vertice* verticePorNombre(const Vertice* vertices, const std::string& nombre) {
   for (const Vertice* v = vertices; v != nullptr; v = v->getSiguiente())
      if (v->getNombre() == nombre) return v;
   return nullptr;
}

// true si v esta en el camino mas corto hasta destino (siguiendo "anterior").
bool enRuta(const Vertice* destino, const Vertice* v) {
   for (const Vertice* a = destino; a != nullptr; a = a->getAnterior())
      if (a == v) return true;
   return false;
}

// Posicion del vertice en pixeles: sus coordenadas (0 a 1) escaladas al area de dibujo.
Vector2 posicionVertice(const Vertice* v) {
   const float ancho = static_cast<float>(GetScreenWidth() - 2 * MARGEN);
   const float alto = static_cast<float>(GetScreenHeight() - ARRIBA - ABAJO - 30);
   return Vector2{MARGEN + static_cast<float>(v->getX()) * ancho, ARRIBA + 15 + static_cast<float>(v->getY()) * alto};
}

// Texto de la ruta: "DCCO -> Bloque B -> Bloque D: 7 min".
std::string textoRuta(const Vertice* destino) {
   std::string camino = destino->getNombre();
   for (const Vertice* a = destino->getAnterior(); a != nullptr; a = a->getAnterior())
      camino = a->getNombre() + " -> " + camino;
   return camino + ": " + std::to_string(destino->getDistancia()) + " min";
}

}  // namespace

namespace Graficos {

////////////////////////////////////////////////////////////////////////
// Name:       Graficos::mostrarArbol(raiz, cedulaBuscada)
// Purpose:    Implementation of Graficos::mostrarArbol()
// Parameters:
// - raiz
// - cedulaBuscada
// Return:     void
////////////////////////////////////////////////////////////////////////
// Abre la ventana y dibuja el arbol hasta que se presione ESC o se cierre la ventana.
// Cada cuadro recalcula el tamanio de columnas, niveles y circulos con el tamanio
// actual de la ventana, por eso al redimensionarla el arbol se reacomoda.
void mostrarArbol(const NodoArbol* raiz, const std::string& cedulaBuscada) {
   abrirVentana("Arbol binario de busqueda (AVL) de docentes");
   const int cantidad = contarNodos(raiz);
   const int altura = alturaNodo(raiz);

   // Resultado de la busqueda (se calcula una vez): comparaciones y si se encontro.
   int comparaciones = 0;
   bool encontrada = false;
   for (const NodoArbol* n = raiz; n != nullptr && !cedulaBuscada.empty();) {
      ++comparaciones;
      const std::string& clave = n->getDocente()->getCedula();
      if (cedulaBuscada == clave) {
         encontrada = true;
         break;
      }
      n = (cedulaBuscada < clave) ? n->getIzquierdo() : n->getDerecho();
   }
   std::string informacion = std::to_string(cantidad) + " docente(s), altura " + std::to_string(altura);
   if (!cedulaBuscada.empty())
      informacion += "   |   Busqueda de " + cedulaBuscada + ": " +
                     (encontrada ? "encontrada" : "NO existe") + " con " + std::to_string(comparaciones) +
                     " comparacion(es)";

   while (!WindowShouldClose()) {
      const float ancho = static_cast<float>(GetScreenWidth());
      const float alto = static_cast<float>(GetScreenHeight());
      BeginDrawing();
      ClearBackground(FONDO);
      dibujarEncabezado("ARBOL AVL DE DOCENTES (ordenado por cedula)", informacion);

      if (raiz == nullptr) {
         textoCentrado("El arbol esta vacio: no hay docentes registrados.", ancho / 2, alto / 2, 22, TEXTO);
      } else {
         // Una columna por nodo (orden inorden) y una fila por nivel.
         pasoX = (ancho - 2 * MARGEN) / cantidad;
         const float altoUtil = alto - ARRIBA - ABAJO - 30;
         pasoY = (altura > 1) ? altoUtil / (altura - 1) : 0;
         radio = pasoX * 0.42f;
         if (altura > 1 && radio > pasoY * 0.32f) radio = pasoY * 0.32f;
         if (radio > 44) radio = 44;
         if (radio < 12) radio = 12;
         pasoY = (altura > 1) ? (altoUtil - 2 * radio) / (altura - 1) : 0;

         int indice = 0;
         dibujarLineas(raiz, 0, indice, raiz, cedulaBuscada);
         indice = 0;
         dibujarNodos(raiz, 0, indice, raiz, cedulaBuscada);
      }

      // Leyenda
      float x = MARGEN;
      const float y = alto - 52;
      x = elementoLeyenda(x, y, NODO, "Docente");
      if (!cedulaBuscada.empty()) {
         x = elementoLeyenda(x, y, CAMINO, "Camino recorrido");
         if (encontrada) elementoLeyenda(x, y, ENCONTRADO, "Cedula encontrada");
         else DrawText("La cedula no existe", static_cast<int>(x), static_cast<int>(y) - letraLeyenda() / 2,
                       letraLeyenda(), ERROR_COLOR);
      }
      dibujarPie();
      EndDrawing();
   }
   CloseWindow();
}

////////////////////////////////////////////////////////////////////////
// Name:       Graficos::mostrarGrafo(vertices, destino)
// Purpose:    Implementation of Graficos::mostrarGrafo()
// Parameters:
// - vertices
// - destino
// Return:     void
////////////////////////////////////////////////////////////////////////
// Abre la ventana y dibuja el campus hasta que se presione ESC o se cierre la ventana.
// Las posiciones salen de las coordenadas relativas (0 a 1) de cada vertice, asi que
// al redimensionar la ventana el mapa se estira con ella.
void mostrarGrafo(const Vertice* vertices, const std::string& destino) {
   abrirVentana("Grafo del campus - rutas desde el DCCO");
   const Vertice* llegada = destino.empty() ? nullptr : verticePorNombre(vertices, destino);
   const bool hayRuta = llegada != nullptr && llegada->getDistancia() < Utilidades::INFINITO;

   std::string informacion = "Pesos en minutos a pie. Distancias calculadas con Dijkstra desde el DCCO";
   if (!destino.empty())
      informacion = hayRuta ? "Ruta: " + textoRuta(llegada) : "No hay camino desde el DCCO hasta " + destino;

   while (!WindowShouldClose()) {
      const float ancho = static_cast<float>(GetScreenWidth());
      const float alto = static_cast<float>(GetScreenHeight());
      const float lado = (ancho < alto) ? ancho : alto;
      float r = lado * 0.03f;
      if (r < 12) r = 12;
      if (r > 26) r = 26;
      const int letraNombre = (ancho < 800) ? 13 : 16;

      BeginDrawing();
      ClearBackground(FONDO);
      dibujarEncabezado("GRAFO DEL CAMPUS ESPE", informacion);

      if (vertices == nullptr)
         textoCentrado("No hay mapa del campus cargado (campus.txt).", ancho / 2, alto / 2, 22, TEXTO);

      // Aristas: cada camino se guarda dos veces (una por sentido); se dibuja una sola.
      for (const Vertice* v = vertices; v != nullptr; v = v->getSiguiente()) {
         for (const Arista* e = v->getAristas(); e != nullptr; e = e->getSiguiente()) {
            const Vertice* w = e->getDestino();
            if (!(v->getNombre() < w->getNombre())) continue;
            const bool resaltar = hayRuta && enRuta(llegada, v) && enRuta(llegada, w) &&
                                  (v->getAnterior() == w || w->getAnterior() == v);
            const Vector2 a = posicionVertice(v);
            const Vector2 b = posicionVertice(w);
            DrawLineEx(a, b, resaltar ? 6.0f : 2.5f, resaltar ? CAMINO : LINEA);
            // Peso en el punto medio, sobre un recuadro para que se lea.
            const std::string peso = std::to_string(e->getMinutos());
            const int tam = (ancho < 800) ? 13 : 16;
            const int anchoPeso = MeasureText(peso.c_str(), tam);
            const Vector2 medio = Vector2{(a.x + b.x) / 2, (a.y + b.y) / 2};
            DrawRectangle(static_cast<int>(medio.x) - anchoPeso / 2 - 4, static_cast<int>(medio.y) - 10,
                          anchoPeso + 8, 20, resaltar ? CAMINO : RAYWHITE);
            DrawRectangleLines(static_cast<int>(medio.x) - anchoPeso / 2 - 4, static_cast<int>(medio.y) - 10,
                               anchoPeso + 8, 20, resaltar ? CAMINO : LINEA);
            textoCentrado(peso, medio.x, medio.y - 8, tam, resaltar ? RAYWHITE : TEXTO);
         }
      }

      // Vertices: circulo, nombre debajo y distancia desde el DCCO encima.
      for (const Vertice* v = vertices; v != nullptr; v = v->getSiguiente()) {
         const Vector2 centro = posicionVertice(v);
         Color color = NODO;
         if (hayRuta && enRuta(llegada, v)) color = CAMINO;
         if (v == llegada) color = hayRuta ? ENCONTRADO : ERROR_COLOR;
         if (v->getNombre() == Utilidades::VERTICE_ORIGEN) color = AZUL_TITULO;
         DrawCircleV(centro, r + 3, RAYWHITE);
         DrawCircleV(centro, r, color);
         textoCentrado(v->getNombre(), centro.x, centro.y + r + 4, letraNombre, TEXTO);
         if (v->getDistancia() < Utilidades::INFINITO) {
            const std::string minutos = std::to_string(v->getDistancia()) + " min";
            const int tam = tamanioQueCabe(minutos, r * 2 - 4, 14, 8);
            textoCentrado(minutos, centro.x, centro.y - tam / 2.0f, tam, RAYWHITE);
         }
      }

      // Leyenda
      float x = MARGEN;
      const float y = alto - 52;
      x = elementoLeyenda(x, y, AZUL_TITULO, "DCCO (origen)");
      x = elementoLeyenda(x, y, NODO, "Lugar (minutos desde el DCCO)");
      if (!destino.empty()) {
         x = elementoLeyenda(x, y, CAMINO, "Camino mas corto");
         elementoLeyenda(x, y, hayRuta ? ENCONTRADO : ERROR_COLOR, "Destino");
      }
      dibujarPie();
      EndDrawing();
   }
   CloseWindow();
}

}  // namespace Graficos
