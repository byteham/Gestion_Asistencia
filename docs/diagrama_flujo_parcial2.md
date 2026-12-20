# Diagramas de flujo - Segundo parcial

Sistema de Gestion de Asistencia Docente - ESPE.
Todas las validaciones se hacen en `Sistema` (no en `Menu`), por eso valen igual
con la hora real (`Utilidades::ahora`) y con la hora simulada.

Constantes usadas:

- `MINUTOS_PUNTUAL = 10`: el ingreso es PUNTUAL hasta inicio + 10 min.
- `MINUTOS_TOLERANCIA = 10`: la salida se acepta entre fin - 10 y fin + 10.
- `TAMANIO_HASH = 31`: cantidad de cubetas de la tabla hash (numero primo).

---

## 1. Validar dia laborable (se usa en ingreso y salida)

`Sistema::validarDiaLaborable(fecha, diaSemana)`

```mermaid
flowchart TD
    A([Inicio]) --> B{diaSemana == 6?}
    B -- Si --> B1[/"Error: es sabado, no hay clases"/] --> Z1([false])
    B -- No --> C{diaSemana == 0?}
    C -- Si --> C1[/"Error: es domingo, no hay clases"/] --> Z1
    C -- No --> D["esFeriado(fecha, nombre)<br/>recorre la ListaDoble feriados"]
    D --> E{Coincide dd/mm<br/>o dd/mm/aaaa?}
    E -- Si --> E1[/"Error: es feriado (25/12 Navidad)"/] --> Z1
    E -- No --> Z2([true])
```

---

## 2. Registrar ingreso

`Sistema::registrarIngreso(cedula, dia, minutos, fecha)`

```mermaid
flowchart TD
    A([Inicio]) --> R["cerrarRegistrosVencidos(fecha, minutos)<br/>activos con fin + 10 ya pasado<br/>pasan a SIN SALIDA (activo = false)"]
    R --> B{validarDiaLaborable?}
    B -- No --> X([Error: sabado / domingo / feriado])
    B -- Si --> C{Cedula valida?}
    C -- No --> X2([Error: motivo de la cedula])
    C -- Si --> D["buscarEnArbol(cedula)<br/>(arbol binario de busqueda)"]
    D --> E{Docente encontrado?}
    E -- No --> X3([Error: no existe el docente])
    E -- Si --> F["franja = franjaDeMinuto(minutos)"]
    F --> G{franja == 0?}
    G -- Si --> X4([Error: fuera del horario 07:00 - 21:00])
    G -- No --> H{"Tiene un curso con horario<br/>(dia, franja)?"}
    H -- No --> X5([Error: no tiene clase en esa franja])
    H -- Si --> J{"Ya existe registro<br/>(fecha, NRC, franja)?"}
    J -- Si --> X7([Error: ya registro su ingreso])
    J -- No --> I{"Tiene otro registro ACTIVO<br/>en esa fecha?"}
    I -- Si --> X6([Error: registre primero la salida del NRC activo])
    I -- No --> K{"minutos >= fin - 10?"}
    K -- Si --> X8([Error: ya es horario de salida])
    K -- No --> L["new RegistroAsistencia(...)<br/>activo = true<br/>insertar en ListaDoble registros"]
    L --> M["insertarEnHash(registro)"]
    M --> N{"minutos <= inicio + 10?"}
    N -- Si --> O([OK: PUNTUAL])
    N -- No --> P([OK: ATRASO])
```

---

## 3. Registrar salida (tolerancia y bandera activo)

`Sistema::registrarSalida(cedula, dia, minutos, fecha)`

La salida NO busca la franja de la hora actual (fin + 10 ya cae en la franja
siguiente): busca el registro **activo** del docente en esa fecha. Si ese dia se
declaro feriado cuando el docente ya estaba en clase, su salida se acepta igual.

```mermaid
flowchart TD
    A([Inicio]) --> R["cerrarRegistrosVencidos(fecha, minutos)"]
    R --> D["registro = buscarRegistroActivo(cedula, fecha)"]
    D --> B{"registro == nullptr y<br/>!validarDiaLaborable?"}
    B -- Si --> X([Error: sabado / domingo / feriado])
    B -- No --> C{"Cedula valida y<br/>buscarEnArbol(cedula) != nullptr?"}
    C -- No --> X2([Error: cedula invalida o docente inexistente])
    C -- Si --> E{registro == nullptr?}
    E -- Si --> X3([Error: no tiene un ingreso activo hoy<br/>o ya quedo SIN SALIDA por pasar fin + 10])
    E -- No --> F["fin = finFranja(registro.franja)<br/>desde = fin - 10<br/>hasta = fin + 10"]
    F --> G{"minutos < desde?"}
    G -- Si --> X4([Error: la salida solo se acepta entre desde y hasta])
    G -- No --> H{"minutos > hasta?"}
    H -- Si --> H1["activo = false (SIN SALIDA)"] --> X5([Error: fuera de la tolerancia, quedo SIN SALIDA])
    H -- No --> I["registro.registrarSalida(minutos)<br/>activo = false"]
    I --> J([OK: salida registrada])
```

Ejemplo con la franja 07:00 - 09:00 (fin = 09:00):

| Hora de salida | Resultado |
|:---:|:---|
| 08:49 (fin - 11) | Rechaza: "entre 08:50 y 09:10" |
| 08:50 (fin - 10) | Acepta |
| 09:10 (fin + 10) | Acepta |
| 09:11 (fin + 11) | Rechaza, el registro queda SIN SALIDA |

---

## 4. Buscar docente en el arbol binario (BUSCAR)

`Sistema::buscarEnArbol(cedula, comparaciones)` (recursivo). El arbol esta
ordenado por cedula y balanceado como AVL. `Sistema::obtenerDocente` lo usa, asi
cada ingreso y salida busca al docente en el arbol.

```mermaid
flowchart TD
    A(["buscarEnArbol(nodo = raizArbol, cedula)"]) --> B{nodo == nullptr?}
    B -- Si --> X([nullptr: no existe])
    B -- No --> C["comparaciones++"]
    C --> D{"cedula == nodo.docente.cedula?"}
    D -- Si --> Y([Devuelve nodo.docente])
    D -- No --> E{"cedula < nodo.docente.cedula?"}
    E -- Si --> F["buscarEnArbol(nodo.izquierdo, cedula)"] --> B
    E -- No --> G["buscarEnArbol(nodo.derecho, cedula)"] --> B
```

---

## 5. Consultar asistencia en la tabla hash (CONSULTAS)

`Sistema::consultarAsistencia(cedula)`.

```mermaid
flowchart TD
    A([Inicio]) --> B["liberarConsulta()<br/>(borra el resultado anterior)"]
    B --> C["indice = funcionHash(cedula)<br/>h = (h * 37 + digito) % 31<br/>por cada digito (Horner)"]
    C --> D["nodo = tablaHash[indice]"]
    D --> E{nodo == nullptr?}
    E -- Si --> K["Calcular % de puntualidad<br/>= puntuales * 100 / total"]
    K --> Z([true si total > 0])
    E -- No --> F{"nodo.registro.cedula == cedula?<br/>(descarta colisiones)"}
    F -- No --> N["nodo = nodo.siguiente"] --> E
    F -- Si --> H["Agregar al resultado (new NodoHash)<br/>total++"]
    H --> I{Estado}
    I -- AUSENTE --> I1[ausencias++]
    I -- PUNTUAL --> I2[puntuales++]
    I -- ATRASO --> I3[atrasos++]
    I1 & I2 & I3 --> J{"Sin salida y<br/>activo == false?"}
    J -- Si --> J1[sinSalida++] --> N
    J -- No --> N
```

---

## 6. Dijkstra desde el lugar de origen (sin arreglos ni priority_queue)

`Sistema::dijkstra(origen)`. El camino se reconstruye con `caminoA(destino)`
siguiendo los punteros `anterior`.

```mermaid
flowchart TD
    A([Inicio]) --> B["Para cada vertice v de la lista:<br/>v.distancia = INFINITO<br/>v.anterior = nullptr<br/>v.visitado = false"]
    B --> C["s = buscarVertice(origen)"]
    C --> D{s == nullptr?}
    D -- Si --> X([false: no existe el origen])
    D -- No --> E["s.distancia = 0"]
    E --> F["actual = no visitado con menor distancia<br/>(recorre toda la lista de vertices)"]
    F --> G{"actual == nullptr o<br/>actual.distancia == INFINITO?"}
    G -- Si --> Y([true: terminado])
    G -- No --> H["actual.visitado = true"]
    H --> I["a = actual.aristas"]
    I --> J{a == nullptr?}
    J -- Si --> F
    J -- No --> K{"!a.destino.visitado y<br/>actual.distancia + a.minutos<br/>< a.destino.distancia?"}
    K -- Si --> L["a.destino.distancia = actual.distancia + a.minutos<br/>a.destino.anterior = actual"]
    L --> M["a = a.siguiente"]
    K -- No --> M
    M --> J
```

Reconstruir el camino (`caminoA(destino)`):

```mermaid
flowchart LR
    A(["v = buscarVertice(destino)"]) --> B{"v.distancia == INFINITO?"}
    B -- Si --> X([Sin camino])
    B -- No --> C["texto = v.nombre"]
    C --> D["v = v.anterior"]
    D --> E{v == nullptr?}
    E -- No --> F["texto = v.nombre + ' -> ' + texto"] --> D
    E -- Si --> G(["'DCCO -> Bloque B -> Bloque D: 7 min'"])
```

---

## 7. Ausencias automaticas

`Sistema::registrarAusencias(desde, minutosDesde, hasta, minutosHasta)`. Con la hora
real la llama `revisarAusencias`, que empieza en la ultima revision guardada (linea `U`
del archivo). Con la hora simulada la llama `Menu::simularFechaHora`.

```mermaid
flowchart TD
    A([Inicio]) --> B["fecha = desde"]
    B --> C{"fecha > hasta o<br/>ya son 366 dias?"}
    C -- Si --> Z([Devuelve la cantidad registrada])
    C -- No --> D{Fin de semana o feriado?}
    D -- Si --> N["fecha = fechaSiguiente(fecha)"] --> C
    D -- No --> E["Para cada franja que termino en el periodo<br/>y cada curso con docente y clase en ella"]
    E --> F{"Ya existe registro<br/>(fecha, NRC, franja)?"}
    F -- Si --> G
    F -- No --> H["new RegistroAsistencia sin ingreso (AUSENTE)<br/>insertar en la lista y en el hash"] --> G{Quedan cursos o franjas?}
    G -- Si --> E
    G -- No --> N
```

---

## 8. Simulacion de fecha y hora

```mermaid
flowchart TD
    A([Elegir fecha y hora de prueba]) --> B["iniciarSimulacion()<br/>guarda los datos reales en el archivo"]
    B --> C{Se pudo guardar?}
    C -- No --> X([Error: no se inicia la simulacion])
    C -- Si --> D["simulando = true<br/>los cambios quedan solo en memoria"]
    D --> E([Volver a la hora real])
    E --> F["terminarSimulacion()<br/>vacia la memoria y vuelve a leer los archivos"]
    F --> G([Datos reales recuperados])
```
