/* * ===========================================================
 * ENGINE DOOM CONSOLE v0.02 - BY ULTREX2020
 * ===========================================================
 * * --- CONTROLES DEL JUEGO ---
 * [W / S] : Movimiento adelante / atrás.
 * [A / D] : Rotación de cámara.
 * [Q]     : Disparar (Muestra flash y crosshair).
 * [N]     : Siguiente nivel (Cicla entre los 3 mapas).
 * [ESC]   : Menú de Pausa.
 * [1]     : Volver al Menú Principal (desde Pausa).
 * [P]     : Salir del juego (desde Menú Principal).
 * * --- NOTAS TÉCNICAS Y POSIBLES BUGS ---
 * 1. ERROR DE COLISIÓN (Paredes atravesables): 
 * - Si el jugador atraviesa paredes, verifica que el mapa sea exactamente 32x32.
 * - Un solo caracter de más o de menos desajusta el índice del array.
 * * 2. JUGADOR TRABADO AL INICIAR:
 * - Si la pantalla aparece negra o no puedes moverte, es posible que el 
 * punto (2, 2) del mapa actual sea una pared (#). Cámbialo por un punto (.).
 * * 3. CARACTERES EXTRAÑOS EN CONSOLA:
 * - Este motor usa Unicode para el sombreado (█, ▓, ▒, ░). 
 * - Si no se ven bien, haz clic derecho en la barra del CMD -> Propiedades 
 * -> Fuente -> Selecciona "Consolas" o "Lucida Console".
 * * 4. VELOCIDAD INCONSISTENTE:
 * - Si el giro es muy lento, aumenta el multiplicador de fPlayerA. 
 * - El rendimiento depende de la tasa de refresco del buffer de Windows.
 * * ===========================================================
 */

#include <iostream>
#include <vector>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <Windows.h>
#include <locale.h>
#include <string> 

using namespace std;

// --- CONFIGURACIÓN DE TECLAS ---
#define TECLA_SALIR 'P'
#define TECLA_SIGUIENTE_NIVEL 'N'

// --- CONFIGURACIÓN DE PANTALLA ---
int nScreenWidth = 120;
int nScreenHeight = 40;
float fPlayerX = 2.0f;
float fPlayerY = 2.0f;
float fPlayerA = 0.0f;
float fFOV = 3.14159f / 4.0f;
float fDepth = 32.0f;
int nMapHeight = 32;
int nMapWidth = 32;

// --- ESTADO DEL JUEGO ---
bool bGamePaused = false;
bool bEscKeyHeld = false; 
bool bNKeyHeld = false; 
int nPlayerHP = 100;    
int nPlayerArmor = 50;  
int nNivelActual = 0;

// --- LÓGICA DEL ARMA ---
bool bIsFiring = false;       
bool bFireKeyHeld = false;    
float fGunTimer = 0.0f;       
float fFireDelay = 0.0f;      
float fFireRate = 0.200f;     

// --- COLORES ---
#define COL_ROJO_BRILLANTE (FOREGROUND_RED | FOREGROUND_INTENSITY)
#define COL_AZUL           (FOREGROUND_BLUE | FOREGROUND_INTENSITY)
#define COL_NARANJA        (FOREGROUND_RED | FOREGROUND_GREEN)
#define COL_AMARILLO       (FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY)
#define COL_BLANCO         (FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY)
#define COL_NORMAL         (FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE)
#define BG_BLANCO_INTENSO  (BACKGROUND_RED | BACKGROUND_GREEN | BACKGROUND_BLUE | BACKGROUND_INTENSITY)

// --- FUNCIONES DE UTILIDAD ---
void LimpiarConsolaCompleta(HANDLE hConsole) {
    COORD coordScreen = { 0, 0 };
    DWORD cCharsWritten;
    DWORD dwConSize = nScreenWidth * nScreenHeight;
    FillConsoleOutputCharacterW(hConsole, L' ', dwConSize, coordScreen, &cCharsWritten);
    FillConsoleOutputAttribute(hConsole, COL_NORMAL, dwConSize, coordScreen, &cCharsWritten);
}

void EscribirColor(HANDLE hConsole, int x, int y, const wstring& texto, WORD color) {
    SetConsoleCursorPosition(hConsole, { (SHORT)x, (SHORT)y });
    SetConsoleTextAttribute(hConsole, color);
    DWORD written;
    WriteConsoleW(hConsole, texto.c_str(), (DWORD)texto.length(), &written, NULL);
    SetConsoleTextAttribute(hConsole, COL_NORMAL);
}

void MostrarSplash(HANDLE hConsole) {
    LimpiarConsolaCompleta(hConsole);

    vector<wstring> skull = {
        L"                  uuuuuuuuuuuuuuuuuuuuuuuu                  ",
        L"              .u$$$$$$$$$$$$$$$$$$$$$$$$$$$$W.              ",
        L"            u$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$u           ",
        L"          .$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$i         ",
        L"         .$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$.       ",
        L"        i$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$i     ",
        L"        $$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$W    ",
        L"       #$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$#  ",
        L"       W$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$W ",
        L"       \"$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$ ",
        L"        $$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$ ",
        L"        #$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$ ",
        L"         $$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$# ",
        L"      $iW$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$!",
        L"       $$$$$$$#\"\"  `\"\"\"#$$$$$$$$$$$$$$$$$#\"\"\"\"\"\"#$$$$$$$$$$ ",
        L"      `$$$#\"              \"      !$$$$$`         `\"#$$$$$$$#",
        L"       ``              ! !iuW$$$$$                  #$$$$$# ",
        L"                        $   $$$$$$$                  $$$$$~ ",
        L"                       #   $$$$$$$.                 `$$$$   ",
        L"                         \"\"\"#$$$$i.               .$$$$#    ",
        L"                             $$$$$$$$$i          $$$$$      ",
        L"                            #$$$$$$$$$W.      .$$$$$$#      ",
        L"                             $$$$$$$$$$$iWiuuuW$$$$$$$$W    ",
        L"                            `$$$$$$$##$$$$$$$$$$$$$$$$      ",
        L"                             !$$$$$$ .$$$$$$$$$$$$$$$#      ",
        L"                              $$$$$$$$$Wi$$$$$$#\"#$$`       ",
        L"                              $$$$$$$$$$$#   ``             ",
        L"                           .i$$$$$$$$$#\"\"                   ",
        L"                         W$$$$$$$$$$$$$$$$$$               ",
    };

    int startRow = 3;

    for (int i = 0; i < (int)skull.size(); i++) {
        int lineLen = (int)skull[i].length();
        // Asegurarse de que nunca supere el ancho de pantalla
        if (lineLen > nScreenWidth) lineLen = nScreenWidth;
        int posX = (nScreenWidth - lineLen) / 2;
        if (posX < 0) posX = 0;
        EscribirColor(hConsole, posX, startRow + i, skull[i].substr(0, lineLen), COL_BLANCO);
        Sleep(18);
    }

    wstring msg = L"INITIALIZING ENGINE...";
    int msgX = (nScreenWidth - (int)msg.length()) / 2;
    EscribirColor(hConsole, msgX, startRow + (int)skull.size() + 2, msg, COL_ROJO_BRILLANTE);
    Sleep(2000);
}

void MostrarMenu(HANDLE hConsole, wchar_t* screen, DWORD& dwBytesWritten) {
    bool bEsperando = true;
    int nFrame = 0;
    vector<wstring> logo = {
        L"██████╗  ██████╗  ██████╗ █████╗   ████╗",
        L"██╔══██╗██╔═══██╗██╔═══██╗█████╗ █████║",
        L"██║  ██║██║   ██║██║   ██║██╔█████╔███║",
        L"██║  ██║██║   ██║██║   ██║██║╚███╔╝███║",
        L"██████╔╝╚██████╔╝╚██████╔╝██║ ╚═╝ █████║",
        L"╚═════╝  ╚═════╝  ╚═════╝ ╚═╝     ╚═══╝"
    };
    WORD fuegoPaleta[] = { COL_BLANCO, COL_AMARILLO, COL_NARANJA, COL_ROJO_BRILLANTE, COL_ROJO_BRILLANTE, COL_NARANJA, COL_AMARILLO, COL_BLANCO };

    while (bEsperando) {
        for (int i = 0; i < nScreenWidth * nScreenHeight; i++) screen[i] = L' ';

        wstring txtSalir = L"[" + wstring(1, TECLA_SALIR) + L"] EXIT GAME";
        for (int i = 0; i < (int)txtSalir.length(); i++) screen[1 * nScreenWidth + 1 + i] = txtSalir[i];

        wstring autor = L"ultrex2020 - Engine v0.02";
        int posAutor = nScreenWidth / 2 - (int)autor.length() / 2;
        for (int i = 0; i < (int)autor.length(); i++) screen[20 * nScreenWidth + posAutor + i] = autor[i];
        
        nFrame++;
        if (nFrame % 60 < 30) {
            wstring jugar = L"PRESS [ ENTER ] TO START";
            int posJugar = nScreenWidth / 2 - (int)jugar.length() / 2;
            for (int i = 0; i < (int)jugar.length(); i++) screen[27 * nScreenWidth + posJugar + i] = jugar[i];
        }

        WriteConsoleOutputCharacterW(hConsole, screen, nScreenWidth * nScreenHeight, { 0, 0 }, &dwBytesWritten);
        int logoX = (nScreenWidth - 39) / 2;
        int offset = (nFrame / 5) % 8;
        for (int i = 0; i < (int)logo.size(); i++) EscribirColor(hConsole, logoX, 10 + i, logo[i], fuegoPaleta[(i + offset) % 8]);
        
        if (GetAsyncKeyState(VK_RETURN) & 0x8000) bEsperando = false;
        if (GetAsyncKeyState(TECLA_SALIR) & 0x8000) exit(0); 
        
        Sleep(16);
    }
}

int main() {
    setlocale(LC_ALL, "");
    SetConsoleTitleW(L"Doom - Ultrex2020");
    HANDLE hConsole = CreateConsoleScreenBuffer(GENERIC_READ | GENERIC_WRITE, 0, NULL, CONSOLE_TEXTMODE_BUFFER, NULL);
    
    CONSOLE_CURSOR_INFO cursorInfo;
    GetConsoleCursorInfo(hConsole, &cursorInfo);
    cursorInfo.bVisible = false; 
    SetConsoleCursorInfo(hConsole, &cursorInfo);
    SetConsoleActiveScreenBuffer(hConsole);

    // --- LLAMADA AL SPLASH SCREEN ---
    MostrarSplash(hConsole);

    DWORD dwBytesWritten = 0;
    wchar_t* screen = new wchar_t[nScreenWidth * nScreenHeight];
    CHAR_INFO* ciScreen = new CHAR_INFO[nScreenWidth * nScreenHeight];

    // --- DEFINICIÓN DE NIVELES ---
    vector<wstring> niveles;
    niveles.push_back(
    L"################################"
    L"#..............................#"
    L"#..####..................####..#"
    L"#..#........................#..#"
    L"#......####..........####......#"
    L"#......#................#......#"
    L"#..........#........#..........#"
    L"#..........#........#..........#"
    L"####.......#........#.......####"
    L"#..........#........#..........#"
    L"#....#######........#######....#"
    L"#..............................#"
    L"#..........###....###..........#"
    L"#..........#........#..........#"
    L"#..........#........#..........#"
    L"#..........#........#..........#"
    L"#..........#........#..........#"
    L"#..........#........#..........#"
    L"#..........###....###..........#"
    L"#..............................#"
    L"#....#######........#######....#"
    L"#..........#........#..........#"
    L"####.......#........#.......####"
    L"#..........#........#..........#"
    L"#..........#........#..........#"
    L"#......#................#......#"
    L"#......####..........####......#"
    L"#..#........................#..#"
    L"#..####..................####..#"
    L"#..............................#"
    L"#..............................#"
    L"################################"
);
    niveles.push_back(
    L"################################"
    L"#................#.............#"
    L"#..#######.......#......#####..#"
    L"#..#.....#.......#......#...#..#"
    L"#..#..#..#.......#......#...#..#"
    L"#..#..####.......#......#...#..#"
    L"#..#.............#......#...#..#"
    L"#..#######.......########...#..#"
    L"#...........................#..#"
    L"#######......#########......#..#"
    L"#............#.......#......#..#"
    L"#............#...#...#......#..#"
    L"#....#########...#...########..#"
    L"#....#...........#.............#"
    L"#....#...........#.............#"
    L"#....#....########....#########"
    L"#....#....#...........#........#"
    L"#....#....#...........#........#"
    L"######....#....########....#...#"
    L"#.........#....#...........#...#"
    L"#.........#....#...........#...#"
    L"#....######....#....########...#"
    L"#....#.........#...........#...#"
    L"#....#..########...........#...#"
    L"#....#..#..................#...#"
    L"#....#..#......########....#...#"
    L"#....#..#......#......#....#...#"
    L"#.......#......#......#........#"
    L"#.......#......#......#........#"
    L"#.......#......########........#"
    L"#..............................#"
    L"################################"
);
    niveles.push_back(
    L"################################"
    L"#......................#.......#"
    L"#..###.................#..###..#"
    L"#..###.................#..###..#"
    L"#..............##......#.......#"
    L"#########....######....#########"
    L"#..............................#"
    L"#..............................#"
    L"#..............##..............#"
    L"#....###.......##.......###....#"
    L"#....###................###....#"
    L"#............######............#"
    L"#............#....#............#"
    L"#....##......#....#......##....#"
    L"#....##......#....#......##....#"
    L"#............######............#"
    L"#............######............#"
    L"#....##......#....#......##....#"
    L"#....##......#....#......##....#"
    L"#............#....#............#"
    L"#............######............#"
    L"#....###................###....#"
    L"#....###.......##.......###....#"
    L"#..............##..............#"
    L"#..............................#"
    L"#..............................#"
    L"#########....######....#########"
    L"#.......#......##......#.......#"
    L"#..###..#..............#..###..#"
    L"#..###..#..............#..###..#"
    L"#.......#..............#.......#"
    L"################################"
);

    while (1) {
        LimpiarConsolaCompleta(hConsole);
        MostrarMenu(hConsole, screen, dwBytesWritten);
        
        fPlayerX = 2.0f; fPlayerY = 2.0f; fPlayerA = 0.0f;
        bGamePaused = false;
        auto tp1 = chrono::system_clock::now();
        bool bRegresarAlMenu = false;

        while (!bRegresarAlMenu) {
            auto tp2 = chrono::system_clock::now();
            chrono::duration<float> elapsedTime = tp2 - tp1;
            tp1 = tp2;
            float fElapsedTime = elapsedTime.count();

            // Lógica de entrada
            if (GetAsyncKeyState(VK_ESCAPE) & 0x8000) {
                if (!bEscKeyHeld) { bGamePaused = !bGamePaused; bEscKeyHeld = true; }
            } else { bEscKeyHeld = false; }

            if (!bGamePaused) {
                if (GetAsyncKeyState(TECLA_SIGUIENTE_NIVEL) & 0x8000) {
                    if (!bNKeyHeld) {
                        nNivelActual = (nNivelActual + 1) % niveles.size();
                        fPlayerX = 2.0f; fPlayerY = 2.0f; fPlayerA = 0.0f;
                        bNKeyHeld = true;
                    }
                } else { bNKeyHeld = false; }

                if (GetAsyncKeyState((unsigned short)'A') & 0x8000) fPlayerA -= 2.0f * fElapsedTime;
                if (GetAsyncKeyState((unsigned short)'D') & 0x8000) fPlayerA += 2.0f * fElapsedTime;
                if (GetAsyncKeyState((unsigned short)'W') & 0x8000) {
                    fPlayerX += sinf(fPlayerA) * 5.0f * fElapsedTime; fPlayerY += cosf(fPlayerA) * 5.0f * fElapsedTime;
                    if (niveles[nNivelActual][(int)fPlayerY * nMapWidth + (int)fPlayerX] == '#') { 
                        fPlayerX -= sinf(fPlayerA) * 5.0f * fElapsedTime; fPlayerY -= cosf(fPlayerA) * 5.0f * fElapsedTime; 
                    }
                }
                if (GetAsyncKeyState((unsigned short)'S') & 0x8000) {
                    fPlayerX -= sinf(fPlayerA) * 5.0f * fElapsedTime; fPlayerY -= cosf(fPlayerA) * 5.0f * fElapsedTime;
                    if (niveles[nNivelActual][(int)fPlayerY * nMapWidth + (int)fPlayerX] == '#') { 
                        fPlayerX += sinf(fPlayerA) * 5.0f * fElapsedTime; fPlayerY += cosf(fPlayerA) * 5.0f * fElapsedTime; 
                    }
                }

                if (fFireDelay > 0) fFireDelay -= fElapsedTime; 
                if (GetAsyncKeyState('Q') & 0x8000) {
                    if (!bFireKeyHeld && fFireDelay <= 0) {
                        bIsFiring = true; fGunTimer = 0.15f; fFireDelay = fFireRate; 
                    }
                    bFireKeyHeld = true; 
                } else { bFireKeyHeld = false; }

                if (bIsFiring) {
                    fGunTimer -= fElapsedTime;
                    if (fGunTimer <= 0) bIsFiring = false;
                }

                // Renderizado Raycasting
                for (int x = 0; x < nScreenWidth; x++) {
                    float fRayAngle = (fPlayerA - fFOV / 2.0f) + ((float)x / (float)nScreenWidth) * fFOV;
                    float fDistanceToWall = 0.0f; bool bHitWall = false;
                    float fEyeX = sinf(fRayAngle); float fEyeY = cosf(fRayAngle);
                    while (!bHitWall && fDistanceToWall < fDepth) {
                        fDistanceToWall += 0.1f;
                        int nTestX = (int)(fPlayerX + fEyeX * fDistanceToWall); int nTestY = (int)(fPlayerY + fEyeY * fDistanceToWall);
                        if (nTestX < 0 || nTestX >= nMapWidth || nTestY < 0 || nTestY >= nMapHeight) { bHitWall = true; fDistanceToWall = fDepth; }
                        else if (niveles[nNivelActual][nTestY * nMapWidth + nTestX] == '#') bHitWall = true;
                    }
                    int nCeiling = (int)((float)(nScreenHeight / 2.0) - nScreenHeight / fDistanceToWall);
                    int nFloor = nScreenHeight - nCeiling;
                    
                    wchar_t nShade = L' ';
                    if (fDistanceToWall <= fDepth / 4.0f) nShade = 0x2588;
                    else if (fDistanceToWall < fDepth / 3.0f) nShade = 0x2593;
                    else if (fDistanceToWall < fDepth / 2.0f) nShade = 0x2592;
                    else if (fDistanceToWall < fDepth) nShade = 0x2591;

                    for (int y = 0; y < nScreenHeight; y++) {
                        if (y == 0) continue; 
                        if (y <= nCeiling) screen[y * nScreenWidth + x] = L' ';
                        else if (y > nCeiling && y <= nFloor) screen[y * nScreenWidth + x] = nShade;
                        else screen[y * nScreenWidth + x] = (y > nScreenHeight - (nScreenHeight / 4)) ? L'#' : (y > nScreenHeight - (nScreenHeight / 2) ? L'x' : L'.');
                    }
                }
                // Dibujar Mini-mapa
                for (int nx = 0; nx < nMapWidth; nx++)
                    for (int ny = 0; ny < nMapHeight; ny++)
                        screen[(ny + 1) * nScreenWidth + (nx + 1)] = niveles[nNivelActual][ny * nMapWidth + nx];
                screen[((int)fPlayerY + 1) * nScreenWidth + ((int)fPlayerX + 1)] = L'P';
            }
            else {
                if (GetAsyncKeyState('1') & 0x8000) bRegresarAlMenu = true;
            }

            // Procesar HUD y Efectos en el buffer final
            wstring hudFull = L" HP: " + to_wstring(nPlayerHP) + L" | MAP: " + to_wstring(nNivelActual + 1) + L" | [N] NEXT | [Q] FIRE | [ESC] PAUSA ";
            
            for (int i = 0; i < nScreenWidth * nScreenHeight; i++) {
                int col = i % nScreenWidth; int row = i / nScreenWidth;
                wchar_t c = screen[i];

                if (row == 0) { 
                    ciScreen[i].Char.UnicodeChar = (col < (int)hudFull.length()) ? hudFull[col] : L' ';
                    if (bIsFiring) ciScreen[i].Attributes = COL_AMARILLO;
                    else {
                        if (col < 9) ciScreen[i].Attributes = COL_ROJO_BRILLANTE;
                        else if (col < 20) ciScreen[i].Attributes = COL_AZUL;
                        else ciScreen[i].Attributes = COL_NORMAL;
                    }
                } else {
                    ciScreen[i].Char.UnicodeChar = c;
                    ciScreen[i].Attributes = COL_NORMAL;
                }

                if (!bGamePaused) {
                    if (bIsFiring && row == nScreenHeight / 2 && col == nScreenWidth / 2) {
                        ciScreen[i].Char.UnicodeChar = L'+'; ciScreen[i].Attributes = COL_AMARILLO;
                    }
                    // Dibujar Arma Simple
                    if (row >= 30 && row <= 38 && col >= 50 && col <= 70) {
                        if (row == 30 && col >= 58 && col <= 62) { ciScreen[i].Char.UnicodeChar = L'█'; }
                        if (row > 30 && col >= 55 && col <= 65) { ciScreen[i].Char.UnicodeChar = L'█'; }
                        if (bIsFiring && row >= 27 && row <= 31 && col >= 56 && col <= 64) {
                            ciScreen[i].Char.UnicodeChar = (rand() % 2 == 0) ? L'░' : L'█';
                            ciScreen[i].Attributes = (rand() % 2 == 0) ? COL_AMARILLO : COL_NARANJA;
                        }
                    }
                }

                if (bGamePaused) {
                    if (row >= 16 && row <= 21 && col >= 45 && col <= 75) {
                        ciScreen[i].Char.UnicodeChar = L' '; ciScreen[i].Attributes = 0; 
                        if (row == 17 && col >= 54 && col <= 66) {
                            wstring p = L"--- PAUSA ---"; ciScreen[i].Char.UnicodeChar = p[col - 54]; ciScreen[i].Attributes = COL_BLANCO;
                        }
                        if (row == 19 && col >= 51 && col <= 69) {
                            wstring b = L"[1] RETURN TO MENU"; ciScreen[i].Char.UnicodeChar = b[col - 51]; ciScreen[i].Attributes = COL_AMARILLO;
                        }
                    } 
                    else if (row >= 12 && row <= 25 && col >= 40 && col <= 80) {
                        if (row == 12 && col == 40) ciScreen[i].Char.UnicodeChar = L'╔';
                        else if (row == 12 && col == 80) ciScreen[i].Char.UnicodeChar = L'╗';
                        else if (row == 25 && col == 40) ciScreen[i].Char.UnicodeChar = L'╚';
                        else if (row == 25 && col == 80) ciScreen[i].Char.UnicodeChar = L'╝';
                        else if (row == 12 || row == 25) ciScreen[i].Char.UnicodeChar = L'═';
                        else if (col == 40 || col == 80) ciScreen[i].Char.UnicodeChar = L'║';
                        else { ciScreen[i].Char.UnicodeChar = L' '; ciScreen[i].Attributes = BG_BLANCO_INTENSO; continue; }
                        ciScreen[i].Attributes = COL_BLANCO;
                    }
                }
            }

            COORD bufSize = { (SHORT)nScreenWidth, (SHORT)nScreenHeight };
            SMALL_RECT region = { 0, 0, (SHORT)(nScreenWidth - 1), (SHORT)(nScreenHeight - 1) };
            WriteConsoleOutputW(hConsole, ciScreen, bufSize, { 0,0 }, &region);
        }
    }
    return 0;
}

/*
 * ==============================================================================
 * [The Skull - ultrex2020]
 * ==============================================================================
 * 
 *                        uuuuuuuuuuuuuuuuuuuuu.
 *                    .u$$$$$$$$$$$$$$$$$$$$$$$$$$W.
 *                  u$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$Wu.
 *                $$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$i
 *               $$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$
 *          `    $$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$
 *            .i$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$i
 *            $$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$W
 *           .$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$W
 *          .$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$i
 *          #$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$.
 *          W$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$
 * $u       #$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$~
 * $#      `"$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$
 * $i        $$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$
 * $$        #$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$
 * $$         $$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$
 * #$.        $$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$#
 *  $$      $iW$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$!
 *  $$i      $$$$$$$#"" `"""#$$$$$$$$$$$$$$$$$#""""""#$$$$$$$$$$$$$$$W
 *  #$$W    `$$$#"            "       !$$$$$`           `"#$$$$$$$$$$#
 *   $$$     ``                 ! !iuW$$$$$                 #$$$$$$$#
 *   #$$    $u                  $   $$$$$$$                  $$$$$$$~
 *    "#    #$$i.               #   $$$$$$$.                 `$$$$$$
 *           $$$$$i.                """#$$$$i.               .$$$$#
 *           $$$$$$$$!         .   `    $$$$$$$$$i           $$$$$
 *           `$$$$$  $iWW   .uW`        #$$$$$$$$$W.       .$$$$$$#
 *             "#$$$$$$$$$$$$#`          $$$$$$$$$$$iWiuuuW$$$$$$$$W
 *                !#""    ""             `$$$$$$$##$$$$$$$$$$$$$$$$
 *           i$$$$    .                   !$$$$$$ .$$$$$$$$$$$$$$$#
 *          $$$$$$$$$$`                    $$$$$$$$$Wi$$$$$$#"#$$`
 *          #$$$$$$$$$W.                   $$$$$$$$$$$#   ``
 *           `$$$$##$$$$!       i$u.  $. .i$$$$$$$$$#""
 *              "     `#W       $$$$$$$$$$$$$$$$$$$`      u$#
 *                             W$$$$$$$$$$$$$$$$$$      $$$$W
 *                             $$`!$$$##$$$$``$$$$      $$$$!
 *                            i$" $$$$  $$#"`  """     W$$$$
 *                                                    W$$$$!
 *                       uW$$  uu  uu.  $$$  $$$Wu#   $$$$$$
 *                      ~$$$$iu$$iu$$$uW$$! $$$$$$i .W$$$$$$
 *              ..  !   "#$$$$$$$$$$##$$$$$$$$$$$$$$$$$$$$#"
 *              $$W  $     "#$$$$$$$iW$$$$$$$$$$$$$$$$$$$$$W
 *              $#`   `       ""#$$$$$$$$$$$$$$$$$$$$$$$$$$$
 *                               !$$$$$$$$$$$$$$$$$$$$$#`
 *                               $$$$$$$$$$$$$$$$$$$$$$!
 *                             $$$$$$$$$$$$$$$$$$$$$$$`
 *                              $$$$$$$$$$$$$$$$$$$$"
 */