# Compiladores LP

Compiladores LP analiza programas `.lp` en tres etapas, genera un árbol de sintaxis abstracta (AST) e interpreta los programas aceptados. La consola funciona en Windows y Linux. Windows también ofrece una interfaz gráfica WinAPI.

El [informe técnico final de Papichulko Team (PDF)](docs/Informe_Final_Compiladores_LP.pdf) documenta el historial, la gramática LL(1), la implementación y las pruebas. El [índice de la entrega](docs/INFORME_FINAL.md) enlaza las fuentes LaTeX y los ejemplos. Para operar la interfaz, consulte el [manual de usuario](MANUAL_USUARIO.md).

## Organización del código

| Archivo o módulo | Responsabilidad |
| --- | --- |
| `src/Token.*` | Define las clases de tokens y sus datos de ubicación. |
| `src/Lexer.*` | Convierte el texto fuente en tokens y registra errores léxicos. |
| `src/SymbolTable.*` | Almacena los identificadores encontrados por el analizador léxico. |
| `src/Parser.*` | Aplica la gramática por descenso recursivo, recupera errores y construye el AST. |
| `src/SemanticAnalyzer.*`, `src/semantica/` | Registran tipos, ámbitos y desplazamientos. Un archivo C++ por regla comprueba S1–S10. |
| `src/AST.*` | Define los nodos del programa y su representación textual en árbol. |
| `src/ASTGraph.*` | Transforma los nodos del AST en un grafo y exporta una imagen SVG. |
| `src/ASTGraphView.*` | Dibuja el grafo en la interfaz de Windows con desplazamiento y ampliación. |
| `src/ErrorHandler.*` | Valida la entrada y produce los reportes de tokens, símbolos y errores. |
| `src/Interpreter.*` | Ejecuta el AST cuando el programa fue aceptado. |
| `src/FileConverter.*` | Lee archivos de entrada admitidos por la aplicación. |
| `src/cli_main.cpp` | Coordina lectura, análisis, salida de consola y archivos de reporte. |
| `src/main.cpp` | Implementa la interfaz gráfica para Windows. |
| `tests/test_lexer.cpp`, `tests/test_parser.cpp`, `tests/test_semantic.cpp` | Verifican tokens, sintaxis, AST, semántica e interpretación. |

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

En Windows, los binarios se llaman `Compiladores.exe`, `compilador_lp.exe`, `test_lexer.exe`, `test_parser.exe` y `test_semantic.exe`. Linux genera la CLI y las pruebas como ejecutables sin extensión.

## Uso

```text
./build/compilador_lp --no-run tests/gramatica_documento_integral.lp
./build/compilador_lp tests/gramatica_documento_integral.lp
./build/compilador_lp --extendido tests/entregable2_integral.lp
```

En Windows con Ninja y MinGW, use `.\build\compilador_lp.exe`. `--no-run` analiza y genera reportes sin ejecutar el programa. Si se omite la ruta, la consola busca `input/ejemplo.lp` y usa un ejemplo interno cuando ese archivo falta. Los reportes se guardan en `output/` del directorio de trabajo. `ejecucion.txt` identifica el resultado del intérprete o el motivo por el que se omitió la ejecución. La consola devuelve `0` si el proceso fue correcto, `1` ante errores de entrada o argumentos, `2` ante errores del programa y `3` si falla la escritura de los reportes.

En la interfaz de Windows, el botón **Analizar** abre la pestaña **AST Gráfico**. La raíz aparece arriba y cada nivel de hijos se distribuye debajo de su padre. La vista comienza ajustada para mostrar el árbol completo. `Ctrl` más rueda amplía alrededor del puntero; las barras recorren el árbol cuando está ampliado. **Ajustar AST** o un doble clic recupera la vista completa. Al señalar un nodo aparece su nombre y línea en la parte superior. La interfaz también guarda `output/ast.svg`, que puede abrirse en un navegador o visor SVG; `output/ast.txt` conserva una versión textual para inspección rápida. El grafo se genera sin instalar Graphviz ni otra dependencia externa.

Para probar el [ZIP portátil del release](https://github.com/Quetzalq4321q/Compiladores/releases/tag/v2.4.0) en Windows x64, extráigalo en una carpeta con permisos de escritura y abra `abrir_gui.bat` o `ejecutar_cli.bat`. Genere el paquete después de compilar en modo Release.

```powershell
cmake -S . -B cmake-build-release-portable -DCMAKE_BUILD_TYPE=Release
cmake --build cmake-build-release-portable
.\package_portable.ps1 -PackageName Compiladores-v2.4.0-windows-x64
```

El resultado es `dist/Compiladores-v2.4.0-windows-x64.zip`.

## Docker

```sh
docker compose build compilador
docker compose run --rm compilador --no-run input/ejemplo.lp
```

Compose monta `input/` para la entrada y `output/` para los reportes. La compilación de la imagen ejecuta las tres suites mediante CTest. [Validación en GitHub Actions](.github/workflows/validacion.yml).

## Sintaxis implementada

El perfil predeterminado **Documento LP** usa la gramática de la cátedra. El programa contiene declaraciones opcionales de funciones antes de `main()`, que se escribe sin tipo. `func` introduce llamadas. Las llamadas autónomas se escriben sin punto y coma. Los tipos básicos son `int`, `float`, `char` y `boolean`, con `void` para el retorno de funciones. Las dimensiones de arreglo se indican en el tipo, por ejemplo `int[2] datos;`. Las declaraciones locales se ubican al comienzo del bloque.

La asignación recibe un identificador simple y un complemento que puede ser una expresión o una llamada completa. `println` recibe identificadores con índices opcionales, constantes numéricas o texto. `scanf` recibe identificadores con índices opcionales. También se admiten `if` con `else` opcional, `while` y `return` con expresión. Los signos unarios `+` y `-` preceden un término. Los niveles binarios, de mayor a menor prioridad, son `* / %`, `+ -`, comparación, `&&` y `||`. La comparación admite una operación por nivel.

Ejemplo mínimo:

```lp
int doble(int n) {
    return n * 2;
}

main() {
    int valor;
    valor = func doble(3 + 4);
    println("Resultado:", valor);
    return valor;
}
```

`tests/gramatica_documento_integral.lp` añade lectura, arreglo multidimensional, condicional y ciclo. Para los ejemplos históricos de los entregables 1 y 2, use `--extendido` en consola o **Gramatica → Extendida** en Windows. Ese perfil admite `void main()`, declaraciones con prefijo `func`, `string`, alias léxicos y las extensiones históricas de expresiones e índices. El reporte sintáctico incluye línea, token encontrado, construcción esperada y descripción.

## Análisis semántico

Se aplica a los dos perfiles tras un análisis léxico y sintáctico válido, también con `--no-run`. Si una regla falla, la CLI devuelve `2` y el intérprete queda bloqueado. `errores.txt` identifica la regla y la línea. `tabla_semantica.txt` contiene las declaraciones y sus atributos. `tabla_simbolos.txt` conserva el registro de lexemas del analizador léxico.

Los anchos de `char`, `float`, `int` y `boolean` son 1, 8, 4 y 1. Los arreglos multiplican el ancho base por sus dimensiones. Los parámetros preceden a las variables locales en el cálculo del desplazamiento, que empieza en cero para cada función. Se permite promover `int` a `float`. El retorno opcional de `main()` es un código entero.

```sh
./build/compilador_lp --no-run tests/semantica/S03_asignacion.lp
```

El [índice de demostración](tests/semantica/README.md) enlaza los archivos C++ y los ejemplos individuales, con una corrección sugerida en cada `.lp`.

## Limitaciones conocidas

- `for` se reconoce como palabra reservada en el analizador léxico, pero no tiene producción sintáctica implementada.
- `scanf` simula la lectura con el valor cero o vacío del tipo de destino. Los límites dinámicos de un índice se comprueban al ejecutar.
- `.lp` y `.txt` funcionan en Windows y Linux. La importación de `.docx` y `.pdf` está implementada para Windows. El PDF requiere Microsoft Word.
- El intérprete limita el número de pasos para evitar ciclos indefinidos.
