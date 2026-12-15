# Informe técnico final de Compiladores LP

**Análisis léxico, tabla de símbolos, análisis sintáctico, AST e interpretación**

Repositorio [Quetzalq4321q/Compiladores](https://github.com/Quetzalq4321q/Compiladores). Base de la revisión `21e2fd5`, correspondiente a la distribución vertical del AST.

## 1. Resumen y alcance

Compiladores LP procesa programas escritos en un lenguaje imperativo. El proyecto, desarrollado en C++20, valida la entrada, reconoce tokens, registra identificadores, comprueba la sintaxis y construye un árbol de sintaxis abstracta (AST). Los programas aceptados pueden ejecutarse mediante un intérprete. La CLI funciona en Windows y Linux. En Windows, la aplicación WinAPI también permite editar el código y visualizar el árbol.

La revisión final corrigió la lectura simulada de elementos de arreglo, precisó los diagnósticos y reportes de la CLI, reparó el enlace de los scripts de compilación directa e incorporó una validación automatizada para Linux y Docker. La comprobación de tipos y declaraciones como fase semántica estática queda fuera del alcance implementado. [README](../README.md) · [Registro de cambios](../CHANGELOG.md)

## 2. Evolución y arquitectura

| Hito | Resultado incorporado |
| --- | --- |
| 1.0.0 | Analizador léxico, registro de identificadores, diagnósticos e interfaz inicial. |
| 2.0.0 | Parser de descenso recursivo y AST textual. |
| 2.1.0 | Intérprete, pestaña de ejecución y empaquetado portátil. |
| 2.2.0 | Ampliación de pruebas de expresiones, arreglos, llamadas y recuperación sintáctica. |
| 2.3.0 y 2.3.1 | Vista gráfica del AST, exportación SVG y distribución vertical por niveles. |
| Revisión final | Corrección de `scanf` indexado, verificación de la CLI y documentación de entrega. |

El flujo parte de un archivo o del editor WinAPI. Tras validar el texto, el lexer genera tokens y la tabla de símbolos. El parser consume los tokens y genera el AST junto con sus diagnósticos. El árbol puede exportarse incluso cuando el análisis solo pudo recuperarlo parcialmente. El intérprete se ejecuta si el programa supera el análisis léxico y sintáctico y el usuario solicita la ejecución.

| Módulo | Responsabilidad |
| --- | --- |
| `ErrorHandler` y `FileConverter` | Validar el archivo, obtener el texto y preparar diagnósticos y reportes. |
| `Token`, `Lexer` y `SymbolTable` | Clasificar lexemas, registrar líneas, indexar identificadores y emitir errores léxicos. |
| `Parser` y `AST` | Aplicar producciones, recuperar errores y representar declaraciones, comandos y expresiones. |
| `ASTGraph` y `ASTGraphView` | Disponer nodos, exportar el SVG y dibujar el grafo en Windows. |
| `Interpreter` | Evaluar el AST con valores y entornos de ejecución. |
| `cli_main.cpp` y `main.cpp` | Coordinar las fases en consola y WinAPI respectivamente. |

[Arquitectura y flujo de datos](../ARQUITECTURA.md) · [Módulos fuente](../src/)

## 3. Análisis léxico y tabla de símbolos

`Lexer` recorre el código con un índice y un contador de línea base 1. Omite espacios y comentarios de línea y bloque. Reconoce enteros, decimales, literales entre comillas, identificadores, palabras reservadas, delimitadores y operadores simples o compuestos. Ante entradas como una cadena sin cerrar, un número mal formado o un carácter desconocido, registra el lexema, la línea y el diagnóstico. La secuencia concluye con un token de fin de archivo.

Cada `Token` conserva `tipo`, `lexema`, `linea`, `symbolIndex` y `mensaje`. El campo `symbolIndex` enlaza un identificador con la tabla léxica. `SymbolTable` mantiene un vector `entradas` ordenado por primera aparición y un mapa `mapaIndices` para recuperar el índice de un nombre. Cada `SymbolEntry` contiene `pos`, `nombre`, `lineaIni` y `apariciones`. Un nombre repetido conserva su índice y agrega su nueva aparición.

En `entregable2_integral.lp`, `doble` recibe el índice 0 y aparece en su declaración y en su llamada, en las líneas 1 y 8. El índice identifica el lexema. Para resolver qué declaración corresponde a cada uso harían falta campos de tipo, clase y ámbito, además de una pasada sobre el AST. [Lexer](../src/Lexer.cpp) · [Tabla de símbolos](../src/SymbolTable.cpp) · [Programa integral](../tests/entregable2_integral.lp)

## 4. Sintaxis, recuperación y AST

El parser reconoce funciones opcionales antes de `main`. Cada bloque organiza primero sus declaraciones y después sus comandos. Se admiten tipos básicos `int`, `float`, `char`, `boolean` y `string`, dimensiones de arreglos y retorno `void`. Las sentencias incluyen asignación, llamada con `func`, `scanf`, `println`, `if` con `else` opcional, `while` y `return` con expresión.

Por orden de evaluación sintáctica, las expresiones agrupan primero los paréntesis y operadores unarios. Siguen `*`, `/` y `%`, luego `+` y `-`, la comparación, `&&` y por último `||`. Los operadores binarios repetibles se agrupan de izquierda a derecha. Por ejemplo, `1 + 2 * 3` produce un nodo de suma cuyo operando derecho es una multiplicación.

Ante un error, el parser registra la línea, el token encontrado, la construcción esperada y el mensaje. La recuperación busca el punto y coma, un cierre de bloque o el inicio reconocible de otra sentencia. Esto permite seguir analizando cuando la estructura restante lo permite.

El AST conserva nodos de programa, función, bloque, declaración, condición, llamada, operador y literal. `ast.txt` muestra su jerarquía y `ast.svg` presenta el árbol vectorial. Los hijos ocupan niveles inferiores y cada padre se centra entre su primer y último hijo. En Windows, la pestaña **AST Gráfico** permite ajustar el árbol a la vista, ampliarlo y consultar la etiqueta y línea de un nodo. [Parser](../src/Parser.cpp) · [Representación gráfica](../src/ASTGraph.cpp) · [Manual de usuario](../MANUAL_USUARIO.md)

## 5. Interpretación y alcance semántico

`RuntimeValue` representa enteros, flotantes, caracteres, booleanos, cadenas, arreglos y el valor `void`. `Environment` guarda variables en mapas encadenados por ámbito. El intérprete registra las funciones, inicia la ejecución en `main`, evalúa expresiones y selecciona ramas y ciclos. `println` acumula la salida. El reporte conserva esa salida, el retorno de LP, el tiempo medido y los diagnósticos de ejecución.

La comprobación en ejecución cubre casos como división por cero, una función inexistente e índices fuera de rango. Hay un límite de dos millones de pasos para contener ciclos accidentales. `scanf` simula una entrada de cero. Para `scanf(matriz[0][columna])`, el intérprete evalúa ambos índices, comprueba sus límites y actualiza el elemento sin reemplazar la matriz. Las pruebas verifican también que se mantenga el elemento vecino.

La validación semántica estática requeriría recorrer el AST después del parser y antes del intérprete. Esa fase podría resolver declaraciones por ámbito, verificar duplicados y comprobar asignaciones, parámetros, retorno y dimensiones. La tabla léxica actual registra nombres y líneas, y algunas inconsistencias se descubren solo al ejecutar el camino correspondiente. `--no-run` comprueba el análisis léxico y sintáctico. [Intérprete y valores](../src/Interpreter.cpp)

## 6. Salidas y distribución

| Salida | Contenido |
| --- | --- |
| `output/tokens.txt` | Secuencia y tabla con clase de token, lexema y línea. |
| `output/tabla_simbolos.txt` | Identificadores, índice, primera línea y apariciones. |
| `output/ast.txt` y `output/ast.svg` | Representaciones textual y vectorial del AST. |
| `output/errores.txt` | Diagnósticos léxicos y sintácticos. |
| `output/ejecucion.txt` | Salida, retorno y estado del intérprete. La CLI registra también el motivo de omisión. |

La CLI guarda los reportes relativos al directorio de trabajo. Sus códigos son `0` para proceso correcto, `1` para argumentos o entrada inválidos, `2` para errores del programa y `3` para fallos al guardar. El retorno de LP se registra por separado en `ejecucion.txt`. Para reproducir los ejemplos se usa `.lp`. La importación de `.docx` y `.pdf` está implementada en Windows. PDF requiere Microsoft Word.

El ZIP portátil de Windows se arma con `package_portable.ps1` después de compilar. Docker construye la aplicación de consola en una etapa GCC, ejecuta CTest y copia el binario y las bibliotecas compatibles a una base Debian. Compose monta los directorios de entrada y salida. GitHub Actions ejecuta CTest, verifica la CLI y hace una prueba de arranque de la imagen. [Empaquetado](../package_portable.ps1) · [Dockerfile](../Dockerfile) · [Validación](../.github/workflows/validacion.yml)

## 7. Evidencia y reproducción

La revisión local se realizó en Windows x64 con MinGW GCC 15.2.0 y CMake en modo Release. Se construyeron `Compiladores.exe`, `compilador_lp.exe`, `test_lexer.exe` y `test_parser.exe`. CTest aprobó las dos suites. Los casos de consola se ejecutaron en un directorio de prueba con sus propios reportes.

| Comprobación | Resultado observado |
| --- | --- |
| CTest | `lexer` y `parser` aprobados. 2 de 2 suites. |
| `entregable2_integral.lp` | Código CLI `0`, impresión `Valor: 15`, retorno LP `-16` y seis reportes. El SVG contiene 73 nodos y 72 conexiones. |
| `entregable2_lectura_arreglo.lp` | Código CLI `0` e impresión `Leido: 0`. |
| Ejemplo integral con `--no-run` | Código CLI `0` y motivo de omisión en `ejecucion.txt`. |
| Tres ejemplos `entregable2_invalido_*.lp` | Código CLI `2`. El reporte registró 3 errores sintácticos en `estructura`, 2 en `expresion` y 1 en `indice`. |
| `scanf` con índice igual al tamaño del arreglo | Código CLI `2` y diagnóstico de índice fuera de rango durante la ejecución. |
| Archivo inexistente, opción desconocida o segundo archivo | Código CLI `1`. |
| `output` ocupado por un archivo | Código CLI `3`. |
| Compilación directa y ZIP portátil | Ambos comandos de compilación directa generaron sus ejecutables. El ZIP incluyó la biblioteca MinGW y las dos versiones del informe. Su CLI procesó `input/ejemplo.lp` y exportó `ast.svg`. |

Para reproducir la compilación y la validación, ejecute estos comandos desde la raíz del repositorio. En Windows, use MinGW con Ninja o el perfil de CLion y añada `.exe` a la ruta del ejecutable.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
cd build
./compilador_lp ../tests/entregable2_integral.lp
./compilador_lp --no-run ../tests/entregable2_lectura_arreglo.lp
./compilador_lp ../tests/entregable2_invalido_expresion.lp
```

La verificación local de la interfaz gráfica cubre su compilación. El flujo de GitHub Actions ejecuta las verificaciones de Linux y Docker en el repositorio remoto. [Suite del lexer](../tests/test_lexer.cpp) · [Suite del parser](../tests/test_parser.cpp)

## 8. Conclusiones

La entrega integra el análisis de LP, el AST en tres vistas y la interpretación bajo un flujo reproducible. El caso integral permite seguir una función, una expresión con precedencia, un arreglo, un condicional y un ciclo desde la fuente hasta el reporte. Los ejemplos inválidos permiten observar el rechazo sintáctico y distinguirlo de un error durante la ejecución.

La versión conserva dos límites principales del lenguaje. `for` se tokeniza y carece de una producción sintáctica. La comprobación estática de tipos y declaraciones sigue siendo una ampliación pendiente. `scanf` aporta una lectura simulada con destinos escalares e indexados, y su resultado depende de las reglas de ejecución descritas arriba.
