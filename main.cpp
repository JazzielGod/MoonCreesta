//Trabajo de: Eduardo Marges Gonzalez de la llave
//Trabajo de: Jazziel Abdiel Briones Herrera
//Trabajo de: Manuel Alejandro Amaya Ortega
#include <iostream>
#include <stdio.h> // input y output
#include <windows.h> // para la estructura de datos "SetConsoleCursorPosition"
#include <mmsystem.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include <conio.h> // Leer caracteres directamente de la consola
#include <stdlib.h>//Para poder usar el rand
#include <time.h>
#include <list>
#include <cstdlib>// guardar cosas asi como un puntero
// La consola necesita al menos 120 columnas y 33 filas.
using namespace std;

#ifdef _MSC_VER
#pragma comment(lib, "winmm.lib")
#endif

class MusicaArcade {
    vector<char> wav;
    bool reproduciendo = false;

    void numero(std::uint32_t valor, int bytes) {
        for (int i = 0; i < bytes; ++i) {
            wav.push_back(static_cast<char>(valor & 0xff));
            valor >>= 8;
        }
    }

    static double frecuencia(int nota) {
        return nota == 0 ? 0.0 : 440.0 * std::pow(2.0, (nota - 69) / 12.0);
    }

    static bool reproducirArchivo() {
        wchar_t ejecutable[MAX_PATH];
        const DWORD longitud = GetModuleFileNameW(nullptr, ejecutable, MAX_PATH);
        if (longitud == 0 || longitud >= MAX_PATH) return false;

        std::wstring ruta(ejecutable, longitud);
        const auto separador = ruta.find_last_of(L"\\/");
        if (separador == std::wstring::npos) return false;
        ruta.resize(separador + 1);
        ruta += L"music.wav";

        // PlaySound puede aceptar una solicitud asincrona aunque el archivo no exista.
        const HANDLE archivo = CreateFileW(ruta.c_str(), GENERIC_READ, FILE_SHARE_READ,
                                           nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (archivo == INVALID_HANDLE_VALUE) return false;
        char cabecera[12];
        DWORD leidos = 0;
        const bool leido = ReadFile(archivo, cabecera, sizeof cabecera, &leidos, nullptr);
        CloseHandle(archivo);
        if (!leido || leidos != sizeof cabecera || std::memcmp(cabecera, "RIFF", 4) != 0 ||
            std::memcmp(cabecera + 8, "WAVE", 4) != 0) return false;

        return PlaySoundW(ruta.c_str(), nullptr,
                          SND_FILENAME | SND_ASYNC | SND_LOOP | SND_NODEFAULT) != FALSE;
    }

public:
    MusicaArcade(const MusicaArcade&) = delete;
    MusicaArcade& operator=(const MusicaArcade&) = delete;

    MusicaArcade() {
        reproduciendo = reproducirArchivo();
        if (reproduciendo) return;

        constexpr int tasa = 22050;
        constexpr int muestrasPorPaso = tasa * 60 / (132 * 2);
        constexpr double vuelta = 6.283185307179586;
        constexpr int melodia[] = {
            76, 0, 79, 81, 83, 81, 79, 74, 76, 0, 79, 83, 86, 83, 81, 79,
            77, 0, 81, 84, 88, 84, 81, 77, 74, 0, 78, 81, 86, 81, 78, 74,
            76, 79, 83, 88, 86, 83, 81, 79, 76, 0, 79, 83, 91, 88, 86, 83,
            84, 81, 77, 81, 88, 84, 81, 77, 86, 81, 78, 81, 83, 81, 78, 0
        };
        constexpr int bajo[] = {40, 43, 41, 38, 40, 43, 41, 38};
        constexpr int pasos = sizeof(melodia) / sizeof(melodia[0]);
        constexpr int bytesPCM = pasos * muestrasPorPaso * 2;

        wav.reserve(44 + bytesPCM);
        wav.insert(wav.end(), {'R', 'I', 'F', 'F'});
        numero(36 + bytesPCM, 4);
        wav.insert(wav.end(), {'W', 'A', 'V', 'E', 'f', 'm', 't', ' '});
        numero(16, 4);         // Tamano del bloque de formato.
        numero(1, 2);          // PCM.
        numero(1, 2);          // Mono.
        numero(tasa, 4);
        numero(tasa * 2, 4);
        numero(2, 2);          // Bytes por muestra.
        numero(16, 2);         // Bits por muestra.
        wav.insert(wav.end(), {'d', 'a', 't', 'a'});
        numero(bytesPCM, 4);

        for (int paso = 0; paso < pasos; ++paso) {
            const int raiz = bajo[paso / 8];
            const double nota = frecuencia(melodia[paso]);
            const double grave = frecuencia(raiz + (paso % 4 == 2 ? 7 : 0));
            const int arpegio[] = {12, 19, 24, 19};
            const double acorde = frecuencia(raiz + arpegio[paso % 4]);
            for (int i = 0; i < muestrasPorPaso; ++i) {
                const double t = static_cast<double>(i) / tasa;
                const double ataque = (std::min)(1.0, i / 100.0);
                const double salida = (std::min)(1.0, (muestrasPorPaso - 1 - i) / 800.0);
                const double pulso = nota == 0.0 ? 0.0 : (std::sin(vuelta * nota * t) >= 0 ? 1.0 : -1.0);
                const double mezcla = 2300 * pulso + 3400 * std::sin(vuelta * grave * t)
                                     + 1600 * std::sin(vuelta * acorde * t);
                const auto muestra = static_cast<std::int16_t>(mezcla * ataque * salida);
                numero(static_cast<std::uint16_t>(muestra), 2);
            }
        }

        reproduciendo = PlaySoundA(wav.data(), nullptr,
                                   SND_MEMORY | SND_ASYNC | SND_LOOP | SND_NODEFAULT);
    }

    ~MusicaArcade() {
        if (reproduciendo) PlaySoundA(nullptr, nullptr, 0);
    }
};

//Juego Moon Cresta
//tabla de codigos ascii (Para saber donde sacar los modelos)
void espacio (int x,int y) {
    HANDLE zona;
    zona = GetStdHandle(STD_OUTPUT_HANDLE);//Dar poscision a un caracter
    COORD mapa;//Funcion de Coordenadas
    mapa.X = x;
    mapa.Y = y;//negativo arriba y positivo abajo


    SetConsoleCursorPosition(zona, mapa); //estructura de datos y unificador (todo el sistema para generar nuestro mapa)
}
void punterocontrol() { //Eliminacion del puntero
    HANDLE zona;
    zona = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_CURSOR_INFO puntero;
    puntero.dwSize = 25;//TamaÃ±o de nuestro puntero (1 al 100)
    puntero.bVisible = FALSE; // Visibilidad del puntero

    SetConsoleCursorInfo(zona, &puntero);// se pon el & porque la funcion pide que pasemos por referencia para modificar los datos
}

//OMG es la portada de perder pero se uso el OMG por la sorpresa de colores

class omg{
    int x,y;
public://JAZZIELGOD
    void crear();
    void titulo2();
};
void omg::titulo2(){
    //L
    espacio(28,7);  printf("%c%c%c%c%c",176,176,176,176,176);
    espacio(29,8);  printf("%c%c",176,176);
    espacio(29,9);  printf("%c%c",176,176);
    espacio(29,10); printf("%c%c",176,176);
    espacio(29,11); printf("%c%c",176,176);
    espacio(29,12); printf("%c%c",176,176);
    espacio(29,13); printf("%c%c",176,176);
    espacio(28,14); printf("%c%c%c%c%c%c%c%c%c%c%c%c",176,176,176,176,176,176,176,176,176,176,176,176);
    system("color 01");
    Sleep(50);
    //O
    espacio(43,7); printf(" %c%c%c%c%c",176,176,176,176,176);
    espacio(43,8); printf("%c%c   %c%c",176,176,176,176,176);
    espacio(43,9); printf("%c%c   %c%c",176,176,176,176,176);
    espacio(43,10); printf("%c%c   %c%c",176,176,176,176,176);
    espacio(43,11); printf("%c%c   %c%c",176,176,176,176,176);
    espacio(43,12); printf("%c%c   %c%c",176,176,176,176,176);
    espacio(43,13); printf("%c%c   %c%c",176,176,176,176,176);
    espacio(43,14); printf(" %c%c%c%c%c",176,176,176,176,176);
    system("color 02");
    Sleep(50);
    //S
    espacio(55,7);  printf(" %c%c%c%c%c ",176,176,176,176,176);
    espacio(55,8);  printf("%c     %c",176,176);
    espacio(55,9);  printf("%c     %c",176,176);
    espacio(55,10); printf(" %c%c%c",176,176,176);
    espacio(55,11); printf("    %c%c ",176,176);
    espacio(55,12); printf("      %c ",176);
    espacio(55,13); printf("%c     %c ",176,176);
    espacio(55,14); printf(" %c%c%c%c%c ",176,176,176,176,176);
    system("color 04");
    Sleep(50);
    //E
    espacio(67,7);  printf ("%c%c%c%c%c%c%c",176,176,176,176,176,176,176);
    espacio(68,8);  printf ("%c    %c",176,176);
    espacio(68,9);  printf ("%c",176);
    espacio(67,10); printf  ("%c%c%c%c%c%c%c",176,176,176,176,176,176,176);
    espacio(68,11);  printf ("%c",176);
    espacio(68,12);  printf ("%c",176);
    espacio(68,13); printf  ("%c    %c",176,176);
    espacio(67,14); printf  ("%c%c%c%c%c%c%c",176,176,176,176,176,176,176);
    system("color 0E");
    Sleep(50);
    //R
    espacio(78,7); printf ("%c%c%c%c%c%c%c%c%c",176,176,176,176,176,176,176,176,176);
    espacio(79,8); printf ("  %c     %c",176,176);
    espacio(79,9); printf ("  %c     %c",176,176,176);
    espacio(79,10); printf (" %c%c%c%c%c%c%c",176,176,176,176,176,176,176);
    espacio(79,11); printf ("  %c    %c",176,176);
    espacio(79,12); printf ("  %c     %c",176,176);
    espacio(79,13); printf ("  %c      %c",176,176);
    espacio(78,14); printf ("  %c%c%c   %c%c%c%c%c",176,176,176,176,176,176,176,176,176);
    system("color 0");
    cout<<endl;
    Sleep(50);
    cout<<endl;
    cout<<endl;

}
void omg::crear(){

    //lineas horinzontales
    for (int i = 2; i < 118; i++){
        espacio(i,3); printf ("%c",177);
        espacio(i,32); printf ("%c",177);
    }
    //lineas verticales
    for(int i=4 ; i < 33 ; i++){
        espacio(2,i); printf("%c",176);
        espacio(117,i); printf("%c",176);
    }
    titulo2();
}

class portada{
public:
    void crear();
    void nave_port();
    void titulo();
};
void portada::titulo() {

    //M
    espacio(16,7); printf("%c        %c",30,30);
    espacio(16,8); printf("%c%c      %c%c",254,254,254,254);
    espacio(16,9); printf("%c%c%c%c  %c%c%c%c",254,254,254,254,254,254,254,254);
    espacio(16,10); printf("%c%c%c%c%c%c%c%c%c%c",254,254,254,254,254,254,254,254,254,254);
    espacio(16,11); printf("%c%c  %c%c  %c%c",254,254,254,254,254,254);
    espacio(16,12); printf("%c%c      %c%c",254,254,254,254);
    espacio(16,13); printf("%c%c      %c%c",254,254,254,254);
    espacio(16,14); printf("%c%c      %c%c",254,254,254,254);
    espacio(16,15); printf("%c        %c",31,31);
    //O
    espacio(28,9); printf(" %c%c%c%c",219,219,219,219);
    espacio(28,10); printf("%c%c  %c%c",219,219,219,219);
    espacio(28,12); printf("%c%c  %c%c",219,219,219,219);
    espacio(28,12); printf("%c%c  %c%c",219,219,219,219);
    espacio(28,13); printf(" %c%c%c%c",219,219,219,219);
    //O
    espacio(36,9); printf(" %c%c%c%c",219,219,219,219);
    espacio(36,10); printf("%c%c  %c%c",219,219,219,219);
    espacio(36,12); printf("%c%c  %c%c",219,219,219,219);
    espacio(36,12); printf("%c%c  %c%c",219,219,219,219);
    espacio(36,13); printf(" %c%c%c%c",219,219,219,219);
    //N
    //O
    espacio(44,8); printf("%c       %c",30,30);
    espacio(44,9); printf("%c%c     %c%c",254,254,254,254);
    espacio(44,10); printf("%c%c%c%c   %c%c",254,254,254,254,254,254);
    espacio(44,11); printf("%c%c  %c%c %c%c",254,254,254,254,254,254);
    espacio(44,12); printf("%c%c    %c%c%c",254,254,254,254,254);
    espacio(44,13); printf("%c%c     %c%c",254,254,254,254);
    espacio(44,14); printf("%c       %c",31,31);

    //C
    espacio(64,7); printf ("%c",30);
    espacio(62,8); printf ("%c",17);
    espacio(64,8); printf ("%c%c%c%c%c%c",254,254,254,254,254,254);
    espacio(64,9); printf ("%c%c",254,254);
    espacio(64,10); printf("%c%c",254,254);
    espacio(64,11); printf("%c%c",254,254);
    espacio(64,12); printf("%c%c",254,254);
    espacio(64,13); printf("%c%c",254,254);
    espacio(64,14); printf("%c%c%c%c%c%c",254,254,254,254,254,254);
    espacio(62,14); printf("%c",17);
    espacio(64,15); printf("%c",31);
    //R
    espacio(72,10);  printf ("%c%c%c%c",219,219,219,219);
    espacio(72,11);  printf ("%c   %c",219,219);
    espacio(72,12); printf ("%c%c%c%c",219,219,219,219);
    espacio(72,13); printf ("%c  %c",219,219);
    espacio(72,14); printf ("%c   %c",219,219);
    //E
    espacio(80,10);  printf ("%c%c%c%c",219,219,219,219);
    espacio(80,11);  printf ("%c",219);
    espacio(80,12); printf ("%c%c%c%c",219,219,219,219);
    espacio(80,13); printf ("%c",219);
    espacio(80,14); printf ("%c%c%c%c",219,219,219,219);
    //S
    espacio(88,10);  printf (" %c%c%c",219,219,219);
    espacio(88,11);  printf ("%c",219);
    espacio(88,12); printf ("%c%c%c%c",219,219,219,219);
    espacio(88,13); printf ("    %c",219);
    espacio(88,14); printf ("%c%c%c%c",219,219,219,219);
    //T
    espacio(96,10);  printf ("%c%c%c%c%c",219,219,219,219,219);
    espacio(96,11);  printf ("  %c",219);
    espacio(96,12); printf ("  %c",219);
    espacio(96,13); printf ("  %c",219);
    espacio(96,14); printf ("  %c",219);
    //R
    espacio(104,8);  printf (" %c%c",254,254);
    espacio(104,9);  printf ("%c  %c",254,254);
    espacio(104,10);  printf ("%c  %c",254,254);
    espacio(104,11);  printf ("%c  %c",254,254);
    espacio(104,12); printf ("%c%c%c%c",254,254,254,254);
    espacio(104,13); printf ("%c  %c",254,254);
    espacio(104,14); printf ("%c  %c",254,254);
    espacio(104,15); printf ("%c  %c",254,254);
    espacio(104,16); printf ("%c  %c",31,31);
    system("color 0C");



}
namespace {
constexpr int anchoNave = 9;
constexpr int altoNave = 4;
constexpr int centroNave = anchoNave / 2;
constexpr WORD blanco = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY;
constexpr WORD cian = FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY;
constexpr WORD azul = FOREGROUND_BLUE | FOREGROUND_INTENSITY;
constexpr WORD ambar = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY;

struct CeldaNave {
    unsigned char simbolo;
    WORD color;
};

constexpr CeldaNave vacio = {};
constexpr CeldaNave dibujoNave[altoNave][anchoNave] = {
    {vacio, vacio, vacio,       vacio,        {30, blanco},   vacio,        vacio,       vacio, vacio},
    {vacio, vacio, {220, azul}, {219, blanco}, {254, cian},    {219, blanco}, {220, azul}, vacio, vacio},
    {{220, cian}, {219, cian}, {219, azul}, {219, blanco}, {219, blanco}, {219, blanco}, {219, azul}, {219, cian}, {220, cian}},
    {vacio, vacio, {31, ambar}, vacio,        vacio,        vacio,        {31, ambar}, vacio, vacio},
};

void dibujarNave(int x, int y, bool borrar = false) {
    const HANDLE consola = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_SCREEN_BUFFER_INFO info = {};
    const bool tieneColor = !borrar && GetConsoleScreenBufferInfo(consola, &info);

    for (int fila = 0; fila < altoNave; ++fila) {
        for (int columna = 0; columna < anchoNave; ++columna) {
            const auto& celda = dibujoNave[fila][columna];
            if (celda.simbolo == 0) continue;
            if (tieneColor) {
                SetConsoleTextAttribute(consola, (info.wAttributes & 0xf0) | celda.color);
            }
            espacio(x + columna, y + fila);
            putchar(borrar ? ' ' : celda.simbolo);
        }
    }
    if (tieneColor) SetConsoleTextAttribute(consola, info.wAttributes);
}
}

void portada::nave_port(){
    dibujarNave(55, 19);
}
void portada::crear (){

    //lineas horinzontales
    for (int i = 2; i < 118; i++){
        espacio(i,3); printf ("%c",177);
        espacio(i,32); printf ("%c",177);
    }
    //lineas verticales
    for(int i=4 ; i < 33 ; i++){
        espacio(2,i); printf("%c",176);
        espacio(117,i); printf("%c",176);
    }
    titulo();
    nave_port();
}

class nave{
    int x,y;//atributos privados
    int vidas;
public://gracias a public podemos llamar afuera de la clase
    nave(int ax, int ay, int avidas); //Argumento
    int X() {return x;}
    int Y() {return y;}
    int fin(){return vidas;}
    void crear();
    void borrar();
    void movimiento(int tecla);
    void morir();
    void vida(){vidas--; }
    bool ocupa(int columna, int fila) const;
};
nave::nave(int ax, int ay, int avidas){//asignando atributos
    x= ax;
    y= ay;
    vidas = avidas;
}
void nave::crear(){
    dibujarNave(x, y);
}
void nave::borrar(){
    dibujarNave(x, y, true);
}
bool nave::ocupa(int columna, int fila) const {
    const int dx = columna - x;
    const int dy = fila - y;
    return dx >= 0 && dx < anchoNave && dy >= 0 && dy < altoNave &&
           dibujoNave[dy][dx].simbolo != 0;
}
void nave::movimiento(int tecla){
    int nuevoX = x;
    int nuevoY = y;
    if ((tecla == 'a' || tecla == 'A') && x > 3) --nuevoX;
    if ((tecla == 'd' || tecla == 'D') && x + anchoNave < 118) ++nuevoX;
    if ((tecla == 'p' || tecla == 'P') && y > 4) --nuevoY;
    if ((tecla == 'l' || tecla == 'L') && y + altoNave < 32) ++nuevoY;
    if (nuevoX == x && nuevoY == y) return;

    borrar();
    x = nuevoX;
    y = nuevoY;
    crear();
}
void nave::morir(){
    if(vidas==0){
        borrar();
        espacio(x + centroNave, y);     putchar('*');
        espacio(x + centroNave - 2, y + 1); printf("* * *");
        espacio(x + centroNave, y + 2); putchar('*');
        Sleep(200);
        espacio(x + centroNave, y);     putchar(' ');
        espacio(x + centroNave - 2, y + 1); printf("     ");
        espacio(x + centroNave, y + 2); putchar(' ');
    }
}

void bordes (){

    for (int i = 2; i < 118; i++){
        espacio(i,3); printf ("%c",178);
        espacio(i,32); printf ("%c",178);
    }

}

class enemigos {
    int x,y;
    int op;
public:
    enemigos(int ax, int ay);
    int X(){return x;}
    int Y(){return y;}
    void crear();
    void movimiento();
};
enemigos::enemigos(int ax, int ay) : x(ax), y(ay), op(0) {}
void enemigos::crear(){
    espacio(x,y); printf("%c",245);
}
void enemigos::movimiento(){
    espacio(x,y); printf("  ");

// casos para que los enemigos esquiven los disparos
    for(int i=0;i < 3;i++){
        op = rand()%4;
        if (op == 1){
            y++;

        }


    }

    if(y>30){
        x= rand()%112 + 5;
        y=5;
    }

    crear();
}
class disparo{

    int x,y;
public:
    disparo(int _x,int _y): x(_x), y(_y){}
    int X(){return x;}
    int Y(){return y;}
    void movimiento();
    bool limite();
};
void disparo::movimiento() {
    espacio(x,y); printf(" ");
    if(y>4) {y--;}
    espacio(x,y); printf("%c", 215);
}
bool disparo::limite(){
    if ( y== 4){
        return true;
    }
    return false;
}

namespace {
class Destellos {
    struct CeldaGuardada {
        SHORT x, y;
        CHAR_INFO original;
    };
    HANDLE consola = GetStdHandle(STD_OUTPUT_HANDLE);
    vector<CeldaGuardada> guardadas;

public:
    void dibujar(int x, int y, wchar_t simbolo, WORD color) {
        if (x < 3 || x > 116 || y < 5 || y > 31) return;
        const auto columna = static_cast<SHORT>(x);
        const auto fila = static_cast<SHORT>(y);
        SMALL_RECT area = {columna, fila, columna, fila};
        CHAR_INFO original = {};
        if (!ReadConsoleOutputW(consola, &original, {1, 1}, {0, 0}, &area)) return;

        CHAR_INFO brillo = original;
        brillo.Char.UnicodeChar = simbolo;
        brillo.Attributes = (original.Attributes & 0xf0) | color;
        if (WriteConsoleOutputW(consola, &brillo, {1, 1}, {0, 0}, &area)) {
            guardadas.push_back({columna, fila, original});
        }
    }

    void borrar() {
        for (auto celda = guardadas.rbegin(); celda != guardadas.rend(); ++celda) {
            SMALL_RECT area = {celda->x, celda->y, celda->x, celda->y};
            WriteConsoleOutputW(consola, &celda->original, {1, 1}, {0, 0}, &area);
        }
        guardadas.clear();
    }
};

struct AsteroideDesviado {
    int x, y, direccion;
    ULONGLONG inicio;

    bool dibujar(Destellos& destellos, ULONGLONG ahora) const {
        const int paso = static_cast<int>((ahora - inicio) / 50);
        const int columna = x + direccion * paso * 3;
        const int fila = y - paso;
        for (int rastro = 4; rastro >= 1; --rastro) {
            if (paso < rastro) continue;
            destellos.dibujar(columna - direccion * rastro * 3, fila + rastro,
                              rastro <= 2 ? L'*' : L'.', ambar);
        }
        destellos.dibujar(columna, fila, L'\u2321', paso < 2 ? blanco : ambar);
        return fila + 4 >= 5 && columna >= 3 - 12 && columna <= 116 + 12;
    }
};

struct OndaParry {
    int x, y, radio;

    bool alcanza(int columna, int fila) const {
        const int dx = columna - x;
        const int dy = (fila - y) * 2;
        return radio > 0 && dx * dx + dy * dy <= radio * radio;
    }

    void dibujar(Destellos& destellos) const {
        constexpr int puntos = 36;
        constexpr double vuelta = 6.283185307179586;
        for (int punto = 0; punto < puntos; ++punto) {
            const double angulo = vuelta * punto / puntos;
            const int columna = x + static_cast<int>(std::lround(radio * std::cos(angulo)));
            const int fila = y + static_cast<int>(std::lround(radio * std::sin(angulo) / 2));
            const bool chispa = punto % 3 == 0;
            destellos.dibujar(columna, fila, chispa ? L'*' : L'\u00b7', chispa ? blanco : cian);
        }
    }
};
}

bool jugar() {
    constexpr ULONGLONG ventanaParry = 550;
    constexpr ULONGLONG recargaParry = 800;
    ULONGLONG parryHasta = 0;
    ULONGLONG parryListoEn = 0;
    ULONGLONG desvioHasta = 0;
    int puntaje = 0;
    nave jugador(60 - centroNave, 27, 1);
    jugador.crear();
    bordes();

    list<enemigos> asteroides;
    for (int i = 0; i < 8; ++i) {
        asteroides.emplace_back(rand() % 75 + 3, rand() % 5 + 4);
    }
    list<disparo> disparos;
    list<AsteroideDesviado> desviados;
    Destellos destellos;
    ULONGLONG siguienteMovimiento = GetTickCount64();

    while (jugador.fin() > 0 && puntaje < 240) {
        destellos.borrar();
        const ULONGLONG ahora = GetTickCount64();
        espacio(6, 4);
        printf("Puntos: %d", puntaje);

        if (_kbhit()) {
            int tecla = _getch();
            if (tecla == 0 || tecla == 224) {
                _getch();
            } else if (tecla == 32) {
                disparos.emplace_back(jugador.X() + centroNave, jugador.Y() - 1);
            } else if (tecla == 'f' || tecla == 'F') {
                if (ahora >= parryListoEn) {
                    parryHasta = ahora + ventanaParry;
                    parryListoEn = ahora + recargaParry;
                }
            } else {
                jugador.movimiento(tecla);
            }
        }

        for (auto bala = disparos.begin(); bala != disparos.end();) {
            bala->movimiento();
            if (bala->limite()) {
                espacio(bala->X(), bala->Y());
                printf(" ");
                bala = disparos.erase(bala);
            } else {
                ++bala;
            }
        }

        if (ahora >= siguienteMovimiento) {
            for (auto& asteroide : asteroides) {
                asteroide.movimiento();
            }
            siguienteMovimiento = ahora + 400;
        }

        const bool parryActivo = ahora < parryHasta;
        const int radioOnda = parryActivo
            ? 10 + 2 * static_cast<int>((ventanaParry - (parryHasta - ahora)) / 50)
            : 0;
        const OndaParry onda = {jugador.X() + centroNave, jugador.Y() + 1, radioOnda};
        for (auto asteroide = asteroides.begin(); asteroide != asteroides.end();) {
            if (onda.alcanza(asteroide->X(), asteroide->Y())) {
                const int direccion = asteroide->X() < onda.x ? -1 : 1;
                espacio(asteroide->X(), asteroide->Y());
                putchar(' ');
                desviados.push_back({asteroide->X(), asteroide->Y(), direccion, ahora});
                asteroide = asteroides.erase(asteroide);
                desvioHasta = ahora + 500;
            } else {
                if (jugador.ocupa(asteroide->X(), asteroide->Y())) {
                    jugador.vida();
                    break;
                }
                ++asteroide;
            }
            if (jugador.fin() == 0) break;
        }
        if (jugador.fin() == 0) break;

        const char* estadoParry = "LISTO";
        if (ahora < desvioHasta) estadoParry = "DESVIADO";
        else if (ahora < parryHasta) estadoParry = "ACTIVO";
        else if (ahora < parryListoEn) estadoParry = "RECARGA";
        espacio(6, 1);
        printf("Parry [F]: %-8s", estadoParry);

        // Cada disparo puede eliminar un solo asteroide.
        for (auto asteroide = asteroides.begin(); asteroide != asteroides.end(); ++asteroide) {
            for (auto bala = disparos.begin(); bala != disparos.end(); ++bala) {
                if (asteroide->X() == bala->X() &&
                    (asteroide->Y() + 1 == bala->Y() || asteroide->Y() == bala->Y())) {
                    espacio(bala->X(), bala->Y());
                    printf(" ");
                    disparos.erase(bala);
                    espacio(asteroide->X(), asteroide->Y());
                    printf("%c", 177);
                    *asteroide = enemigos(rand() % 74 + 3, 4);
                    puntaje += 30;
                    break;
                }
            }
            if (puntaje == 240) break;
        }

        if (parryActivo) {
            jugador.crear();
            onda.dibujar(destellos);
        }

        for (auto vuelo = desviados.begin(); vuelo != desviados.end();) {
            if (vuelo->dibujar(destellos, ahora)) {
                ++vuelo;
            } else {
                asteroides.emplace_back(rand() % 108 + 5, 5);
                asteroides.back().crear();
                vuelo = desviados.erase(vuelo);
            }
        }

        fflush(stdout);
        Sleep(50);
    }

    destellos.borrar();
    if (jugador.fin() == 0 && puntaje < 240) {
        jugador.morir();
        omg derrota;
        derrota.crear();
        espacio(53, 20);
        printf("DESEA REINICIAR?");
        espacio(53, 21);
        printf("SI (Y)   NO (N)");
        fflush(stdout);

        int tecla;
        do {
            tecla = _getch();
            if (tecla == 0 || tecla == 224) _getch();
        } while (tecla != 'y' && tecla != 'Y' && tecla != 'n' && tecla != 'N');
        if (tecla == 'y' || tecla == 'Y') return true;
    }

    system("cls");
    espacio(50, 20);
    printf("GRACIAS POR JUGAR :)");
    espacio(50, 21);
    printf("Su puntaje es de: %d", puntaje);
    fflush(stdout);
    Sleep(3000);
    return false;
}

namespace {
// El juego dibuja hasta la columna 117 y la fila 32 (el borde de abajo).
constexpr SHORT columnasJuego = 120;
constexpr SHORT filasJuego = 33;

bool medirVentana(int& columnas, int& filas) {
    CONSOLE_SCREEN_BUFFER_INFO info;
    if (!GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &info)) return false;
    columnas = info.srWindow.Right - info.srWindow.Left + 1;
    filas = info.srWindow.Bottom - info.srWindow.Top + 1;
    return true;
}

// Si la consola es mas chica que el area de juego, lo que se dibuja fuera de ella cae en
// otro lugar y los enemigos se quedan pegados abajo. Por eso no empezamos hasta que quepa.
bool prepararConsola() {
    const HANDLE consola = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_SCREEN_BUFFER_INFO info;
    if (!GetConsoleScreenBufferInfo(consola, &info)) return true;

    // En la consola clasica de Windows esto basta para agrandarla.
    const COORD buffer = {std::max(info.dwSize.X, columnasJuego), std::max(info.dwSize.Y, filasJuego)};
    SetConsoleScreenBufferSize(consola, buffer);
    const SMALL_RECT ventana = {0, 0, columnasJuego - 1, filasJuego - 1};
    SetConsoleWindowInfo(consola, TRUE, &ventana);

    // Windows Terminal no deja que el programa cambie su tamano: se lo pedimos al jugador.
    int columnas = 0, filas = 0, ultimasColumnas = -1, ultimasFilas = -1;
    while (medirVentana(columnas, filas) && (columnas < columnasJuego || filas < filasJuego)) {
        if (columnas != ultimasColumnas || filas != ultimasFilas) {
            system("cls");
            printf("La ventana es muy chica para el juego: %d x %d.\n", columnas, filas);
            printf("Necesita al menos %d columnas x %d filas.\n\n", columnasJuego, filasJuego);
            printf("Agranda o maximiza la ventana, o reduce la letra con Ctrl y la tecla -.\n");
            printf("El juego sigue solo cuando quepa. Esc para salir.\n");
            ultimasColumnas = columnas;
            ultimasFilas = filas;
        }
        if (_kbhit()) {
            const int tecla = _getch();
            if (tecla == 27) return false;
            if (tecla == 0 || tecla == 224) _getch();
        }
        Sleep(200);
    }
    return true;
}
}

int main() {
    setvbuf(stdout, nullptr, _IONBF, 0);
    SetConsoleOutputCP(437);
    srand(time(NULL));
    MusicaArcade musica;

    do {
        if (!prepararConsola()) return 0;
        system("cls");
        punterocontrol();
        portada inicio;
        inicio.crear();
        espacio(43, 25);
        printf("Pulsa E para empezar");
        espacio(39, 27);
        printf("A/D: izquierda/derecha  P/L: subir/bajar");
        espacio(48, 28);
        printf("Espacio: disparar   F: parry");
        fflush(stdout);

        while (true) {
            const int tecla = _getch();
            if (tecla == 'e' || tecla == 'E') break;
            if (tecla == 27) return 0;
            if (tecla == 0 || tecla == 224) _getch();
        }

        system("cls");
    } while (jugar());

    return 0;
}
