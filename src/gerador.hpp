#pragma once
#include <Geode/Geode.hpp>
#include <algorithm>
#include <random>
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

    void cube(int dif) {
        iniciar(12, velocidade(dif));
        noAr = false;
        for (int i = 0; i < 14; i++) {
            int tipo = sorteio(0, 3);
            if (tipo == 0) {
                obj(35, x, 3);
                for (int j = 2; j < 4 + dif; j++) espinho(x + j * 30);
                x += 390;
            } else if (tipo == 1) {
                for (int j = 0; j < 4; j++) bloco(x + j * 30, 15);
                for (int j = 4; j < 5 + (dif > 0); j++) espinho(x + j * 30);
                x += 420;
            } else {
                int n = sorteio(1, dif == 0 ? 2 : 3);
                for (int j = 0; j < n; j++) espinho(x + j * 30);
                x += 30 * (sorteio(8, 10) + (2 - dif));
            }
        }
        x += 240;
    }

    void ship(int dif) {
        iniciar(13, velocidade(dif));
        noAr = true;
        float alvo = dif == 0 ? 130.f : (dif == 1 ? 95.f : 70.f);
        int c = 150, d = 15, n = 80;
        for (int i = 0; i < n; i++) {
            float gap = 150 - (150 - alvo) * std::min(1.f, i / 40.f);
            if (i % 6 == 0) d = sorteio(0, 1) ? 15 : -15;
            if (i < 8) d = 0;
            else if (i > n - 14) d = c == 150 ? 0 : (c < 150 ? 15 : -15);
            else if (c + d < 105 || c + d > 195) d = -d;
            c += d;
            coluna(x, c - gap / 2, c + gap / 2);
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
            int n = sorteio(1, 3);
            for (int i = 0; i < n && y + 30 * d >= 90 && y + 30 * d <= 210; i++) passo(d);
            d = -d;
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
            for (int j = 0; j < n; j++) espinho(x + j * 30, teto ? 165.f : 15.f, teto);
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
            x += 270;
        }
        x += 120;
    }

    void robot(int dif) {
        iniciar(745, 201);
        noAr = false;
        for (int i = 0; i < 14; i++) {
            int n = sorteio(1, 2 + dif);
            for (int j = 0; j < n; j++) espinho(x + j * 30);
            x += 30 * (n + sorteio(6, 8));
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

    // ---------- decoracao ----------
    void forma(float px, float py, int canal, float w, float h, int z = -3, int rot = 0) {
        obj(211, px, py, fmt::format(",21,{},128,{:.3f},129,{:.3f},121,1,24,{},6,{}",
            canal, w / 30.f, h / 30.f, z, rot));
    }
    void cor(float px, int canal, int r, int g, int b) {
        obj(899, px, 375, fmt::format(",7,{},8,{},9,{},10,0.5,23,{},35,1", r, g, b, canal));
    }

    // tema: 0 hell, 1 dark, 2 neon, 3 gelo, 4 tech
    void decorar(int tema, std::vector<cocos2d::CCPoint> const& blocos, float minX, float maxX) {
        static int const paleta[5][4][3] = {
            { { 45, 4, 4 },   { 255, 60, 20 },   { 255, 170, 30 },  { 110, 10, 10 } },
            { { 8, 8, 14 },   { 120, 110, 160 }, { 220, 220, 240 }, { 35, 30, 55 } },
            { { 25, 6, 55 },  { 255, 70, 200 },  { 80, 190, 255 },  { 80, 30, 140 } },
            { { 10, 40, 75 }, { 170, 235, 255 }, { 255, 255, 255 }, { 40, 100, 160 } },
            { { 6, 20, 28 },  { 40, 255, 170 },  { 190, 210, 220 }, { 20, 70, 80 } },
        };
        auto const& p = paleta[tema];
        cor(minX, 1000, p[0][0], p[0][1], p[0][2]);
        cor(minX, 1001, p[3][0], p[3][1], p[3][2]);
        for (int i = 1; i <= 3; i++) cor(minX, 10 + i, p[i][0], p[i][1], p[i][2]);

        // contorno e detalhe nos blocos
        for (auto const& b : blocos) {
            forma(b.x, b.y + 13.5f, 11, 30, 3, 1);
            forma(b.x, b.y - 13.5f, 11, 30, 3, 1);
            forma(b.x, b.y, tema == 1 ? 13 : 12, 8, 8, 1, 45);
        }

        for (float bx = minX; bx <= maxX + 150; bx += 150) {
            if (tema == 0) {
                // estalactites, chamas e correntes
                int h = sorteio(3, 7);
                for (int i = 0; i < h; i++) forma(bx + 40, 320 - i * 12, 13, 40 - i * 5, 12, -5);
                for (int f = 0; f < 4; f++) {
                    int t = sorteio(20, 55);
                    forma(bx + f * 28, 5, 11, t * 0.6f, t * 0.6f, -4, 45);
                    forma(bx + f * 28, 5, 12, t * 0.3f, t * 0.3f, -3, 45);
                }
                for (int i = 0; i < sorteio(4, 9); i++) forma(bx + 110, 300 - i * 14, 13, 6, 11, -5);
            } else if (tema == 1) {
                // torres com janelas e lua
                int h = sorteio(60, 190);
                forma(bx + 50, h / 2.f, 13, 55, h, -5);
                for (int i = 20; i < h - 10; i += 28) forma(bx + 50, i, 11, 8, 12, -4);
                forma(bx + 50, h + 6, 13, 30, 30, -5, 45);
                if (sorteio(0, 4) == 0) forma(bx + 110, 260, 12, 34, 34, -4, 45);
            } else if (tema == 2) {
                // equalizador e molduras
                for (int c = 0; c < 6; c++)
                    for (int i = 0; i < sorteio(1, 7); i++)
                        forma(bx + c * 14, 8 + i * 11, i < 4 ? 11 : 12, 11, 8, -5);
                forma(bx + 80, 235, 11, 44, 44, -5, 45);
                forma(bx + 80, 235, 13, 34, 34, -4, 45);
                forma(bx + 80, 235, 12, 10, 10, -3, 45);
            } else if (tema == 3) {
                // cristais e neve
                for (int c = 0; c < 3; c++) {
                    int h = sorteio(30, 110);
                    forma(bx + c * 40, h / 2.f, 13, 16, h, -5);
                    forma(bx + c * 40, h, 11, 11, 11, -4, 45);
                }
                for (int i = 0; i < 8; i++)
                    forma(bx + sorteio(0, 150), sorteio(90, 310), 12, 4, 4, -4, 45);
            } else {
                // circuitos
                float cx = bx, cy = sorteio(120, 270);
                for (int i = 0; i < 3; i++) {
                    int l = sorteio(25, 55), h = sorteio(0, 1) ? 30 : -30;
                    forma(cx + l / 2.f, cy, 11, l, 2, -4);
                    cx += l;
                    forma(cx, cy + h / 2.f, 11, 2, 30, -4);
                    cy += h;
                    forma(cx, cy, 12, 7, 7, -3, 45);
                }
                forma(bx, 165, 13, 1, 330, -6);
                forma(bx + 75, 90, 13, 150, 1, -6);
            }
        }
    }
};
