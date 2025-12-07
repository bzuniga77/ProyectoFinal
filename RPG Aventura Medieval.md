# 🎮 RPG Aventura Medieval

## 📋 Requisitos del Sistema

### Para Linux

```bash
# Actualizar repositorios
sudo apt update

# Instalar dependencias
sudo apt install build-essential git
sudo apt install libraylib-dev

# Verificar instalación
gcc --version
make --version
```

## 🚀 Instalación y Compilación

### 1. Clonar el repositorio

```bash
git clone https://github.com/TU_USUARIO/rpg-aventura-medieval.git
cd rpg-aventura-medieval
```

### 2. Compilar el proyecto

```bash
# Compilación normal
make
```

### 3. Ejecutar el juego

```bash
make run
```

## 🎮 Cómo Jugar

### Controles

- **Mouse:** Navegación y selección de acciones
- **Click Izquierdo:** Seleccionar botones

### Flujo del Juego

1. **Menú Principal:** Comenzar nueva aventura
2. **Casa:** Punto de partida seguro
3. **Bosque:** Buscar y combatir enemigos
4. **Combate:** 
   - Atacar (6 de daño)
   - Ataque Especial (9 de daño, cuesta 20 MP)
   - Curar (+10 HP, consume poción)
   - Huir (volver al bosque)
5. **Castillo:** Meta final del juego

### Estadísticas Iniciales

- **HP:** 30/30
- **MP:** 50/50
- **Ataque:** 6
- **Pociones:** 3

## 📁 Estructura del Proyecto

```
.
├── b.c                 # Código fuente principal
├── Makefile            # Automatización de compilación
├── assets/             # Recursos del juego
├── tests/              # Reportes de pruebas
└── screenshots/        # Capturas de pantalla
```


### Casos de Prueba Principales

- ✅ Navegación entre estados
- ✅ Sistema de combate
- ✅ Condiciones de victoria y derrota



## 🔧 Comandos del Makefile

```bash
make              # Compilar el proyecto
make run          # Compilar y ejecutar
make clean        # Limpiar archivos compilados



