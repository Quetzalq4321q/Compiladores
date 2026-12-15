# ==============================================================================
# Dockerfile para Compiladores LP
# Construcción multi-etapa optimizada en Linux (GCC 13 / C++20)
# ==============================================================================

# ------------------------------------------------------------------------------
# Etapa 1: Compilación y Verificación de Pruebas Unitarias
# ------------------------------------------------------------------------------
FROM gcc:13-bookworm AS builder

WORKDIR /build

# Instalar dependencias de compilación
RUN apt-get update && apt-get install -y --no-install-recommends \
    cmake \
    ninja-build \
    && rm -rf /var/lib/apt/lists/*

# Copiar código fuente y recursos del proyecto
COPY CMakeLists.txt ./
COPY src/ ./src/
COPY tests/ ./tests/
COPY input/ ./input/
COPY res/ ./res/

# Compilar los ejecutables de CLI y pruebas en modo Release
RUN cmake -B cmake-build -G Ninja -DCMAKE_BUILD_TYPE=Release && \
    cmake --build cmake-build --target compilador_lp test_lexer test_parser test_semantic

# Verificar las suites registradas y preparar las bibliotecas del compilador.
RUN ctest --test-dir cmake-build --output-on-failure && \
    mkdir -p /build/runtime-libs && \
    cp "$(g++ -print-file-name=libstdc++.so.6)" /build/runtime-libs/libstdc++.so.6 && \
    cp "$(g++ -print-file-name=libgcc_s.so.1)" /build/runtime-libs/libgcc_s.so.1

# ------------------------------------------------------------------------------
# Etapa 2: Imagen Final Ultraligera para Ejecución
# ------------------------------------------------------------------------------
FROM debian:bookworm-slim AS runtime

LABEL maintainer="Compiladores LP - Catedra Compiladores" \
      description="Compilador LP: analisis lexico, sintactico y semantico, AST e interprete" \
      version="2.4.0"

WORKDIR /app

# GCC 13 del builder aporta una libstdc++ más reciente que la de Debian Bookworm.
# Mantenerla junto al binario evita fallos GLIBCXX_3.4.31/3.4.32 al ejecutar.
COPY --from=builder /build/runtime-libs/ /usr/local/lib64/
ENV LD_LIBRARY_PATH=/usr/local/lib64

# Crear directorios de trabajo
RUN mkdir -p /app/input /app/output /app/res

# Copiar ejecutables y assets desde la etapa de construcción
COPY --from=builder /build/cmake-build/compilador_lp /app/compilador_lp
COPY --from=builder /build/cmake-build/test_lexer /app/test_lexer
COPY --from=builder /build/cmake-build/test_parser /app/test_parser
COPY --from=builder /build/cmake-build/test_semantic /app/test_semantic
COPY --from=builder /build/tests/semantica/ /app/tests/semantica/
COPY --from=builder /build/input/ /app/input/
COPY --from=builder /build/res/ /app/res/

# Otorgar permisos de ejecución
RUN chmod +x /app/compilador_lp /app/test_lexer /app/test_parser /app/test_semantic

# Definir volúmenes para entrada y salida con la máquina anfitriona
VOLUME ["/app/input", "/app/output"]

# Configuración de terminal con colores ANSI
ENV TERM=xterm-256color

# Punto de entrada predeterminado: consola de Compiladores LP
ENTRYPOINT ["/app/compilador_lp"]

# Parámetro por defecto: procesar input/ejemplo.lp
CMD ["input/ejemplo.lp"]
