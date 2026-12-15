# Manual de usuario de Compiladores LP

## Preparación

En Windows x64, extraiga todo el ZIP portátil en una carpeta con permisos de escritura. Abra `abrir_gui.bat` para usar la interfaz o `ejecutar_cli.bat` para usar la consola. Los archivos `.lp` de `tests/` contienen ejemplos para la demostración.

## Interfaz gráfica

La aplicación tiene seis pestañas: código fuente, consola de ejecución, secuencia de tokens, tabla de símbolos, AST gráfico y diagnóstico de errores.

1. Escriba el programa LP en **Entrada (Código Fuente)** o use **Abrir Archivo**. Se admiten archivos `.lp`, `.txt`, `.docx` y `.pdf`; la conversión de PDF requiere Microsoft Word en Windows.
2. Pulse **Analizar**. Si el programa es válido, se abrirá **AST Gráfico**. Si hay errores, se abrirá **Diagnóstico y Errores**.
3. En **AST Gráfico**, la raíz aparece arriba y sus hijos forman niveles debajo. Las tarjetas representan funciones, bloques, sentencias, expresiones y valores. La vista inicial muestra el árbol completo. Use `Ctrl` más rueda para ampliar alrededor del puntero; las barras permiten recorrer el árbol ampliado. Señale un nodo para leer su nombre y línea. Pulse **Ajustar AST** o haga doble clic en el grafo para volver a la vista completa.
4. Pulse **Ejecutar LP** para interpretar un programa aceptado y consultar su salida en **Consola de Ejecución**.

El menú **Gramatica** viene configurado en **Documento LP**. Seleccione **Extendida** para abrir los ejemplos históricos que usan `void main()` o expresiones dentro de `println`. Después de cambiar de perfil, vuelva a analizar la fuente.

Los botones **Ejemplo OK** y **Ejemplo Error** cargan programas de demostración. **Limpiar** vacía el editor y los paneles. La representación gráfica no requiere instalar Graphviz.

## Archivos de salida

La aplicación guarda reportes en `output/`. En el ZIP portátil esa carpeta está junto a los ejecutables; al compilar desde CLion se usa la carpeta `output/` del proyecto.

| Archivo | Contenido |
| --- | --- |
| `tokens.txt` | Secuencia y tabla de tokens. |
| `tabla_simbolos.txt` | Identificadores registrados por el analizador léxico. |
| `tabla_semantica.txt` | Declaraciones con su categoría, tipo, ancho, desplazamiento, contexto y línea. |
| `ast.svg` | Grafo vectorial del AST, abrible en un navegador o visor SVG. |
| `ast.txt` | Árbol en texto para consulta rápida. |
| `errores.txt` | Diagnósticos de las tres fases. Los semánticos incluyen el código de regla y la línea. |
| `ejecucion.txt` | Salida y estado del intérprete o motivo de omisión. |

## Consola

Desde una terminal situada en la carpeta del ZIP:

```text
compilador_lp.exe --no-run tests\gramatica_documento_integral.lp
compilador_lp.exe tests\gramatica_documento_integral.lp
compilador_lp.exe --extendido tests\entregable2_integral.lp
compilador_lp.exe --no-run tests\semantica\S03_asignacion.lp
```

`--no-run` ejecuta las tres fases de análisis y genera `ast.svg` sin interpretar el programa. Si no se indica un archivo, la consola usa `input/ejemplo.lp`. El código de salida es 0 para proceso correcto, 1 para error de entrada, 2 para error del programa y 3 si falla la escritura de reportes.

## Alcance de la lectura

`scanf` simula la lectura con el valor cero o vacío de la variable o elemento indicado. El análisis semántico exige índices enteros y el intérprete informa cuando un índice queda fuera del arreglo. La pestaña **Tabla de símbolos** muestra el registro léxico y la tabla semántica.
