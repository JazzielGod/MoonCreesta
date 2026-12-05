//Trabajo de: Eduardo Marges Gonzalez de la llave
//Trabajo de: Jazziel Abdiel Briones Herrera
//Trabajo de: Manuel Alejandro Amaya Ortega
// Juego de naves en una ventana grafica (raylib) con sprites pixel art de la carpeta assets/.
#include "raylib.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <list>
#include <string>
#include <vector>

using namespace std;

namespace {

// Todo se dibuja en un lienzo de 480 x 270 que luego se agranda por un factor entero,
// para que los pixeles se vean nitidos.
constexpr int anchoLienzo = 480;
constexpr int altoLienzo = 270;
constexpr const char* titulo = "MOON CREESTA";

// Area jugable, dentro del borde. Arriba queda una franja para los puntos y el parry.
constexpr float campoIzq = 6;
constexpr float campoDer = 474;
constexpr float campoArriba = 18;
constexpr float campoAbajo = 264;

constexpr Color fondo = {8, 9, 20, 255};
constexpr Color colorBorde = {58, 66, 110, 255};
constexpr Color cian = {90, 230, 240, 255};
constexpr Color ambar = {255, 180, 60, 255};
constexpr Color gris = {130, 136, 160, 255};

// Velocidades en pixeles del lienzo por segundo.
constexpr float velocidadNave = 140;
constexpr float velocidadDisparo = 240;
constexpr float velocidadEnemigoMin = 14;
constexpr float velocidadEnemigoMax = 30;
constexpr float desviadoHorizontal = 240;
constexpr float desviadoVertical = 170;

constexpr int enemigosEnPantalla = 8;
constexpr int puntosPorEnemigo = 30;
constexpr int puntajeParaGanar = 240;

constexpr double ventanaParry = 0.55;   // segundos que dura la onda
constexpr double recargaParry = 0.80;   // segundos desde que se activa hasta poder repetirla
constexpr double avisoDesvio = 0.50;    // segundos que se muestra "DESVIADO"
constexpr float radioParryInicial = 40;
constexpr float crecimientoParry = 160; // pixeles por segundo

// Busca un archivo junto al .exe, en assets/ o un nivel arriba (el .exe suele quedar en
// cmake-build-debug/ o build/), y por ultimo en la carpeta actual.
string rutaRecurso(const char* nombre) {
    const string base = GetApplicationDirectory();
    const string carpetas[] = {
        base + "assets/", base + "../assets/", base, base + "../cmake-build-debug/", "assets/", "",
    };
    for (const auto& carpeta : carpetas) {
        const string ruta = carpeta + nombre;
        if (FileExists(ruta.c_str())) return ruta;
    }
    return carpetas[0] + nombre;
}

float azar(float minimo, float maximo) {
    return minimo + (maximo - minimo) * static_cast<float>(GetRandomValue(0, 10000)) / 10000.0f;
}

void textoCentrado(const char* texto, int y, int tamano, Color color) {
    DrawText(texto, (anchoLienzo - MeasureText(texto, tamano)) / 2, y, tamano, color);
}

// Una tira horizontal de cuadros del mismo tamano.
struct Hoja {
    Texture2D textura{};
    int cuadros = 1;

    void cargar(const char* nombre, int numeroCuadros) {
        textura = LoadTexture(rutaRecurso(nombre).c_str());
        cuadros = numeroCuadros;
    }
    void descargar() const { UnloadTexture(textura); }
    float ancho() const { return static_cast<float>(textura.width) / cuadros; }
    float alto() const { return static_cast<float>(textura.height); }

    // Dibuja el cuadro centrado en (x, y), alineado a pixeles enteros.
    void dibujar(int cuadro, float x, float y, Color tinte = WHITE) const {
        const float w = ancho();
        const float h = alto();
        const Rectangle origen = {static_cast<float>(cuadro % cuadros) * w, 0, w, h};
        const Rectangle destino = {std::floor(x - w / 2), std::floor(y - h / 2), w, h};
        DrawTexturePro(textura, origen, destino, {0, 0}, 0, tinte);
    }
};

struct Sprites {
    Hoja nave, enemigo, disparo, escudo, chispa;

    void cargar() {
        nave.cargar("nave.png", 2);
        enemigo.cargar("enemigo.png", 4);
        disparo.cargar("disparo.png", 2);
        escudo.cargar("parry_escudo.png", 4);
        chispa.cargar("parry_chispa.png", 3);
    }
    void descargar() const {
        nave.descargar();
        enemigo.descargar();
        disparo.descargar();
        escudo.descargar();
        chispa.descargar();
    }
};

// Toca music.wav en bucle; si no esta, genera una melodia arcade.
class MusicaArcade {
    Music archivo{};
    Sound generada{};
    bool tieneArchivo = false;
    bool tieneGenerada = false;

    static double frecuencia(int nota) {
        return nota == 0 ? 0.0 : 440.0 * std::pow(2.0, (nota - 69) / 12.0);
    }

    void generar() {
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

        vector<std::int16_t> muestras;
        muestras.reserve(pasos * muestrasPorPaso);
        for (int paso = 0; paso < pasos; ++paso) {
            const int raiz = bajo[paso / 8];
            const double nota = frecuencia(melodia[paso]);
            const double grave = frecuencia(raiz + (paso % 4 == 2 ? 7 : 0));
            const int arpegio[] = {12, 19, 24, 19};
            const double acorde = frecuencia(raiz + arpegio[paso % 4]);
            for (int i = 0; i < muestrasPorPaso; ++i) {
                const double t = static_cast<double>(i) / tasa;
                const double ataque = std::min(1.0, i / 100.0);
                const double salida = std::min(1.0, (muestrasPorPaso - 1 - i) / 800.0);
                const double pulso = nota == 0.0 ? 0.0 : (std::sin(vuelta * nota * t) >= 0 ? 1.0 : -1.0);
                const double mezcla = 2300 * pulso + 3400 * std::sin(vuelta * grave * t)
                                     + 1600 * std::sin(vuelta * acorde * t);
                muestras.push_back(static_cast<std::int16_t>(mezcla * ataque * salida));
            }
        }

        Wave onda = {};
        onda.frameCount = static_cast<unsigned int>(muestras.size());
        onda.sampleRate = tasa;
        onda.sampleSize = 16;
        onda.channels = 1;
        onda.data = muestras.data();
        generada = LoadSoundFromWave(onda);  // copia las muestras
        tieneGenerada = generada.frameCount > 0;
        if (tieneGenerada) PlaySound(generada);
    }

public:
    void iniciar() {
        const string ruta = rutaRecurso("music.wav");
        if (FileExists(ruta.c_str())) {
            archivo = LoadMusicStream(ruta.c_str());
            tieneArchivo = archivo.frameCount > 0;
        }
        if (tieneArchivo) {
            PlayMusicStream(archivo);
        } else {
            generar();
        }
    }

    void actualizar() {
        if (tieneArchivo) {
            UpdateMusicStream(archivo);
        } else if (tieneGenerada && !IsSoundPlaying(generada)) {
            PlaySound(generada);
        }
    }

    void detener() {
        if (tieneArchivo) UnloadMusicStream(archivo);
        if (tieneGenerada) UnloadSound(generada);
        tieneArchivo = tieneGenerada = false;
    }
};

class Estrellas {
    struct Estrella {
        float x, y, velocidad;
    };
    vector<Estrella> estrellas;

public:
    Estrellas() {
        for (int i = 0; i < 70; ++i) {
            estrellas.push_back({azar(0, anchoLienzo), azar(0, altoLienzo), azar(6, 30)});
        }
    }

    void actualizar(float dt) {
        for (auto& estrella : estrellas) {
            estrella.y += estrella.velocidad * dt;
            if (estrella.y >= altoLienzo) {
                estrella.y -= altoLienzo;
                estrella.x = azar(0, anchoLienzo);
            }
        }
    }

    void dibujar() const {
        for (const auto& estrella : estrellas) {
            // Las mas rapidas estan "mas cerca" y brillan mas.
            const auto brillo = static_cast<unsigned char>(50 + estrella.velocidad * 6);
            DrawPixel(static_cast<int>(estrella.x), static_cast<int>(estrella.y),
                      {brillo, brillo, static_cast<unsigned char>(std::min(255, brillo + 30)), 255});
        }
    }
};

enum class Resultado { Sigue, Gano, Perdio };

class Partida {
    struct Enemigo {
        float x, y, velocidad, fase;
    };
    struct Disparo {
        float x, y;
    };
    struct Desviado {
        float x, y, direccion;
        double inicio;
    };
    struct Explosion {
        float x, y, tamano;
        double inicio, duracion;
    };

    float naveX = (campoIzq + campoDer) / 2;
    float naveY = campoAbajo - 28;
    int vidas = 1;
    int puntaje = 0;
    double parryInicio = -10;
    double parryHasta = 0;
    double parryListoEn = 0;
    double desvioHasta = 0;
    double muerteEn = -1;

    list<Enemigo> enemigos;
    list<Disparo> disparos;
    list<Desviado> desviados;
    list<Explosion> explosiones;

    static Enemigo nuevoEnemigo(float y) {
        return {azar(campoIzq + 10, campoDer - 10), y,
                azar(velocidadEnemigoMin, velocidadEnemigoMax), azar(0, 4)};
    }

    float radioParry(double ahora) const {
        if (ahora >= parryHasta) return 0;
        return radioParryInicial + crecimientoParry * static_cast<float>(ahora - parryInicio);
    }

    static Vector2 posicion(const Desviado& vuelo, double ahora) {
        const auto t = static_cast<float>(ahora - vuelo.inicio);
        return {vuelo.x + vuelo.direccion * desviadoHorizontal * t, vuelo.y - desviadoVertical * t};
    }

    void moverNave(float dt) {
        float dx = 0;
        float dy = 0;
        if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) dx -= 1;
        if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) dx += 1;
        if (IsKeyDown(KEY_P) || IsKeyDown(KEY_UP)) dy -= 1;
        if (IsKeyDown(KEY_L) || IsKeyDown(KEY_DOWN)) dy += 1;
        naveX = std::max(campoIzq + 16, std::min(campoDer - 16, naveX + dx * velocidadNave * dt));
        naveY = std::max(campoArriba + 16, std::min(campoAbajo - 16, naveY + dy * velocidadNave * dt));
    }

    void quitarExplosionesViejas(double ahora) {
        explosiones.remove_if([ahora](const Explosion& e) { return ahora - e.inicio > e.duracion; });
    }

public:
    Partida() {
        for (int i = 0; i < enemigosEnPantalla; ++i) {
            enemigos.push_back(nuevoEnemigo(azar(campoArriba + 8, campoArriba + 60)));
        }
    }

    int Puntaje() const { return puntaje; }

    Resultado actualizar(double ahora, float dt) {
        quitarExplosionesViejas(ahora);
        if (muerteEn >= 0) return ahora - muerteEn > 1.0 ? Resultado::Perdio : Resultado::Sigue;

        moverNave(dt);
        if (IsKeyPressed(KEY_SPACE)) disparos.push_back({naveX, naveY - 16});
        if (IsKeyPressed(KEY_F) && ahora >= parryListoEn) {
            parryInicio = ahora;
            parryHasta = ahora + ventanaParry;
            parryListoEn = ahora + recargaParry;
        }

        for (auto& bala : disparos) bala.y -= velocidadDisparo * dt;
        disparos.remove_if([](const Disparo& bala) { return bala.y < campoArriba - 4; });

        // Al pasar el borde de abajo, el enemigo vuelve a entrar por arriba.
        for (auto& enemigo : enemigos) {
            enemigo.y += enemigo.velocidad * dt;
            if (enemigo.y > campoAbajo + 8) enemigo = nuevoEnemigo(campoArriba - 8);
        }

        // La onda del parry manda a volar a los enemigos que alcanza.
        const float radio = radioParry(ahora);
        for (auto enemigo = enemigos.begin(); enemigo != enemigos.end();) {
            const float dx = enemigo->x - naveX;
            const float dy = enemigo->y - naveY;
            if (radio > 0 && dx * dx + dy * dy <= radio * radio) {
                desviados.push_back({enemigo->x, enemigo->y, dx < 0 ? -1.0f : 1.0f, ahora});
                enemigo = enemigos.erase(enemigo);
                desvioHasta = ahora + avisoDesvio;
            } else {
                ++enemigo;
            }
        }

        // Choque con la nave: la caja es mas chica que el dibujo (sin contar el fuego).
        for (const auto& enemigo : enemigos) {
            if (std::fabs(enemigo.x - naveX) < 15 && std::fabs(enemigo.y - (naveY - 2)) < 17) {
                --vidas;
                break;
            }
        }
        if (vidas <= 0) {
            muerteEn = ahora;
            explosiones.push_back({naveX, naveY, 34, ahora, 0.9});
            return Resultado::Sigue;
        }

        // Cada disparo puede eliminar un solo enemigo.
        for (auto& enemigo : enemigos) {
            for (auto bala = disparos.begin(); bala != disparos.end(); ++bala) {
                // Medio ancho del enemigo (8) + medio ancho del disparo (2).
                if (std::fabs(bala->x - enemigo.x) < 10 && std::fabs(bala->y - enemigo.y) < 12) {
                    explosiones.push_back({enemigo.x, enemigo.y, 14, ahora, 0.35});
                    disparos.erase(bala);
                    enemigo = nuevoEnemigo(campoArriba - 8);
                    puntaje += puntosPorEnemigo;
                    break;
                }
            }
        }
        if (puntaje >= puntajeParaGanar) return Resultado::Gano;

        // Cuando un enemigo desviado sale de la pantalla, entra uno nuevo por arriba.
        for (auto vuelo = desviados.begin(); vuelo != desviados.end();) {
            const Vector2 p = posicion(*vuelo, ahora);
            if (p.y < campoArriba - 30 || p.x < campoIzq - 30 || p.x > campoDer + 30) {
                enemigos.push_back(nuevoEnemigo(campoArriba - 8));
                vuelo = desviados.erase(vuelo);
            } else {
                ++vuelo;
            }
        }
        return Resultado::Sigue;
    }

    void dibujar(const Sprites& sprites, double ahora) const {
        for (const auto& enemigo : enemigos) {
            sprites.enemigo.dibujar(static_cast<int>(ahora * 8 + enemigo.fase), enemigo.x, enemigo.y);
        }

        for (const auto& vuelo : desviados) {
            const Vector2 p = posicion(vuelo, ahora);
            for (int rastro = 4; rastro >= 1; --rastro) {
                sprites.chispa.dibujar(rastro <= 2 ? 1 : 2, p.x - vuelo.direccion * rastro * 6,
                                       p.y + rastro * 4, ambar);
            }
            sprites.enemigo.dibujar(static_cast<int>(ahora * 16), p.x, p.y, ambar);
        }

        for (const auto& bala : disparos) {
            sprites.disparo.dibujar(static_cast<int>(ahora * 16), bala.x, bala.y);
        }

        if (muerteEn < 0) sprites.nave.dibujar(static_cast<int>(ahora * 12), naveX, naveY);

        const float radio = radioParry(ahora);
        if (radio > 0) {
            const auto progreso = static_cast<float>((ahora - parryInicio) / ventanaParry);
            sprites.escudo.dibujar(std::min(3, static_cast<int>(progreso * 4)), naveX, naveY);
            const int cuadro = progreso < 0.4f ? 0 : (progreso < 0.75f ? 1 : 2);
            constexpr int puntos = 36;
            for (int punto = 0; punto < puntos; ++punto) {
                const float angulo = 2 * PI * punto / puntos;
                sprites.chispa.dibujar(punto % 3 == 0 ? 0 : cuadro, naveX + radio * std::cos(angulo),
                                       naveY + radio * std::sin(angulo));
            }
        }

        for (const auto& explosion : explosiones) {
            const auto t = static_cast<float>((ahora - explosion.inicio) / explosion.duracion);
            const int cuadro = std::min(2, static_cast<int>(t * 3));
            const int puntos = explosion.tamano > 20 ? 12 : 8;
            for (int punto = 0; punto < puntos; ++punto) {
                const float angulo = 2 * PI * punto / puntos;
                const float r = explosion.tamano * t;
                sprites.chispa.dibujar(cuadro, explosion.x + r * std::cos(angulo),
                                       explosion.y + r * std::sin(angulo), ambar);
            }
        }
    }

    void dibujarMarcador(double ahora) const {
        DrawText(TextFormat("PUNTOS: %d", puntaje), 8, 4, 10, RAYWHITE);

        const char* estado = "LISTO";
        Color color = cian;
        if (ahora < desvioHasta) {
            estado = "DESVIADO";
            color = ambar;
        } else if (ahora < parryHasta) {
            estado = "ACTIVO";
            color = WHITE;
        } else if (ahora < parryListoEn) {
            estado = "RECARGA";
            color = gris;
        }
        const char* texto = TextFormat("PARRY [F]: %s", estado);
        DrawText(texto, static_cast<int>(campoDer) - MeasureText(texto, 10), 4, 10, color);
    }
};

// Tapa lo que se sale del area jugable y dibuja el borde.
void dibujarMarco() {
    DrawRectangle(0, 0, anchoLienzo, static_cast<int>(campoArriba), fondo);
    DrawRectangle(0, static_cast<int>(campoAbajo), anchoLienzo, altoLienzo, fondo);
    DrawRectangle(0, 0, static_cast<int>(campoIzq), altoLienzo, fondo);
    DrawRectangle(static_cast<int>(campoDer), 0, anchoLienzo, altoLienzo, fondo);
    DrawRectangleLines(static_cast<int>(campoIzq) - 1, static_cast<int>(campoArriba) - 1,
                       static_cast<int>(campoDer - campoIzq) + 2, static_cast<int>(campoAbajo - campoArriba) + 2,
                       colorBorde);
}

void dibujarPortada(const Sprites& sprites, double ahora) {
    textoCentrado(titulo, 42, 40, {20, 40, 90, 255});
    textoCentrado(titulo, 40, 40, cian);
    sprites.nave.dibujar(static_cast<int>(ahora * 12), anchoLienzo / 2.0f,
                         128 + 4 * std::sin(static_cast<float>(ahora) * 2));
    if (static_cast<int>(ahora * 2) % 2 == 0) textoCentrado("PULSA E PARA EMPEZAR", 172, 10, RAYWHITE);
    textoCentrado("A/D o FLECHAS: MOVER    P/L: SUBIR/BAJAR", 204, 10, gris);
    textoCentrado("ESPACIO: DISPARAR    F: PARRY", 218, 10, gris);
    textoCentrado("F11: PANTALLA COMPLETA    ESC: SALIR", 232, 10, gris);
}

void dibujarDerrota(int puntaje, double ahora) {
    // Las letras cambian de color, como la pantalla de derrota original.
    const char* letras[] = {"L", "O", "S", "E", "R"};
    const Color colores[] = {{60, 90, 255, 255}, {60, 220, 90, 255}, {240, 60, 60, 255}, {250, 220, 60, 255}, WHITE};
    constexpr int tamano = 50;
    int ancho = 0;
    for (const char* letra : letras) ancho += MeasureText(letra, tamano) + 10;
    int x = (anchoLienzo - ancho + 10) / 2;
    const int giro = static_cast<int>(ahora * 6);
    for (int i = 0; i < 5; ++i) {
        DrawText(letras[i], x, 60, tamano, colores[(i + giro) % 5]);
        x += MeasureText(letras[i], tamano) + 10;
    }
    textoCentrado(TextFormat("PUNTOS: %d", puntaje), 130, 10, gris);
    textoCentrado("DESEA REINICIAR?", 160, 20, RAYWHITE);
    textoCentrado("SI (Y)     NO (N)", 190, 10, cian);
}

void dibujarFinal(int puntaje, bool gano) {
    if (gano) textoCentrado("GANASTE!", 90, 20, ambar);
    textoCentrado("GRACIAS POR JUGAR :)", 125, 20, RAYWHITE);
    textoCentrado(TextFormat("SU PUNTAJE ES DE: %d", puntaje), 155, 10, cian);
}

// Ventana del tamano mas grande que quepa en el monitor (hasta 3x el lienzo).
void ajustarVentana() {
    const int monitor = GetCurrentMonitor();
    const int anchoMonitor = GetMonitorWidth(monitor);
    const int altoMonitor = GetMonitorHeight(monitor);
    const int factor = std::max(1, std::min({3, (anchoMonitor - 80) / anchoLienzo, (altoMonitor - 120) / altoLienzo}));
    SetWindowSize(anchoLienzo * factor, altoLienzo * factor);
    SetWindowPosition((anchoMonitor - anchoLienzo * factor) / 2, (altoMonitor - altoLienzo * factor) / 2);
    SetWindowMinSize(anchoLienzo, altoLienzo);
}

// Copia el lienzo a la ventana con el mayor factor entero que quepa, centrado.
void presentar(const RenderTexture2D& lienzo) {
    const int escala = std::max(1, std::min(GetScreenWidth() / anchoLienzo, GetScreenHeight() / altoLienzo));
    const float ancho = static_cast<float>(anchoLienzo * escala);
    const float alto = static_cast<float>(altoLienzo * escala);
    const Rectangle origen = {0, 0, static_cast<float>(anchoLienzo), -static_cast<float>(altoLienzo)};
    const Rectangle destino = {std::floor((GetScreenWidth() - ancho) / 2), std::floor((GetScreenHeight() - alto) / 2),
                               ancho, alto};
    BeginDrawing();
    ClearBackground(BLACK);
    DrawTexturePro(lienzo.texture, origen, destino, {0, 0}, 0, WHITE);
    EndDrawing();
}

enum class Pantalla { Portada, Jugando, Derrota, Final };

}  // namespace

int main() {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT);
    InitWindow(anchoLienzo * 3, altoLienzo * 3, "MoonCreesta");
    ajustarVentana();
    SetTargetFPS(60);
    SetExitKey(KEY_ESCAPE);
    InitAudioDevice();

    Sprites sprites;
    sprites.cargar();
    MusicaArcade musica;
    musica.iniciar();
    const RenderTexture2D lienzo = LoadRenderTexture(anchoLienzo, altoLienzo);
    Estrellas estrellas;

    Pantalla pantalla = Pantalla::Portada;
    Partida partida;
    bool gano = false;
    double cerrarEn = 0;

    while (!WindowShouldClose()) {
        const double ahora = GetTime();
        const float dt = std::min(GetFrameTime(), 0.05f);
        musica.actualizar();
        estrellas.actualizar(dt);
        if (IsKeyPressed(KEY_F11)) ToggleBorderlessWindowed();

        switch (pantalla) {
        case Pantalla::Portada:
            if (IsKeyPressed(KEY_E)) {
                partida = Partida();
                pantalla = Pantalla::Jugando;
            }
            break;
        case Pantalla::Jugando: {
            const Resultado resultado = partida.actualizar(ahora, dt);
            if (resultado == Resultado::Perdio) pantalla = Pantalla::Derrota;
            if (resultado == Resultado::Gano) {
                gano = true;
                cerrarEn = ahora + 3;
                pantalla = Pantalla::Final;
            }
            break;
        }
        case Pantalla::Derrota:
            if (IsKeyPressed(KEY_Y)) pantalla = Pantalla::Portada;
            if (IsKeyPressed(KEY_N)) {
                gano = false;
                cerrarEn = ahora + 3;
                pantalla = Pantalla::Final;
            }
            break;
        case Pantalla::Final:
            break;
        }
        if (pantalla == Pantalla::Final && ahora >= cerrarEn) break;

        BeginTextureMode(lienzo);
        ClearBackground(fondo);
        estrellas.dibujar();
        switch (pantalla) {
        case Pantalla::Portada:
            dibujarPortada(sprites, ahora);
            break;
        case Pantalla::Jugando:
            partida.dibujar(sprites, ahora);
            dibujarMarco();
            partida.dibujarMarcador(ahora);
            break;
        case Pantalla::Derrota:
            dibujarDerrota(partida.Puntaje(), ahora);
            break;
        case Pantalla::Final:
            dibujarFinal(partida.Puntaje(), gano);
            break;
        }
        EndTextureMode();
        presentar(lienzo);
    }

    UnloadRenderTexture(lienzo);
    musica.detener();
    sprites.descargar();
    CloseAudioDevice();
    CloseWindow();
    return 0;
}
