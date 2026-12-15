# Demostración de las reglas semánticas

Cada programa `S01` a `S10` supera el análisis léxico y sintáctico y produce el diagnóstico de la regla indicada. Ejecute un archivo por vez desde la raíz del repositorio. En Windows, use `.\build\compilador_lp.exe` en lugar de `./build/compilador_lp`.

```sh
./build/compilador_lp --no-run tests/semantica/S01_ambito_visible.lp
./build/compilador_lp --no-run tests/semantica/S08_indices.lp
./build/compilador_lp tests/semantica/valido_tipos_y_offsets.lp
```

Los diagnósticos aparecen en `output/errores.txt`. El caso válido imprime `1.5 1.5 false` y deja nombres, tipos, anchos y desplazamientos en `output/tabla_semantica.txt`.

| Regla | Implementación | Ejemplo | Qué comprueba |
| --- | --- | --- | --- |
| S1 | [C++](../../src/semantica/S01_ambito_visible.cpp) | [LP](S01_ambito_visible.lp) | Una variable declarada en un `if` queda fuera del ámbito al salir del bloque. |
| S2 | [C++](../../src/semantica/S02_declaraciones.cpp) | [LP](S02_declaraciones.lp) | Un ámbito admite una sola declaración por nombre. |
| S3 | [C++](../../src/semantica/S03_asignacion.cpp) | [LP](S03_asignacion.lp) | La asignación admite la promoción `int` a `float`. |
| S4 | [C++](../../src/semantica/S04_aritmetica.cpp) | [LP](S04_aritmetica.lp) | La aritmética requiere operandos numéricos. |
| S5 | [C++](../../src/semantica/S05_logica.cpp) | [LP](S05_logica.lp) | Los operadores lógicos requieren operandos booleanos. |
| S6 | [C++](../../src/semantica/S06_comparaciones.cpp) | [LP](S06_comparaciones.lp) | Las comparaciones requieren tipos compatibles. |
| S7 | [C++](../../src/semantica/S07_condiciones.cpp) | [LP](S07_condiciones.lp) | `if` y `while` requieren una condición booleana. |
| S8 | [C++](../../src/semantica/S08_indices.cpp) | [LP](S08_indices.lp) | Los índices deben ser enteros y corresponder a las dimensiones. |
| S9 | [C++](../../src/semantica/S09_llamadas.cpp) | [LP](S09_llamadas.lp) | La llamada debe proporcionar el número y tipo de argumentos declarados. |
| S10 | [C++](../../src/semantica/S10_retorno.cpp) | [LP](S10_retorno.lp) | El valor retornado debe ser compatible con el tipo de la función. |

La implementación correspondiente está en [`src/semantica/`](../../src/semantica/). `SemanticAnalyzer` llama cada regla al recorrer el AST y acumula sus diagnósticos en una sola pasada de validación de los cuerpos.
