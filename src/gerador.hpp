#pragma once
#include <Geode/Geode.hpp>
#include <algorithm>
#include <cmath>
#include <random>
#include <set>
#include <utility>
#include <string>
#include <vector>

// Gera objetos no formato de string do level. y=15 e a primeira celula do chao.
struct Gerador {
    std::string out;
    int total = 0;
    float x = 300.f;
    bool noAr = false;
    std::mt19937 rng{ std::random_device{}() };

    int sorteio(int a, int b) { return std::uniform_int_distribution<int>(a, b)(rng); }

    void obj(int id, float px, float py, std::string const& extra = "") {
        out += fmt::format("1,{},2,{:.1f},3,{:.1f}{};", id, px, py, extra);
        total++;
    }
    void bloco(float px, float py) { obj(1, px, py); }
    void espinho(float px, float py = 15.f, bool teto = false) { obj(8, px, py, teto ? ",5,1" : ""); }
    void portal(int id, float px, float py) { obj(id, px, py, ",13,1"); }

    void coluna(float cx, float baixo, float cima) {
        for (int k = 0; k < 3; k++) {
            if (baixo - 15 - k * 30 >= -15) bloco(cx, baixo - 15 - k * 30);
            if (cima + 15 + k * 30 <= 315) bloco(cx, cima + 15 + k * 30);
        }
    }

    // portais de velocidade e modo, com funil se o player estiver voando
    void iniciar(int modo, int velocidade) {
        float py = noAr ? 150.f : 45.f;
        if (noAr) for (int i = 0; i < 6; i++) coluna(x + i * 30, 105, 195);
        portal(velocidade, x, py);
        portal(modo, x + 90, py);
        x += 360;
    }

    int velocidade(int dif) { return dif == 0 ? 201 : (dif == 1 ? 202 : 203); }

    void serra(int id, float px, float py) { obj(id, px, py); }
    void fileira(int n, float y = 15.f, int de = 0) {
        for (int j = de; j < de + n; j++) espinho(x + j * 30, y);
    }
    void plataforma(int de, int n, float y) {
        for (int j = de; j < de + n; j++) bloco(x + j * 30, y);
    }

    // 14 padroes diferentes; cada um aparece no maximo uma vez por trecho
    void padrao(int p, int dif) {
        int folga = 7 + (2 - dif);
        int maxEsp = dif == 0 ? 2 : 3;
        switch (p) {
            case 0: { int n = sorteio(1, maxEsp); fileira(n); x += 30 * (n + folga); break; }
            case 1: { fileira(1); fileira(maxEsp, 15, 7 + (2 - dif)); x += 30 * (maxEsp + 7 + (2 - dif) + folga); break; }
            case 2: { obj(35, x, 3); fileira(3 + dif, 15, 2); x += 30 * (7 + dif + folga); break; }
            case 3: { obj(140, x, 3); fileira(2, 15, 1); x += 30 * (3 + folga); break; }
            case 4: { plataforma(0, 4, 15); fileira(1 + (dif > 0), 15, 4); x += 30 * (6 + folga); break; }
            case 5: { // escada subindo
                for (int h = 1; h <= 3; h++) {
                    plataforma((h - 1) * 5, 3, h * 30 - 15);
                    if (h > 1) fileira(3, 15, (h - 1) * 5);
                    if (h < 3) fileira(2, 15, (h - 1) * 5 + 3);
                }
                x += 30 * (13 + folga); break;
            }
            case 6: { serra(89, x, 0); serra(89, x + 30 * folga, 0); x += 30 * (folga * 2); break; }
            case 7: { plataforma(0, 14, 15); espinho(x + 8 * 30, 45); x += 30 * (14 + folga); break; }
            case 8: { // anel no meio de um fosso
                if (dif == 0) { obj(35, x, 3); fileira(3, 15, 2); }
                else { fileira(5); obj(36, x + 75, 75); }
                x += 30 * (9 + folga); break;
            }
            case 9: { // pilares sobre espinhos
                int periodo = dif == 2 ? 6 : 5;
                for (int i = 0; i < 4; i++) {
                    plataforma(i * periodo, 2, 15);
                    if (i < 3) fileira(periodo - 2, 15, i * periodo + 2);
                }
                x += 30 * (3 * periodo + 2 + folga); break;
            }
            case 10: { fileira(1); serra(98, x, 135); fileira(2, 15, folga); serra(98, x + 30 * folga + 15, 150);
                x += 30 * (folga * 2 + 2); break; }
            case 11: { obj(35, x, 3); fileira(3, 15, 2); obj(35, x + 360, 3); fileira(3, 15, 14);
                x += 30 * (19 + folga); break; }
            case 12: { // escada descendo
                plataforma(0, 3, 15);
                plataforma(5, 3, 45); fileira(2, 15, 3);
                plataforma(10, 4, 15); fileira(2, 15, 8);
                x += 30 * (14 + folga); break;
            }
            default: { serra(98, x, 6); fileira(1, 15, folga); serra(89, x + 60 * folga, 0);
                x += 30 * (folga * 3); break; }
        }
    }

    void cube(int dif) {
        iniciar(12, velocidade(dif));
        noAr = false;
        std::vector<int> saco = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13 };
        std::shuffle(saco.begin(), saco.end(), rng);
        for (int i = 0; i < 10; i++) padrao(saco[i], dif);
        x += 240;
    }

    void ship(int dif) {
        iniciar(13, velocidade(dif));
        noAr = true;
        float alvo = dif == 0 ? 130.f : (dif == 1 ? 95.f : 70.f);
        int c = 150, d = 15, n = 80, estilo = 0;
        for (int i = 0; i < n; i++) {
            float gap = 150 - (150 - alvo) * std::min(1.f, i / 40.f);
            if (i % 12 == 0) estilo = (estilo + sorteio(1, 3)) % 4;
            // 0 reto, 1 curva longa, 2 zigue-zague, 3 degraus
            if (estilo == 0) d = 0;
            else if (estilo == 1) { if (d == 0 || i % 12 == 0) d = c > 150 ? -15 : 15; }
            else if (estilo == 2) { if (i % 3 == 0) d = d > 0 ? -15 : 15; }
            else d = i % 4 == 0 ? (sorteio(0, 1) ? 30 : -30) : 0;
            if (i < 8) d = 0;
            else if (i > n - 14) d = c == 150 ? 0 : (c < 150 ? 15 : -15);
            else if (c + d < 105 || c + d > 195) d = -d;
            if (c + d < 105 || c + d > 195) d = 0;
            c += d;
            coluna(x, c - gap / 2, c + gap / 2);
            if (i > 10 && i < n - 14 && i % 7 == 0) {
                int lado = sorteio(0, 1) ? 1 : -1;
                serra(98, x, c + lado * (gap / 2));
            }
            x += 30;
        }
    }

    // wave com paredes retas de 45 graus (rampas)
    void wave(int dif) {
        iniciar(660, velocidade(dif));
        noAr = true;
        int m = dif == 0 ? 55 : (dif == 1 ? 40 : 28);
        int y = 150, feito = 0, d = 1;
        auto reto = [&](int n) {
            for (int i = 0; i < n; i++) {
                bloco(x, 150 - m - 15);
                bloco(x, 150 + m + 15);
                x += 30;
            }
        };
        auto passo = [&](int dir) {
            int meio = y + 15 * dir;
            obj(289, x, meio - m, dir > 0 ? "" : ",4,1");
            obj(289, x, meio + m, dir > 0 ? ",4,1,5,1" : ",5,1");
            y += 30 * dir;
            x += 30;
            feito++;
        };
        reto(7);
        while (feito < 90) {
            int estilo = sorteio(0, 3);
            if (estilo == 0) { reto(sorteio(2, 4)); feito += 3; }
            int vezes = estilo == 1 ? 6 : 1;
            for (int v = 0; v < vezes; v++) {
                int n = estilo == 1 ? 1 : (estilo == 2 ? 4 : sorteio(1, 3));
                for (int i = 0; i < n && y + 30 * d >= 90 && y + 30 * d <= 210; i++) passo(d);
                d = -d;
            }
        }
        while (y != 150) passo(y < 150 ? 1 : -1);
        reto(7);
    }

    // ball (47) e spider (1331): alterna chao e teto, termina no chao
    void gravidade(int modo, int dif) {
        iniciar(modo, velocidade(std::min(dif, 1)));
        noAr = false;
        float inicio = x - 240;
        bool teto = false;
        for (int i = 0; i < 16; i++) {
            x += 30 * (sorteio(6, 8) + (2 - dif));
            int n = sorteio(1, dif == 0 ? 2 : 3);
            if (sorteio(0, 3) == 0) {
                serra(89, x + 15, teto ? 180.f : 0.f);
                n = 2;
            } else {
                for (int j = 0; j < n; j++) espinho(x + j * 30, teto ? 165.f : 15.f, teto);
            }
            x += 30 * n;
            teto = !teto;
        }
        x += 300;
        for (float cx = inicio; cx < x; cx += 30) {
            bloco(cx, 195);
            bloco(cx, 225);
        }
    }

    void ufo(int dif) {
        iniciar(111, velocidade(std::min(dif, 1)));
        noAr = true;
        int c = 150;
        x += 120;
        for (int i = 0; i < 12; i++) {
            c = i == 11 ? 150 : std::clamp(c + sorteio(-3, 3) * 15, 105, 195);
            float meia = dif == 0 ? 70.f : (dif == 1 ? 55.f : 46.f);
            for (int j = 0; j < 2; j++) coluna(x + j * 30, c - meia, c + meia);
            if (sorteio(0, 2) == 0) serra(98, x + 150, sorteio(0, 1) ? 20.f : 280.f);
            x += 30 * sorteio(8, 10);
        }
        x += 120;
    }

    void robot(int dif) {
        iniciar(745, 201);
        noAr = false;
        for (int i = 0; i < 14; i++) {
            int tipo = i % 4;
            int n = sorteio(1, 2 + dif);
            if (tipo == 1) { serra(89, x, 0); n = 1; }
            else if (tipo == 2) { plataforma(0, 3, 15); fileira(n, 15, 3); n += 3; }
            else if (tipo == 3) { obj(35, x, 3); fileira(2 + dif, 15, 2); n = 5 + dif; }
            else fileira(n);
            x += 30 * (n + sorteio(7, 9));
        }
        x += 240;
    }

    // 0 cube, 1 ship, 2 wave, 3 ball, 4 spider, 5 ufo, 6 robot, 7 level completo
    void construir(int modo, int dif) {
        switch (modo) {
            case 0: cube(dif); break;
            case 1: ship(dif); break;
            case 2: wave(dif); break;
            case 3: gravidade(47, dif); break;
            case 4: gravidade(1331, dif); break;
            case 5: ufo(dif); break;
            case 6: robot(dif); break;
            default: {
                std::vector<int> ordem = { 0, 1, 2, 3, 4, 5, 6 };
                std::shuffle(ordem.begin(), ordem.end(), rng);
                for (int m : ordem) construir(m, dif);
            }
        }
    }

    // repete os modos pedidos ate chegar perto da duracao (a ultima secao termina inteira)
    void layout(std::vector<int> modos, int dif, int segundos) {
        if (modos.empty()) modos = { 0, 1, 3, 2, 5, 4, 6 };
        float porSegundo = dif == 0 ? 311.f : (dif == 1 ? 387.f : 468.f);
        float fim = x + segundos * porSegundo;
        for (size_t i = 0; x < fim; i++) construir(modos[i % modos.size()], dif);
    }

    // ---------- decoracao ----------
    // z: -3 fundo, 5 na frente do bloco
    void forma(float px, float py, int canal, float w, float h, int z = -3, int rot = 0, int ordem = 0) {
        obj(211, px, py, fmt::format(",21,{},128,{:.3f},129,{:.3f},121,1,24,{},25,{},6,{}",
            canal, w / 30.f, h / 30.f, z, ordem, rot));
    }
    void engrenagem(float px, float py, int canal, float escala) {
        obj(88, px, py, fmt::format(",21,{},32,{:.2f},121,1,24,-3", canal, escala));
    }

    // cores de cada tema: destaque, brilho, fundo das formas, interior do bloco, ceu, chao
    static constexpr int PALETA[5][6][3] = {
        { { 255, 45, 20 },  { 255, 180, 30 },  { 95, 8, 8 },    { 30, 3, 3 },   { 55, 6, 6 },   { 90, 12, 5 } },
        { { 130, 90, 210 }, { 210, 200, 255 }, { 34, 28, 56 },  { 8, 6, 14 },   { 16, 13, 28 }, { 24, 18, 42 } },
        { { 255, 40, 200 }, { 40, 230, 255 },  { 85, 30, 150 }, { 22, 6, 48 },  { 38, 10, 78 }, { 60, 15, 120 } },
        { { 120, 220, 255 },{ 240, 252, 255 }, { 45, 105, 170 },{ 12, 40, 80 }, { 20, 65, 120 },{ 35, 95, 160 } },
        { { 30, 255, 160 }, { 220, 255, 240 }, { 18, 80, 80 },  { 4, 18, 22 },  { 8, 32, 40 },  { 10, 55, 60 } },
    };
    static int canalBase(int tema) { return 11 + tema * 4; }

    // tema: 0 hell, 1 dark, 2 neon, 3 gelo, 4 tech
    void decorar(int tema, std::vector<cocos2d::CCPoint> const& blocos, float minX, float maxX) {
        int destaque = canalBase(tema), brilho = destaque + 1, fundo = destaque + 2, dentro = destaque + 3;

        std::set<std::pair<int, int>> ocupado;
        for (auto const& b : blocos) ocupado.insert({ int(std::lround(b.x)), int(std::lround(b.y)) });
        auto tem = [&](float px, float py) {
            return ocupado.count({ int(std::lround(px)), int(std::lround(py)) }) > 0;
        };

        // blocos: interior escuro, borda so no lado exposto e detalhe do tema
        for (auto const& b : blocos) {
            forma(b.x, b.y, dentro, 30, 30, 5, 0, 1);
            bool cima = !tem(b.x, b.y + 30), baixo = !tem(b.x, b.y - 30);
            bool esq = !tem(b.x - 30, b.y), dir = !tem(b.x + 30, b.y);
            if (cima) { forma(b.x, b.y + 13.5f, destaque, 30, 3, 5, 0, 3); forma(b.x, b.y + 9, fundo, 30, 4, 5, 0, 2); }
            if (baixo) { forma(b.x, b.y - 13.5f, destaque, 30, 3, 5, 0, 3); forma(b.x, b.y - 9, fundo, 30, 4, 5, 0, 2); }
            if (esq) forma(b.x - 13.5f, b.y, destaque, 3, 30, 5, 0, 3);
            if (dir) forma(b.x + 13.5f, b.y, destaque, 3, 30, 5, 0, 3);
            int v = sorteio(0, 3);
            if (tema == 0) {
                if (v == 0) { forma(b.x - 4, b.y + 3, destaque, 14, 2, 5, 45, 4); forma(b.x + 4, b.y - 3, brilho, 12, 2, 5, -45, 4); }
                if (cima) forma(b.x + sorteio(-8, 8), b.y + 15, brilho, 7, 7, 5, 45, 4);
            } else if (tema == 1) {
                if (v < 2) forma(b.x, b.y, fundo, 14, 14, 5, 0, 4);
                if (v == 0) forma(b.x, b.y, destaque, 5, 5, 5, 45, 5);
            } else if (tema == 2) {
                forma(b.x, b.y, fundo, 14, 14, 5, 45, 4);
                forma(b.x, b.y, v % 2 ? brilho : destaque, 6, 6, 5, 45, 5);
            } else if (tema == 3) {
                forma(b.x - 5, b.y + 5, fundo, 14, 2, 5, 45, 4);
                if (v == 0) forma(b.x + 6, b.y - 5, brilho, 4, 4, 5, 45, 5);
                if (baixo) forma(b.x + sorteio(-8, 8), b.y - 18, destaque, 6, 6, 5, 45, 4);
            } else {
                forma(b.x, b.y, fundo, 18, 2, 5, v % 2 ? 0 : 90, 4);
                forma(b.x + (v - 1) * 5, b.y, destaque, 4, 4, 5, 0, 5);
            }
        }

        int n = 0;
        for (float bx = minX; bx <= maxX + 150; bx += 180, n++) {
            int variante = (n + sorteio(0, 1)) % 3;
            // faixa no topo
            forma(bx + 90, 322, fundo, 180, 8, -3);
            forma(bx + 90, 316, destaque, 180, 2, -3, 0, 1);
            if (tema == 0) {
                int h = sorteio(4, 8);
                for (int i = 0; i < h; i++) forma(bx + 40, 312 - i * 12, fundo, 44 - i * 5, 12);
                for (int f = 0; f < 6; f++) {
                    int t = sorteio(22, 60);
                    forma(bx + f * 30, 0, fundo, t * 0.8f, t * 0.8f, -3, 45, 1);
                    forma(bx + f * 30, 0, destaque, t * 0.45f, t * 0.45f, -3, 45, 2);
                    forma(bx + f * 30, 0, brilho, t * 0.2f, t * 0.2f, -3, 45, 3);
                }
                if (variante == 0) engrenagem(bx + 120, 220, fundo, 1.6f);
                if (variante == 1) for (int i = 0; i < 9; i++) forma(bx + 120, 305 - i * 14, fundo, 7, 11);
                for (int i = 0; i < 5; i++) forma(bx + sorteio(0, 180), sorteio(60, 260), destaque, 4, 4, -3, 45);
            } else if (tema == 1) {
                for (int t = 0; t < 2; t++) {
                    int h = sorteio(60, 170), px = int(bx) + 40 + t * 80;
                    forma(px, h / 2.f, fundo, 52, h);
                    forma(px, h, fundo, 36, 36, -3, 45);
                    for (int i = 18; i < h - 14; i += 26)
                        if (sorteio(0, 1)) forma(px, i, destaque, 8, 12, -3, 0, 1);
                }
                if (variante == 0) { forma(bx + 90, 255, brilho, 30, 30); forma(bx + 90, 255, brilho, 30, 30, -3, 45); }
                if (variante == 1) engrenagem(bx + 100, 240, fundo, 1.8f);
                for (int i = 0; i < 6; i++) forma(bx + sorteio(0, 180), sorteio(190, 300), brilho, 3, 3, -3, 45);
            } else if (tema == 2) {
                for (int c = 0; c < 8; c++) {
                    int h = sorteio(1, 8);
                    for (int i = 0; i < h; i++) forma(bx + c * 22, 8 + i * 12, i < 3 ? fundo : (i < 6 ? destaque : brilho), 16, 8);
                }
                float cy = sorteio(200, 260);
                if (variante < 2) {
                    int rot = variante ? 45 : 0;
                    forma(bx + 90, cy, destaque, 62, 62, -3, rot, 1);
                    forma(bx + 90, cy, dentro, 54, 54, -3, rot, 2);
                    forma(bx + 90, cy, brilho, 26, 26, -3, rot + 45, 3);
                    forma(bx + 90, cy, dentro, 18, 18, -3, rot + 45, 4);
                } else engrenagem(bx + 90, cy, destaque, 1.2f);
            } else if (tema == 3) {
                for (int c = 0; c < 5; c++) {
                    int h = sorteio(30, 130);
                    forma(bx + c * 36, h / 2.f, fundo, 22, h);
                    forma(bx + c * 36, h, fundo, 15.5f, 15.5f, -3, 45);
                    forma(bx + c * 36 - 5, h / 2.f, destaque, 4, h * 0.8f, -3, 0, 1);
                }
                if (variante == 0)
                    for (int a = 0; a < 4; a++) forma(bx + 90, 240, destaque, 56, 3, -3, a * 45);
                for (int i = 0; i < 12; i++) forma(bx + sorteio(0, 180), sorteio(130, 305), brilho, 4, 4, -3, 45);
            } else {
                float cx = bx, cy = sorteio(110, 270);
                for (int i = 0; i < 4; i++) {
                    int l = sorteio(25, 45), h = (cy > 200 ? -1 : 1) * sorteio(15, 40);
                    forma(cx + l / 2.f, cy, destaque, l, 2);
                    cx += l;
                    forma(cx, cy + h / 2.f, destaque, 2, std::abs(h));
                    cy += h;
                    forma(cx, cy, brilho, 7, 7, -3, 45, 1);
                }
                forma(bx, 165, fundo, 2, 330);
                forma(bx + 90, 80, fundo, 180, 2);
                if (variante == 0) engrenagem(bx + 90, 60, fundo, 1.5f);
                if (variante == 1)
                    for (int i = 0; i < 4; i++) forma(bx + 60 + i * 18, 40, i % 2 ? fundo : destaque, 12, 50);
            }
        }
    }
};
