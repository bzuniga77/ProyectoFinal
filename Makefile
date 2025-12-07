# Makefile para RPG Aventura Medieval
# Proyecto de programación con Raylib

# Nombre del ejecutable
TARGET = rpg_game

# Compilador
CC = gcc

# Flags de compilación
CFLAGS = -Wall -Wextra -std=c99 -O2

# Flags de enlazado para Raylib
# Detectar sistema operativo
ifeq ($(OS),Windows_NT)
    # Windows
    LDFLAGS = -lraylib -lopengl32 -lgdi32 -lwinmm
    LDFLAGS_STATIC = -static -lraylib -lopengl32 -lgdi32 -lwinmm
    RM = del /Q
    MKDIR = if not exist $(dir $@) mkdir $(dir $@)
    TARGET_EXT = .exe
else
    UNAME_S := $(shell uname -s)
    ifeq ($(UNAME_S),Linux)
        # Linux
        LDFLAGS = -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
        # En Linux, no usar -static para evitar problemas con OpenGL
        LDFLAGS_STATIC = -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
        RM = rm -f
        MKDIR = mkdir -p $(dir $@)
        TARGET_EXT =
    endif
endif

# Archivos fuente
SOURCES = b.c

# Archivos objeto
OBJECTS = $(SOURCES:.c=.o)

# Directorios
BUILD_DIR = build
ASSETS_DIR = assets

# Regla principal
all: $(TARGET)$(TARGET_EXT)

# Compilar el ejecutable
$(TARGET)$(TARGET_EXT): $(OBJECTS)
	@echo "Compilando $(TARGET)$(TARGET_EXT)..."
	$(CC) $(OBJECTS) -o $(TARGET)$(TARGET_EXT) $(LDFLAGS)
	@echo "Compilación exitosa!"

# Compilar archivos objeto
%.o: %.c
	@echo "Compilando $<..."
	$(CC) $(CFLAGS) -c $< -o $@

# Ejecutar el juego
run: $(TARGET)$(TARGET_EXT)
	@echo "Ejecutando el juego..."
	./$(TARGET)$(TARGET_EXT)

# Limpiar archivos compilados
clean:
	@echo "Limpiando archivos compilados..."
	$(RM) $(OBJECTS) $(TARGET)$(TARGET_EXT)
	@echo "Limpieza completa!"

# Limpiar y recompilar
rebuild: clean all

# Compilar en modo debug
debug: CFLAGS += -g -DDEBUG
debug: clean all

# Compilar con optimización máxima
release: CFLAGS += -O3
release: clean all

# Compilar versión portátil (estática)
portable: LDFLAGS = $(LDFLAGS_STATIC)
portable: CFLAGS += -O3
portable: clean
	@echo "Compilando versión portátil..."
	$(CC) $(CFLAGS) $(SOURCES) -o $(TARGET)_portable$(TARGET_EXT) $(LDFLAGS_STATIC)
	@echo "¡Versión portátil lista! Ejecutable: $(TARGET)_portable$(TARGET_EXT)"
	@echo "IMPORTANTE: Copia la carpeta 'assets/' junto al ejecutable"

# Compilación cruzada para Windows desde Linux
windows:
	@echo "Compilando para Windows desde Linux..."
	@which x86_64-w64-mingw32-gcc > /dev/null || (echo "ERROR: Instala mingw-w64 primero: sudo apt install mingw-w64" && exit 1)
	x86_64-w64-mingw32-gcc -Wall -Wextra -std=c99 -O3 $(SOURCES) -o $(TARGET)_windows.exe \
		-I/usr/x86_64-w64-mingw32/include \
		-L/usr/x86_64-w64-mingw32/lib \
		-lraylib -lopengl32 -lgdi32 -lwinmm -static
	@echo "¡Ejecutable para Windows creado: $(TARGET)_windows.exe!"
	@echo "Copia este archivo y la carpeta 'assets/' a Windows"

# Crear paquete distribuible
dist: portable
	@echo "Creando paquete distribuible..."
ifeq ($(OS),Windows_NT)
	@if not exist dist mkdir dist
	@copy $(TARGET)_portable$(TARGET_EXT) dist\
	@xcopy /E /I assets dist\assets
	@echo Juego listo en carpeta 'dist/' > dist\LEEME.txt
	@echo Ejecuta $(TARGET)_portable$(TARGET_EXT) para jugar >> dist\LEEME.txt
else
	@mkdir -p dist
	@cp $(TARGET)_portable$(TARGET_EXT) dist/
	@cp -r assets dist/
	@echo "Juego listo en carpeta 'dist/'" > dist/LEEME.txt
	@echo "Ejecuta ./$(TARGET)_portable para jugar" >> dist/LEEME.txt
endif
	@echo "¡Paquete distribuible creado en carpeta 'dist/'!"
	@echo "Puedes copiar esa carpeta a otra computadora"

# Crear paquete para Windows desde Linux
dist-windows: windows
	@echo "Creando paquete para Windows..."
	@mkdir -p dist_windows
	@cp $(TARGET)_windows.exe dist_windows/
	@cp -r assets dist_windows/
	@echo "RPG AVENTURA MEDIEVAL - Version para Windows" > dist_windows/LEEME.txt
	@echo "=============================================" >> dist_windows/LEEME.txt
	@echo "" >> dist_windows/LEEME.txt
	@echo "INSTRUCCIONES:" >> dist_windows/LEEME.txt
	@echo "1. Asegurate de tener la carpeta 'assets' en el mismo lugar" >> dist_windows/LEEME.txt
	@echo "2. Ejecuta: rpg_game_windows.exe" >> dist_windows/LEEME.txt
	@echo "" >> dist_windows/LEEME.txt
	@echo "Si no funciona, puede que necesites instalar:" >> dist_windows/LEEME.txt
	@echo "- Visual C++ Redistributable" >> dist_windows/LEEME.txt
	@echo "- Drivers de video actualizados" >> dist_windows/LEEME.txt
	@echo "" >> dist_windows/LEEME.txt
	@echo "Compilado desde Linux con MinGW" >> dist_windows/LEEME.txt
	@echo "¡Paquete para Windows creado en 'dist_windows/'!"
	@echo "Comprime esa carpeta en ZIP y llevala a Windows"

# Verificar que existen los assets necesarios
check-assets:
	@echo "Verificando assets..."
	@if [ ! -d "$(ASSETS_DIR)" ]; then \
		echo "ADVERTENCIA: No se encuentra el directorio 'assets/'"; \
		echo "Crea el directorio y agrega los siguientes archivos:"; \
		echo "  - player.png"; \
		echo "  - goblin.png"; \
		echo "  - casa.png"; \
		echo "  - bosque.png"; \
		echo "  - castillo.png"; \
		echo "  - bosque_combate.png"; \
	else \
		echo "Directorio de assets encontrado!"; \
	fi

# Declarar targets que no son archivos
.PHONY: all run clean rebuild debug release portable dist windows dist-windows check-assets

# Ayuda por defecto si no se especifica target
help: check-assets
