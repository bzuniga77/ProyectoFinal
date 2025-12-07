// Librerías necesarias para el juego
#include "raylib.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

// Estados del juego: determinan qué pantalla se muestra
typedef enum { MENU, CASA, BOSQUE, CASTILLO, COMBATE, GAMEOVER, VICTORIA } GameState;

// Estructura del jugador: contiene toda su información
typedef struct {
    const char* name;
    int hp, max_hp, atk, xp, level;
    int potions;
    int mp, max_mp;  // MP para el ataque especial
    Texture2D tex;
    Vector2 pos;
    const char* texturePath;
    float scale;
} Player;

// Estructura del enemigo: más simple que el jugador
typedef struct {
    const char* name;
    int hp, max_hp, atk;
    Texture2D tex;
    Vector2 pos;
    const char* texturePath;
    float scale;
    bool defeated;  // Marca si ya fue derrotado
} Enemy;

// Estructura para los fondos de pantalla
typedef struct {
    Texture2D background;
    const char* name;
    const char* backgroundPath;
    float scale;
    Rectangle sourceRect;
    Rectangle destRect;
} LocationBackground;

// Variables globales del juego
GameState state = MENU;
Player player;
Enemy enemy;
char message[128];
int messageTimer = 0;

// Constantes del juego
#define MP_COST_SPECIAL 20          // Costo del ataque especial
#define SPECIAL_MULTIPLIER 1.5f     // El especial hace x1.5 de daño

// Rutas de las imágenes
const char* PLAYER_TEXTURE_PATH = "assets/player.png";
const char* GOBLIN_TEXTURE_PATH = "assets/goblin.png";

// Rutas de los fondos
const char* CASA_BACKGROUND_PATH = "assets/casa.png";
const char* BOSQUE_BACKGROUND_PATH = "assets/bosque.png";
const char* CASTILLO_BACKGROUND_PATH = "assets/castillo.png";
const char* COMBATE_BACKGROUND_PATH = "assets/bosque_combate.png";

// Configuración de ventana
#define SCREEN_WIDTH 800
#define SCREEN_HEIGHT 480
#define SPRITE_SIZE 64

// Variables para los fondos
LocationBackground casaBg, bosqueBg, castilloBg, combateBg;

// Carga una textura de fondo, si falla crea un placeholder azul
Texture2D LoadAndScaleBackground(const char* path) {
    Texture2D texture = LoadTexture(path);
    if (texture.id == 0) {
        TraceLog(LOG_WARNING, "No se pudo cargar la textura: %s", path);
        Image placeholder = GenImageColor(SCREEN_WIDTH, SCREEN_HEIGHT, BLUE);
        texture = LoadTextureFromImage(placeholder);
        UnloadImage(placeholder);
    } else {
        if (texture.width != SCREEN_WIDTH || texture.height != SCREEN_HEIGHT) {
            TraceLog(LOG_INFO, "Escalando fondo: %s (%dx%d -> %dx%d)", 
                    path, texture.width, texture.height, SCREEN_WIDTH, SCREEN_HEIGHT);
        }
    }
    return texture;
}

// Dibuja un fondo escalado para que ocupe toda la pantalla
void DrawBackgroundScaled(LocationBackground bg) {
    DrawTexturePro(bg.background,
                  (Rectangle){0, 0, bg.background.width, bg.background.height},
                  (Rectangle){0, 0, SCREEN_WIDTH, SCREEN_HEIGHT},
                  (Vector2){0, 0}, 0.0f, WHITE);
}

// Carga una textura de sprite, si falla crea un cuadrado rojo
Texture2D LoadTextureSafe(const char* path) {
    Texture2D texture = LoadTexture(path);
    if (texture.id == 0) {
        TraceLog(LOG_WARNING, "No se pudo cargar la textura: %s", path);
        Image placeholder = GenImageColor(SPRITE_SIZE, SPRITE_SIZE, RED);
        texture = LoadTextureFromImage(placeholder);
        UnloadImage(placeholder);
    }
    return texture;
}

// Carga todos los fondos del juego
void LoadBackgrounds() {
    casaBg.background = LoadAndScaleBackground(CASA_BACKGROUND_PATH);
    casaBg.name = "CASA";
    casaBg.backgroundPath = CASA_BACKGROUND_PATH;
    
    bosqueBg.background = LoadAndScaleBackground(BOSQUE_BACKGROUND_PATH);
    bosqueBg.name = "BOSQUE";
    bosqueBg.backgroundPath = BOSQUE_BACKGROUND_PATH;
    
    castilloBg.background = LoadAndScaleBackground(CASTILLO_BACKGROUND_PATH);
    castilloBg.name = "CASTILLO";
    castilloBg.backgroundPath = CASTILLO_BACKGROUND_PATH;
    
    combateBg.background = LoadAndScaleBackground(COMBATE_BACKGROUND_PATH);
    combateBg.name = "COMBATE";
    combateBg.backgroundPath = COMBATE_BACKGROUND_PATH;
}

// Calcula la escala necesaria para que un sprite sea del tamaño deseado
float CalculateScale(Texture2D texture, int targetSize) {
    int size = (texture.width > texture.height) ? texture.width : texture.height;
    return (float)targetSize / size;
}

// Dibuja una textura centrada en una posición
void DrawTextureCentered(Texture2D texture, Vector2 position, float scale) {
    Rectangle dest = { position.x, position.y, texture.width * scale, texture.height * scale };
    DrawTexturePro(texture, 
                  (Rectangle){0, 0, texture.width, texture.height},
                  dest,
                  (Vector2){dest.width / 2, dest.height / 2},
                  0.0f, WHITE);
}

// Inicializa el Goblin con sus valores
void InitGoblin() {
    enemy.name = "Goblin";
    enemy.max_hp = enemy.hp = 20;
    enemy.atk = 4;
    enemy.defeated = false;
    enemy.texturePath = GOBLIN_TEXTURE_PATH;
    enemy.tex = LoadTextureSafe(GOBLIN_TEXTURE_PATH);
    enemy.scale = CalculateScale(enemy.tex, SPRITE_SIZE);
    enemy.pos = (Vector2){600, 240};
}

int main() {
    // Inicialización de la ventana
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "RPG Aventura Medieval");
    SetTargetFPS(60);

    LoadBackgrounds();

    // Inicialización del jugador con sus stats iniciales
    player.name = "Hero";
    player.max_hp = player.hp = 30;
    player.max_mp = player.mp = 50;
    player.atk = 6;
    player.xp = 0;
    player.level = 1;
    player.potions = 3;
    player.pos = (Vector2){400, 300};
    player.texturePath = PLAYER_TEXTURE_PATH;
    player.tex = LoadTextureSafe(player.texturePath);
    player.scale = CalculateScale(player.tex, SPRITE_SIZE);

    // Inicializar el Goblin
    InitGoblin();

    // Bucle principal del juego
    while(!WindowShouldClose()) {
        Vector2 mouse = GetMousePosition();

        BeginDrawing();
        ClearBackground(BLACK);

        // Switch para manejar cada estado del juego
        switch(state) {
            // MENÚ PRINCIPAL
            case MENU: {
                DrawBackgroundScaled(casaBg);
                DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, (Color){0, 0, 0, 128});
                
                DrawText("AVENTURA MEDIEVAL", 250, 100, 28, GOLD);
                DrawText("Viaja de la Casa al Castillo", 280, 150, 20, WHITE);
                DrawText("¡Enfrenta al Goblin en el Bosque!", 260, 180, 18, RED);
                DrawText("¡NUEVO! Ataque Especial disponible", 260, 210, 16, SKYBLUE);
                
                // Botón para comenzar
                Rectangle btnStart = {300,270,200,50};
                DrawRectangleRec(btnStart, (Color){180, 160, 140, 255});
                DrawRectangleLinesEx(btnStart, 2, (Color){120, 80, 50, 255});
                DrawText("Comenzar Aventura", 310, 285, 20, BLACK);

                // Detectar clic en botón
                if(IsMouseButtonPressed(MOUSE_LEFT_BUTTON)){
                    if(CheckCollisionPointRec(mouse,btnStart)) {
                        state = CASA;
                        // Resetear valores del jugador
                        player.hp = player.max_hp;
                        player.mp = player.max_mp;
                        player.potions = 3;
                        enemy.defeated = false;
                    }
                }
            } break;

            // CASA (zona segura)
            case CASA: {
                DrawBackgroundScaled(casaBg);
                DrawTextureCentered(player.tex, player.pos, player.scale);
                
                // Barra superior con estadísticas
                DrawRectangle(0, 0, SCREEN_WIDTH, 40, (Color){0, 0, 0, 128});
                DrawText(TextFormat("%s HP:%d/%d MP:%d/%d Pociones:%d", player.name, player.hp, player.max_hp, player.mp, player.max_mp, player.potions), 20, 15, 18, WHITE);
                DrawText("ESTAS EN TU CASA - Lugar Seguro", 300, 430, 20, GREEN);
                
                // Botón para ir al bosque
                Rectangle btnBosque = {325, 400, 150, 50};
                DrawRectangleRec(btnBosque, (Color){100, 150, 100, 200});
                DrawRectangleLinesEx(btnBosque, 2, (Color){50, 100, 50, 255});
                DrawText("Ir al Bosque", 335, 415, 18, WHITE);

                if(IsMouseButtonPressed(MOUSE_LEFT_BUTTON)){
                    if(CheckCollisionPointRec(mouse,btnBosque)) {
                        state = BOSQUE;
                        snprintf(message, sizeof(message), "Entras al bosque oscuro...");
                        messageTimer = 120;
                    }
                }

                // Sistema de mensajes temporales
                if(messageTimer>0){ 
                    DrawRectangle(200, 350, 400, 30, (Color){0, 0, 0, 200});
                    DrawText(message, 220, 360, 18, YELLOW); 
                    messageTimer--; 
                }
            } break;

            // BOSQUE (zona peligrosa)
            case BOSQUE: {
                DrawBackgroundScaled(bosqueBg);
                DrawTextureCentered(player.tex, (Vector2){400, 300}, player.scale);
                
                DrawRectangle(0, 0, SCREEN_WIDTH, 40, (Color){0, 0, 0, 128});
                DrawText(TextFormat("%s HP:%d/%d MP:%d/%d Pociones:%d", player.name, player.hp, player.max_hp, player.mp, player.max_mp, player.potions), 20, 15, 18, WHITE);
                DrawText("BOSQUE OSCURO - ¡Cuidado con el Goblin!", 250, 430, 18, YELLOW);
                
                // Tres botones de navegación
                Rectangle btnCasa = {50, 400, 150, 50};
                DrawRectangleRec(btnCasa, (Color){150, 100, 100, 200});
                DrawRectangleLinesEx(btnCasa, 2, (Color){100, 50, 50, 255});
                DrawText("Volver a Casa", 55, 415, 16, WHITE);

                Rectangle btnCastillo = {600, 400, 150, 50};
                DrawRectangleRec(btnCastillo, (Color){100, 100, 150, 200});
                DrawRectangleLinesEx(btnCastillo, 2, (Color){50, 50, 100, 255});
                DrawText("Ir al Castillo", 610, 415, 16, WHITE);

                Rectangle btnBuscarEnemigo = {325, 400, 150, 50};
                DrawRectangleRec(btnBuscarEnemigo, (Color){150, 50, 50, 200});
                DrawRectangleLinesEx(btnBuscarEnemigo, 2, (Color){100, 0, 0, 255});
                DrawText("Buscar Goblin", 335, 415, 16, WHITE);

                if(IsMouseButtonPressed(MOUSE_LEFT_BUTTON)){
                    if(CheckCollisionPointRec(mouse,btnCasa)) {
                        state = CASA;
                    }
                    // Solo permite ir al castillo si derrotaste al Goblin
                    else if(CheckCollisionPointRec(mouse,btnCastillo)) {
                        if (enemy.defeated) {
                            state = CASTILLO;
                            snprintf(message, sizeof(message), "¡Llegaste al castillo seguro!");
                            messageTimer = 120;
                        } else {
                            snprintf(message, sizeof(message), "¡No puedes pasar! Derrota al Goblin primero.");
                            messageTimer = 120;
                        }
                    }
                    // Iniciar combate con el Goblin
                    else if(CheckCollisionPointRec(mouse,btnBuscarEnemigo)) {
                        if (!enemy.defeated) {
                            state = COMBATE;
                            enemy.hp = enemy.max_hp;
                            snprintf(message, sizeof(message), "¡Te enfrentas al Goblin!");
                            messageTimer = 120;
                        } else {
                            snprintf(message, sizeof(message), "¡Ya derrotaste al Goblin!");
                            messageTimer = 120;
                        }
                    }
                }

                if(messageTimer>0){ 
                    DrawRectangle(200, 350, 400, 30, (Color){0, 0, 0, 200});
                    DrawText(message, 220, 360, 18, YELLOW); 
                    messageTimer--; 
                }
            } break;

            // CASTILLO (meta del juego)
            case CASTILLO: {
                DrawBackgroundScaled(castilloBg);
                DrawTextureCentered(player.tex, (Vector2){400, 300}, player.scale);
                
                DrawRectangle(0, 0, SCREEN_WIDTH, 40, (Color){0, 0, 0, 128});
                DrawText(TextFormat("%s HP:%d/%d MP:%d/%d Pociones:%d", player.name, player.hp, player.max_hp, player.mp, player.max_mp, player.potions), 20, 15, 18, WHITE);
                DrawText("¡CASTILLO REAL - Has completado tu mision!", 220, 430, 20, GOLD);
                
                Rectangle btnVictoria = {300, 350, 200, 60};
                DrawRectangleRec(btnVictoria, (Color){50, 150, 50, 200});
                DrawRectangleLinesEx(btnVictoria, 3, (Color){0, 255, 0, 255});
                DrawText("¡COMPLETAR MISIÓN!", 310, 370, 16, WHITE);

                if(IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && CheckCollisionPointRec(mouse,btnVictoria)){
                    state = VICTORIA;
                    snprintf(message, sizeof(message), "¡Felicidades! Completaste la aventura.");
                    messageTimer = 180;
                }

                if(messageTimer>0){ 
                    DrawRectangle(200, 250, 400, 30, (Color){0, 0, 0, 200});
                    DrawText(message, 220, 260, 18, YELLOW); 
                    messageTimer--; 
                }
            } break;

            // COMBATE (sistema de batalla)
            case COMBATE: {
                DrawBackgroundScaled(combateBg);
                DrawTextureCentered(player.tex, (Vector2){200, 240}, player.scale);
                DrawTextureCentered(enemy.tex, enemy.pos, enemy.scale);
                
                // UI superior con stats
                DrawRectangle(0, 0, SCREEN_WIDTH, 70, (Color){0, 0, 0, 128});
                DrawText(TextFormat("%s HP:%d/%d", player.name, player.hp, player.max_hp), 100, 10, 18, WHITE);
                DrawText(TextFormat("MP:%d/%d", player.mp, player.max_mp), 100, 35, 16, SKYBLUE);
                DrawText(TextFormat("%s HP:%d/%d", enemy.name, enemy.hp, enemy.max_hp), 520, 20, 18, WHITE);

                // Barras de vida visuales
                Rectangle playerHealthBar = {100, 55, 150, 12};
                Rectangle playerMPBar = {100, 68, 150, 8};
                Rectangle enemyHealthBar = {520, 55, 150, 12};
                
                // Barra HP del jugador
                DrawRectangleRec(playerHealthBar, (Color){50, 50, 50, 255});
                DrawRectangleRec((Rectangle){playerHealthBar.x, playerHealthBar.y, 
                                           playerHealthBar.width * ((float)player.hp / player.max_hp), 
                                           playerHealthBar.height}, RED);
                
                // Barra MP del jugador
                DrawRectangleRec(playerMPBar, (Color){30, 30, 50, 255});
                DrawRectangleRec((Rectangle){playerMPBar.x, playerMPBar.y, 
                                           playerMPBar.width * ((float)player.mp / player.max_mp), 
                                           playerMPBar.height}, SKYBLUE);
                
                // Barra HP del enemigo
                DrawRectangleRec(enemyHealthBar, (Color){50, 50, 50, 255});
                DrawRectangleRec((Rectangle){enemyHealthBar.x, enemyHealthBar.y, 
                                           enemyHealthBar.width * ((float)enemy.hp / enemy.max_hp), 
                                           enemyHealthBar.height}, GREEN);

                // Botones de combate
                Rectangle btnAttack = {50, 390, 120, 50};
                Rectangle btnSpecial = {190, 390, 120, 50};
                Rectangle btnHeal = {470, 390, 120, 50};
                Rectangle btnHuir = {610, 390, 120, 50};
                
                // Botón de ataque normal
                DrawRectangleRec(btnAttack, (Color){200, 80, 80, 200});
                DrawRectangleLinesEx(btnAttack, 2, (Color){150, 50, 50, 255});
                DrawText("ATACAR", 65, 405, 18, WHITE);
                DrawText(TextFormat("DMG:%d", player.atk), 70, 423, 14, LIGHTGRAY);
                
                // Botón de ataque especial (se desactiva si no hay MP suficiente)
                bool canUseSpecial = player.mp >= MP_COST_SPECIAL;
                Color specialColor = canUseSpecial ? (Color){255, 140, 0, 200} : (Color){100, 70, 35, 200};
                DrawRectangleRec(btnSpecial, specialColor);
                DrawRectangleLinesEx(btnSpecial, 2, canUseSpecial ? (Color){255, 100, 0, 255} : (Color){50, 35, 17, 255});
                DrawText("ESPECIAL", 195, 400, 16, WHITE);
                DrawText(TextFormat("MP:%d", MP_COST_SPECIAL), 212, 418, 14, SKYBLUE);
                int specialDmg = (int)(player.atk * SPECIAL_MULTIPLIER);
                DrawText(TextFormat("DMG:%d", specialDmg), 205, 430, 12, ORANGE);
                
                // Botón de curación
                DrawRectangleRec(btnHeal, (Color){80, 150, 80, 200});
                DrawRectangleLinesEx(btnHeal, 2, (Color){50, 120, 50, 255});
                DrawText("CURAR", 490, 405, 18, WHITE);
                DrawText(TextFormat("x%d", player.potions), 505, 423, 14, LIGHTGRAY);
                
                // Botón de huida
                DrawRectangleRec(btnHuir, (Color){80, 80, 150, 200});
                DrawRectangleLinesEx(btnHuir, 2, (Color){50, 50, 120, 255});
                DrawText("HUIR", 640, 415, 18, WHITE);

                // Lógica de combate
                if(IsMouseButtonPressed(MOUSE_LEFT_BUTTON)){
                    // Ataque Normal
                    if(CheckCollisionPointRec(mouse,btnAttack)){
                        enemy.hp -= player.atk;
                        snprintf(message,sizeof(message),"¡Atacas! -%d HP",player.atk);
                        messageTimer=60;

                        if(enemy.hp>0){
                            player.hp-=enemy.atk;
                            snprintf(message+strlen(message),sizeof(message)-strlen(message)," | %s ataca! -%d HP",enemy.name, enemy.atk);
                            messageTimer=60;
                        }
                    }
                    // Ataque Especial (consume 20 MP, hace x1.5 daño)
                    else if(CheckCollisionPointRec(mouse,btnSpecial)){
                        if(player.mp >= MP_COST_SPECIAL){
                            int specialDamage = (int)(player.atk * SPECIAL_MULTIPLIER);
                            enemy.hp -= specialDamage;
                            player.mp -= MP_COST_SPECIAL;
                            snprintf(message,sizeof(message),"¡ATAQUE ESPECIAL! -%d HP",specialDamage);
                            messageTimer=60;

                            if(enemy.hp>0){
                                player.hp-=enemy.atk;
                                snprintf(message+strlen(message),sizeof(message)-strlen(message)," | %s ataca! -%d HP",enemy.name, enemy.atk);
                                messageTimer=60;
                            }
                        } else {
                            snprintf(message,sizeof(message),"¡MP insuficiente! Necesitas %d MP",MP_COST_SPECIAL);
                            messageTimer=90;
                        }
                    }
                    // Curación (recupera 10 HP, consume una poción)
                    else if(CheckCollisionPointRec(mouse,btnHeal) && player.potions>0){
                        player.hp+=10;
                        if(player.hp>player.max_hp) player.hp=player.max_hp;
                        player.potions--;
                        snprintf(message,sizeof(message),"Usas pocion, HP +10");
                        messageTimer=60;
                        player.hp-=enemy.atk;
                        snprintf(message+strlen(message),sizeof(message)-strlen(message)," | %s ataca! -%d HP",enemy.name, enemy.atk);
                    }
                    // Huir del combate
                    else if(CheckCollisionPointRec(mouse,btnHuir)){
                        state = BOSQUE;
                        snprintf(message,sizeof(message),"Logras huir del combate");
                        messageTimer=120;
                    }
                }

                // Condiciones de victoria/derrota
                if(player.hp<=0){ 
                    state=GAMEOVER; 
                    snprintf(message,sizeof(message),"Has sido derrotado"); 
                    messageTimer=120; 
                }
                if(enemy.hp<=0){ 
                    state=BOSQUE; 
                    enemy.defeated = true;
                    player.mp = player.max_mp;  // Recuperar todo el MP tras victoria
                    snprintf(message,sizeof(message),"¡Derrotaste al %s! MP restaurado. Puedes ir al castillo.",enemy.name); 
                    messageTimer=150; 
                }

                if(messageTimer>0){ 
                    DrawRectangle(150, 310, 500, 50, (Color){0, 0, 0, 220});
                    DrawText(message, 160, 325, 16, YELLOW); 
                    messageTimer--; 
                }
            } break;

            // VICTORIA
            case VICTORIA: {
                DrawBackgroundScaled(castilloBg);
                DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, (Color){0, 0, 0, 128});
                
                DrawText("¡VICTORIA!", 300, 150, 40, GOLD);
                DrawText("Completaste tu aventura medieval", 250, 220, 24, WHITE);
                DrawText("Derrotaste al Goblin y llegaste al castillo", 230, 250, 20, GREEN);
                DrawText("Click para volver al menu", 300, 350, 20, LIGHTGRAY);
                
                if(messageTimer>0){ 
                    DrawRectangle(200, 280, 400, 40, (Color){0, 0, 0, 200});
                    DrawText(message, 220, 295, 20, YELLOW); 
                    messageTimer--; 
                }
                
                if(IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) state=MENU;
            } break;

            // GAME OVER
            case GAMEOVER: {
                DrawBackgroundScaled(bosqueBg);
                DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, (Color){0, 0, 0, 128});
                
                DrawText("GAME OVER", 300, 150, 40, RED);
                DrawText("El Goblin te ha derrotado", 290, 220, 24, WHITE);
                DrawText("Click para volver al menu", 300, 280, 20, LIGHTGRAY);
                if(IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) state=MENU;
            } break;
        }

        EndDrawing();
    }

    // Limpieza: liberar memoria de texturas antes de cerrar
    UnloadTexture(player.tex);
    UnloadTexture(enemy.tex);
    UnloadTexture(casaBg.background);
    UnloadTexture(bosqueBg.background);
    UnloadTexture(castilloBg.background);
    UnloadTexture(combateBg.background);
    CloseWindow();

    return 0;
}
