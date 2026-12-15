# Compiladores LP

Analizador léxico y sintáctico para programas LP, con construcción de un árbol de sintaxis abstracta (AST), diagnósticos y ejecución básica mediante intérprete. El ejecutable de consola procesa un archivo `.lp` de principio a fin; en Windows también hay una interfaz gráfica.

El [informe técnico final](docs/INFORME_FINAL.md) explica el proceso completo, las pruebas y el alcance de cada fase. También está disponible en [Word](docs/Informe_Final_Compiladores_LP.docx). Para operar la interfaz, consulte el [manual de usuario](MANUAL_USUARIO.md).

## Organización del código

| Archivo o módulo | Responsabilidad |
| --- | --- |
| `src/Token.*` | Define las clases de tokens y sus datos de ubicación. |
| `src/Lexer.*` | Convierte el texto fuente en tokens y registra errores léxicos. |
| `src/SymbolTable.*` | Almacena los identificadores encontrados por el analizador léxico. |
| `src/Parser.*` | Aplica la gramática por descenso recursivo, recupera errores y construye el AST. |
| `src/AST.*` | Define los nodos del programa y su representación textual en árbol. |
| `src/ASTGraph.*` | Transforma los nodos del AST en un grafo y exporta una imagen SVG. |
| `src/ASTGraphView.*` | Dibuja el grafo en la interfaz de Windows con desplazamiento y ampliación. |
| `src/ErrorHandler.*` | Valida la entrada y produce los reportes de tokens, símbolos y errores. |
| `src/Interpreter.*` | Ejecuta el AST cuando el programa fue aceptado. |
| `src/FileConverter.*` | Lee archivos de entrada admitidos por la aplicación. |
| `src/cli_main.cpp` | Coordina lectura, análisis, salida de consola y archivos de reporte. |
| `src/main.cpp` | Implementa la interfaz gráfica para Windows. |
| `tests/test_lexer.cpp`, `tests/test_parser.cpp` | Verifican el análisis léxico, sintáctico, AST e intérprete. |

Los archivos `.lp` de `tests/` incluyen ejemplos válidos e inválidos. `INFORME_ENTREGABLE2.md` resume la arquitectura, las decisiones y las limitaciones. `CHANGELOG.md` registra las modificaciones.

## Requisitos y compilación

- Compilador C++20 y CMake 3.20 o posterior.
- En Windows, MinGW-w64 para compilar la interfaz WinAPI y la consola. CLion puede abrir directamente `CMakeLists.txt`.
- En Linux, se compila la aplicación de consola y las pruebas. La interfaz WinAPI solo está disponible en Windows.

Desde una terminal en la raíz del repositorio:

```text
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

En Windows, los binarios se llaman `Compiladores.exe` (interfaz), `compilador_lp.exe`, `test_lexer.exe` y `test_parser.exe`. En Linux no tienen extensión `.exe` y no se genera `Compiladores`.

## Uso

```text
./build/compilador_lp --no-run tests/entregable2_integral.lp
./build/compilador_lp tests/entregable2_integral.lp
```

En Windows con Ninja y MinGW, use `.\build\compilador_lp.exe`. `--no-run` analiza y genera reportes sin ejecutar el programa. Si se omite la ruta, la consola busca `input/ejemplo.lp` y usa un ejemplo interno cuando ese archivo falta. Los reportes se guardan en `output/` del directorio de trabajo. `ejecucion.txt` identifica el resultado del intérprete o el motivo por el que se omitió la ejecución. La consola devuelve `0` si el proceso fue correcto, `1` ante errores de entrada o argumentos, `2` ante errores del programa y `3` si falla la escritura de los reportes.

En la interfaz de Windows, el botón **Analizar** abre la pestaña **AST Gráfico**. La raíz aparece arriba y cada nivel de hijos se distribuye debajo de su padre. La vista comienza ajustada para mostrar el árbol completo. `Ctrl` más rueda amplía alrededor del puntero; las barras recorren el árbol cuando está ampliado. **Ajustar AST** o un doble clic recupera la vista completa. Al señalar un nodo aparece su nombre y línea en la parte superior. La interfaz también guarda `output/ast.svg`, que puede abrirse en un navegador o visor SVG; `output/ast.txt` conserva una versión textual para inspección rápida. El grafo se genera sin instalar Graphviz ni otra dependencia externa.

Para probar el ZIP portátil en Windows x64, extraerlo completo en una carpeta con permisos de escritura y abrir `abrir_gui.bat` o `ejecutar_cli.bat`. El paquete se genera después de compilar en modo Release:

```powershell
cmake -S . -B cmake-build-release-portable -DCMAKE_BUILD_TYPE=Release
cmake --build cmake-build-release-portable
.\package_portable.ps1 -PackageName Compiladores-portable-windows-x64-arbol-completo
```

El resultado es `dist/Compiladores-portable-windows-x64-arbol-completo.zip`.

## Docker

```sh
docker compose build compilador
docker compose run --rm compilador --no-run input/ejemplo.lp
```

Compose monta `input/` para la entrada y `output/` para los reportes. La compilación de la imagen ejecuta ambas suites mediante CTest. [Validación en GitHub Actions](.github/workflows/validacion.yml).

## Sintaxis implementada

El programa contiene declaraciones de funciones opcionales y un bloque `main`. Las llamadas usan `func`; las declaraciones también pueden llevar ese prefijo. Se admiten tipos `int`, `float`, `char`, `boolean` y `string`, además de `void` para retorno; las variables y los parámetros tienen tipos básicos y pueden declarar dimensiones de arreglo. Las sentencias admitidas son asignación, llamada, `scanf`, `println`, `if` con `else` opcional, `while` y `return` con expresión. Los bloques se delimitan con llaves y las sentencias indicadas terminan en punto y coma.

De mayor a menor precedencia, las expresiones admiten paréntesis, `!` y signos unarios `+`/`-`; multiplicación, división y módulo; suma y resta; comparación; `&&`; y `||`. Los operadores binarios repetibles se agrupan de izquierda a derecha. La comparación admite una operación por nivel, conforme a la producción actual de la gramática. `println` acepta una lista de expresiones; `scanf` acepta identificadores con índices de arreglo opcionales.

Ejemplo mínimo:

```lp
func int doble(int n) {
    return n * 2;
}

void main() {
    int valor;
    valor = func doble(3 + 4);
    println("Resultado:", valor + 1);
    return valor;
}
```

`tests/entregable2_integral.lp` añade lectura, arreglo multidimensional, condicional, ciclo y operadores con distinta precedencia. Los archivos `tests/entregable2_invalido_*.lp` verifican rechazo y recuperación de errores. El reporte sintáctico incluye línea aproximada, token encontrado, construcción esperada y descripción. El AST se muestra como grafo nativo en Windows y se exporta como SVG en todas las plataformas.

## Limitaciones conocidas

- `for` se reconoce como palabra reservada en el analizador léxico, pero no tiene producción sintáctica implementada.
- El proyecto analiza sintaxis y ejecuta programas básicos; no implementa una comprobación semántica completa de tipos o usos de identificadores.
- `scanf` simula la lectura asignando cero al destino, incluidos los elementos de arreglos. Use `--no-run` para revisar solo la sintaxis.
- `.lp` y `.txt` funcionan en Windows y Linux. La importación de `.docx` y `.pdf` está implementada para Windows. El PDF requiere Microsoft Word.
- El intérprete limita el número de pasos para evitar ciclos indefinidos.
