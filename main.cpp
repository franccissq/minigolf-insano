#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <optional>

namespace {
constexpr float ancho = 900.f;
constexpr float alto = 520.f;
constexpr float radioBola = 7.f;
constexpr float potenciaMaxima = 240.f;
constexpr sf::Vector2f escalaBola{0.10f, 0.10f};

enum class Terreno { Cesped, Muro, Agua, Arena, Arbusto, Hoyo };
enum class Estado { Inicio, Jugando, Cayendo, Completado };

float longitud(sf::Vector2f v) { return std::hypot(v.x, v.y); }

bool esNegro(const sf::Color& c) { return c.r < 55 && c.g < 55 && c.b < 55; }
bool esAzul(const sf::Color& c) { return c.r < 60 && c.g < 60 && c.b > 190; }
bool esAmarillo(const sf::Color& c) { return c.r > 190 && c.g > 190 && c.b < 70; }
bool esMagenta(const sf::Color& c) { return c.r > 190 && c.g < 70 && c.b > 190; }
bool esCian(const sf::Color& c) { return c.r < 60 && c.g > 190 && c.b > 190; }
bool esRojo(const sf::Color& c) { return c.r > 190 && c.g < 70 && c.b < 70; }

struct Nivel {
    sf::Texture visual;
    sf::Image mascara;
    sf::Vector2f inicio;
    sf::Vector2f hoyo;
};

sf::Vector2f buscarMarcador(const sf::Image& mascara, bool (*coincide)(const sf::Color&),
                            sf::Vector2f respaldo) {
    const auto tamano = mascara.getSize();
    std::uint64_t sumaX = 0, sumaY = 0, cantidad = 0;
    for (unsigned int y = 0; y < tamano.y; ++y) {
        for (unsigned int x = 0; x < tamano.x; ++x) {
            if (coincide(mascara.getPixel({x, y}))) {
                sumaX += x;
                sumaY += y;
                ++cantidad;
            }
        }
    }
    if (cantidad == 0) return respaldo;
    return {(static_cast<float>(sumaX) / cantidad + .5f) / tamano.x * ancho,
            (static_cast<float>(sumaY) / cantidad + .5f) / tamano.y * alto};
}
}

int main() {
    sf::RenderWindow ventana(sf::VideoMode({static_cast<unsigned int>(ancho),
                                             static_cast<unsigned int>(alto)}),
                            "Mini Golf");
    ventana.setFramerateLimit(60);

    std::array<Nivel, 3> niveles;
    const std::array<const char*, 3> visuales{
        "assets/niveles/nivel_01_visual.png",
        "assets/niveles/nivel_02_visual.png",
        "assets/niveles/nivel_03_visual.png"};
    const std::array<const char*, 3> mascaras{
        "assets/niveles/nivel_01_colision.png",
        "assets/niveles/nivel_02_colision.png",
        "assets/niveles/nivel-03_colision.png"};

    for (std::size_t i = 0; i < niveles.size(); ++i) {
        if (!niveles[i].visual.loadFromFile(visuales[i]) || !niveles[i].mascara.loadFromFile(mascaras[i])) {
            std::cerr << "No se pudo cargar el nivel " << i + 1 << "\n";
            return 1;
        }
        niveles[i].inicio = buscarMarcador(niveles[i].mascara, esCian, {120.f, alto / 2.f});
        niveles[i].hoyo = buscarMarcador(niveles[i].mascara, esRojo, {ancho - 120.f, alto / 2.f});
    }

    sf::Texture texturaPelotas;
    sf::Texture texturaCompletado;
    sf::Texture texturaInicio;
    if (!texturaPelotas.loadFromFile("assets/sprites/pelotas.png") ||
        !texturaCompletado.loadFromFile("assets/niveles/nivelcompletado.png") ||
        !texturaInicio.loadFromFile("assets/niveles/inicio.png")) {
        std::cerr << "No se pudieron cargar los sprites necesarios\n";
        return 1;
    }

    sf::Music musicaFondo;
    sf::SoundBuffer bufferGolpe, bufferFriccion, bufferAgua, bufferHoyo, bufferCompletado, bufferClick;
    if (!musicaFondo.openFromFile("assets/sounds/musicafondo.mp3") ||
        !bufferGolpe.loadFromFile("assets/sounds/golpe.mp3") ||
        !bufferFriccion.loadFromFile("assets/sounds/friccion.mp3") ||
        !bufferAgua.loadFromFile("assets/sounds/pelota_cayendo_al_agua.mp3") ||
        !bufferHoyo.loadFromFile("assets/sounds/cae al hoyo.mp3") ||
        !bufferCompletado.loadFromFile("assets/sounds/nivel_completado.mp3") ||
        !bufferClick.loadFromFile("assets/sounds/click_boton.mp3")) {
        std::cerr << "No se pudieron cargar los sonidos\n";
        return 1;
    }
    sf::Sound sonidoGolpe(bufferGolpe), sonidoFriccion(bufferFriccion), sonidoAgua(bufferAgua);
    sf::Sound sonidoHoyo(bufferHoyo), sonidoCompletado(bufferCompletado), sonidoClick(bufferClick);
    musicaFondo.setLooping(true);
    musicaFondo.setVolume(35.f);
    sonidoFriccion.setLooping(true);
    sonidoFriccion.setVolume(30.f);
    sonidoGolpe.setVolume(65.f);
    sonidoAgua.setVolume(55.f);
    sonidoHoyo.setVolume(65.f);
    sonidoCompletado.setVolume(65.f);
    sonidoClick.setVolume(55.f);

    int indiceNivel = 0;
    sf::Sprite escenario(niveles[0].visual);
    sf::Sprite bola(texturaPelotas, sf::IntRect({375, 120}, {155, 145}));
    bola.setOrigin({77.5f, 72.5f});
    bola.setScale(escalaBola);

    sf::Sprite cartelCompletado(texturaCompletado);
    const auto tamanoCartel = texturaCompletado.getSize();
    const float escalaCartel = std::min(ancho / tamanoCartel.x, alto / tamanoCartel.y) * .92f;
    cartelCompletado.setScale({escalaCartel, escalaCartel});
    cartelCompletado.setPosition({(ancho - tamanoCartel.x * escalaCartel) / 2.f,
                                  (alto - tamanoCartel.y * escalaCartel) / 2.f});

    sf::Sprite portada(texturaInicio);
    const auto tamanoPortada = texturaInicio.getSize();
    portada.setScale({ancho / tamanoPortada.x, alto / tamanoPortada.y});

    sf::Vector2f velocidad{};
    sf::Vector2f puntero{};
    bool apuntando = false;
    unsigned int golpes = 0;
    float tiempoCaida = 0.f;
    Estado estado = Estado::Inicio;
    float animacionBola = 0.f;
    bool friccionActiva = false;
    bool estabaEnAgua = false;
    sf::Clock reloj;
    sf::View camara({ancho / 2.f, alto / 2.f}, {500.f, 290.f});

    const auto nivel = [&]() -> Nivel& { return niveles[static_cast<std::size_t>(indiceNivel)]; };
    const auto actualizarEscenario = [&] {
        escenario.setTexture(nivel().visual, true);
        const auto tamano = nivel().visual.getSize();
        escenario.setScale({ancho / tamano.x, alto / tamano.y});
    };
    const auto actualizarCamara = [&] {
        const auto tamano = camara.getSize();
        const sf::Vector2f p = bola.getPosition();
        camara.setCenter({std::clamp(p.x, tamano.x / 2.f, ancho - tamano.x / 2.f),
                          std::clamp(p.y, tamano.y / 2.f, alto - tamano.y / 2.f)});
        ventana.setView(camara);
    };
    const auto reiniciar = [&] {
        bola.setPosition(nivel().inicio);
        bola.setScale(escalaBola);
        velocidad = {};
        golpes = 0;
        apuntando = false;
        tiempoCaida = 0.f;
        estado = Estado::Jugando;
        estabaEnAgua = false;
        if (friccionActiva) sonidoFriccion.stop();
        friccionActiva = false;
        actualizarCamara();
        ventana.setTitle("Nivel " + std::to_string(indiceNivel + 1) + " | Arrastra desde la pelota para golpear");
    };
    const auto colorEn = [&](sf::Vector2f p) {
        const auto tamano = nivel().mascara.getSize();
        const auto x = std::min(static_cast<unsigned int>(std::clamp(p.x, 0.f, ancho - .01f) / ancho * tamano.x), tamano.x - 1);
        const auto y = std::min(static_cast<unsigned int>(std::clamp(p.y, 0.f, alto - .01f) / alto * tamano.y), tamano.y - 1);
        return nivel().mascara.getPixel({x, y});
    };
    const auto terrenoEn = [&](sf::Vector2f p) {
        const sf::Color c = colorEn(p);
        if (esRojo(c)) return Terreno::Hoyo;
        if (esAzul(c)) return Terreno::Agua;
        if (esAmarillo(c)) return Terreno::Arena;
        if (esMagenta(c)) return Terreno::Arbusto;
        if (esNegro(c)) return Terreno::Muro;
        return Terreno::Cesped;
    };
    const auto tocaMuro = [&](sf::Vector2f p) {
        constexpr std::array<sf::Vector2f, 9> muestras{{
            {0.f, 0.f}, {radioBola, 0.f}, {-radioBola, 0.f}, {0.f, radioBola}, {0.f, -radioBola},
            {radioBola * .7f, radioBola * .7f}, {-radioBola * .7f, radioBola * .7f},
            {radioBola * .7f, -radioBola * .7f}, {-radioBola * .7f, -radioBola * .7f}}};
        for (const auto& desplazamiento : muestras)
            if (terrenoEn(p + desplazamiento) == Terreno::Muro) return true;
        return false;
    };
    const auto botonSi = sf::FloatRect{{ancho * .34f, alto * .60f}, {ancho * .14f, alto * .14f}};
    const auto botonNo = sf::FloatRect{{ancho * .53f, alto * .60f}, {ancho * .14f, alto * .14f}};

    actualizarEscenario();
    reiniciar();
    estado = Estado::Inicio;
    ventana.setView(ventana.getDefaultView());
    ventana.setTitle("MiniGolf Insano | Presiona Enter o PLAY");

    while (ventana.isOpen()) {
        const float dt = std::min(reloj.restart().asSeconds(), .05f);
        while (const std::optional evento = ventana.pollEvent()) {
            if (evento->is<sf::Event::Closed>()) ventana.close();

            if (const auto* tecla = evento->getIf<sf::Event::KeyPressed>()) {
                if (estado == Estado::Inicio &&
                    (tecla->code == sf::Keyboard::Key::Enter || tecla->code == sf::Keyboard::Key::Space)) {
                    estado = Estado::Jugando;
                    reiniciar();
                    sonidoClick.play();
                    musicaFondo.play();
                } else if (estado == Estado::Completado) {
                    if (tecla->code == sf::Keyboard::Key::Enter || tecla->code == sf::Keyboard::Key::Space) {
                        indiceNivel = (indiceNivel + 1) % static_cast<int>(niveles.size());
                        actualizarEscenario();
                        reiniciar();
                    } else if (tecla->code == sf::Keyboard::Key::Escape || tecla->code == sf::Keyboard::Key::N) {
                        reiniciar();
                    }
                } else if (tecla->code == sf::Keyboard::Key::R) {
                    reiniciar();
                }
            }

            if (const auto* mouse = evento->getIf<sf::Event::MouseButtonPressed>()) {
                if (mouse->button != sf::Mouse::Button::Left) continue;
                if (estado == Estado::Inicio) {
                    estado = Estado::Jugando;
                    reiniciar();
                    sonidoClick.play();
                    musicaFondo.play();
                } else if (estado == Estado::Completado) {
                    ventana.setView(ventana.getDefaultView());
                    const sf::Vector2f p = ventana.mapPixelToCoords(mouse->position);
                    if (botonSi.contains(p)) {
                        indiceNivel = (indiceNivel + 1) % static_cast<int>(niveles.size());
                        actualizarEscenario();
                        reiniciar();
                        sonidoClick.play();
                    } else if (botonNo.contains(p)) {
                        reiniciar();
                        sonidoClick.play();
                    }
                } else if (estado == Estado::Jugando && longitud(velocidad) < 1.5f &&
                           longitud(ventana.mapPixelToCoords(mouse->position) - bola.getPosition()) < radioBola + 8.f) {
                    apuntando = true;
                    puntero = ventana.mapPixelToCoords(mouse->position);
                }
            }

            if (const auto* mouse = evento->getIf<sf::Event::MouseMoved>()) {
                if (apuntando) puntero = ventana.mapPixelToCoords(mouse->position);
            }

            if (const auto* mouse = evento->getIf<sf::Event::MouseButtonReleased>()) {
                if (apuntando && mouse->button == sf::Mouse::Button::Left) {
                    const sf::Vector2f fuerza = bola.getPosition() - puntero;
                    const float potencia = std::min(longitud(fuerza), potenciaMaxima);
                    if (potencia > 4.f) {
                        velocidad = fuerza * (850.f / potenciaMaxima);
                        ++golpes;
                        sonidoGolpe.play();
                    }
                    apuntando = false;
                }
            }
        }

        if (estado == Estado::Jugando) {
            const sf::Vector2f anterior = bola.getPosition();
            bola.move(velocidad * dt);
            sf::Vector2f posicion = bola.getPosition();
            if (posicion.x < radioBola || posicion.x > ancho - radioBola ||
                posicion.y < radioBola || posicion.y > alto - radioBola || tocaMuro(posicion)) {
                bola.setPosition(anterior);
                velocidad *= -.70f;
                posicion = anterior;
            }

            const Terreno terreno = terrenoEn(posicion);
            if (terreno == Terreno::Arbusto) {
                velocidad = {};
            } else {
                // Cuanto más cercano a 1, más rueda. El agua frena, pero no reinicia ni inmoviliza.
                const float rozamiento = terreno == Terreno::Agua ? .07f
                                         : terreno == Terreno::Arena ? .09f : .12f;
                velocidad *= std::pow(rozamiento, dt);
                if (longitud(velocidad) < 4.f) velocidad = {};
            }

            const bool enAgua = terreno == Terreno::Agua;
            if (enAgua && !estabaEnAgua) sonidoAgua.play();
            estabaEnAgua = enAgua;

            const bool debeSonarFriccion = longitud(velocidad) > 8.f && !enAgua && terreno != Terreno::Arbusto;
            if (debeSonarFriccion && !friccionActiva) {
                sonidoFriccion.play();
                friccionActiva = true;
            } else if (!debeSonarFriccion && friccionActiva) {
                sonidoFriccion.stop();
                friccionActiva = false;
            }

            if (terrenoEn(bola.getPosition()) == Terreno::Hoyo && longitud(velocidad) < 105.f) {
                estado = Estado::Cayendo;
                tiempoCaida = 0.f;
                velocidad = {};
                sonidoHoyo.play();
            }

            if (longitud(velocidad) > 1.5f) {
                animacionBola += dt * std::min(longitud(velocidad) / 55.f, 14.f);
                constexpr std::array<int, 4> cuadros{{375, 570, 817, 1018}};
                bola.setTextureRect(sf::IntRect({cuadros[static_cast<int>(animacionBola) % 4], 120}, {155, 145}));
            }
            actualizarCamara();
        } else if (estado == Estado::Cayendo) {
            tiempoCaida += dt;
            const float progreso = std::min(tiempoCaida / .45f, 1.f);
            bola.setPosition(bola.getPosition() + (nivel().hoyo - bola.getPosition()) * progreso);
            bola.setScale(escalaBola * (1.f - .88f * progreso));
            actualizarCamara();
            if (progreso >= 1.f) {
                estado = Estado::Completado;
                if (friccionActiva) sonidoFriccion.stop();
                friccionActiva = false;
                sonidoCompletado.play();
                ventana.setView(ventana.getDefaultView());
                ventana.setTitle("Nivel completado | Elige Si o No");
            }
        }

        ventana.clear();
        if (estado == Estado::Inicio) {
            ventana.setView(ventana.getDefaultView());
            ventana.draw(portada);
        } else {
            ventana.draw(escenario);
        }
        if (estado == Estado::Jugando || estado == Estado::Cayendo) {
            if (apuntando) {
                sf::VertexArray linea(sf::PrimitiveType::Lines, 2);
                linea[0].position = bola.getPosition();
                linea[1].position = puntero;
                linea[0].color = sf::Color(255, 235, 90);
                linea[1].color = sf::Color(255, 235, 90);
                ventana.draw(linea);
            }
            ventana.draw(bola);
        } else if (estado == Estado::Completado) {
            ventana.setView(ventana.getDefaultView());
            sf::RectangleShape sombra({ancho, alto});
            sombra.setFillColor(sf::Color(0, 0, 0, 135));
            ventana.draw(sombra);
            ventana.draw(cartelCompletado);
        }
        ventana.display();
    }
}
