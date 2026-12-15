# Arquitectura de Compiladores LP

La consola y la aplicación WinAPI coordinan los mismos módulos de análisis, construcción del AST e interpretación. La consola se construye en Windows y Linux. La interfaz WinAPI se construye en Windows.

```mermaid
flowchart TD
    A[Archivo fuente] --> B[Validar archivo y leer texto]
    C[Editor WinAPI] --> D[Validar texto fuente]
    B --> D
    D --> E[Lexer]
    E --> T[Tokens]
    E --> S[Tabla de símbolos]
    E --> F[Errores léxicos]
    T --> P[Parser de descenso recursivo]
    P --> G[AST]
    P --> H[Errores sintácticos]
    G --> R[Árbol en texto, SVG y vista WinAPI]
    G --> Q{¿Léxico y sintaxis válidos?}
    F --> Q
    H --> Q
    Q -- Sí --> X[SemanticAnalyzer]
    X --> Y[Tabla semántica y diagnósticos S1 a S10]
    X -- Válido y se solicita ejecución --> I[Intérprete y entornos]
    I --> J[Salida, retorno y errores de ejecución]
```

## Entrada y análisis léxico

`ErrorHandler` comprueba el formato, la accesibilidad y el contenido básico de la entrada. `FileConverter` lee `.lp` y `.txt` en ambas plataformas. En Windows también extrae texto de `.docx` y `.pdf`. La conversión de PDF requiere Microsoft Word.

`Lexer` mantiene la posición y la línea, y clasifica los caracteres según el estado del escaneo. Reconoce comentarios, identificadores, palabras reservadas, números, texto, operadores y delimitadores. Usa un carácter de anticipación para distinguir comentarios y operadores de varios caracteres. Registra incidencias y continúa el escaneo cuando es posible.

| Entrada desde el estado inicial | Transición o decisión |
| --- | --- |
| Dígito | Consume la secuencia entera. Un punto abre la parte decimal. Una secuencia numérica mal formada genera un diagnóstico. |
| Letra o guion bajo | Consume el identificador y consulta el diccionario de palabras reservadas. |
| Comilla | Consume el literal hasta el cierre. El fin de línea o del archivo puede indicar un literal incompleto. |
| Barra `/` | El carácter siguiente permite elegir entre comentario de línea, comentario de bloque y operador de división. |
| Operador o delimitador | Emite la clase correspondiente, con anticipación para operadores compuestos. |

`SymbolTable` asigna un índice estable a cada identificador mediante un vector de entradas y un mapa de nombres a índices. Conserva la primera línea y todas las apariciones. `SemanticAnalyzer` construye, a partir de las declaraciones del AST, la tabla de tipos y ámbitos.

## Análisis sintáctico y representación

`Parser` aplica descenso recursivo para reconocer funciones, `main`, declaraciones, sentencias y expresiones. Los métodos de expresiones implementan las prioridades de operadores. Al encontrar una discrepancia, registra línea, token, construcción esperada y mensaje. Los puntos de sincronización incluyen `;`, `}` y el comienzo reconocible de otra construcción. El parser puede construir un AST parcial ante errores.

`GramaticaLP::Documento` aplica por defecto las producciones del documento LL(1). `GramaticaLP::Extendida` conserva las construcciones de entregas anteriores. La consola activa el segundo perfil con `--extendido` y WinAPI con el menú **Gramatica**. El [informe final](docs/Informe_Final_Compiladores_LP.pdf) reproduce la gramática completa e incluye la correspondencia con los métodos de `Parser`.

`AST` representa cada producción relevante como un nodo y genera el árbol textual. `ASTGraph` dispone los hijos por profundidad, centra el padre sobre sus hijos y exporta SVG. `ASTGraphView` dibuja ese grafo en Windows y ofrece ajuste, desplazamiento, ampliación e inspección por nodo.

## Análisis semántico

`SemanticAnalyzer` registra las firmas antes de revisar los cuerpos. Una pila de ámbitos resuelve referencias desde el bloque más cercano. El contexto de cada función tiene un desplazamiento inicial de cero y registra primero sus parámetros. Los bloques anidados tienen nombres propios y comparten el contador de desplazamiento de la función. Los arreglos conservan su forma y el ancho calculado. Los archivos de [`src/semantica/`](src/semantica/) implementan las reglas S1–S10. Los [ejemplos de demostración](tests/semantica/README.md) muestran cómo reproducir cada diagnóstico de forma individual.

## Interpretación

`Interpreter` evalúa un AST que superó las tres fases. Usa valores etiquetados y entornos encadenados para ámbitos de variables. La salida de `println`, el retorno de LP, el tiempo y los errores durante la ejecución se registran juntos. Entre los errores comprobados están la división por cero y el acceso a índices fuera de rango. La entrada simulada de `scanf` conserva el tipo del destino.

## Reportes y verificación

`tokens.txt` y `tabla_simbolos.txt` documentan el escaneo. `tabla_semantica.txt` registra las declaraciones con sus atributos. `ast.txt` y `ast.svg` representan el árbol. `errores.txt` reúne diagnósticos léxicos, sintácticos y semánticos. `ejecucion.txt` contiene el reporte del intérprete o el motivo de omisión. Los archivos se escriben en `output/`.

Las suites `lexer`, `parser` y `semantic` están registradas en CTest. El [informe técnico final](docs/INFORME_FINAL.md) contiene la matriz de evidencia, los comandos de reproducción y los límites de esta versión.
