#pragma once
#include <algorithm>
#include <cctype>
#include <string>
#include <vector>

// Entende um pedido escrito, sem internet. -1 / vazio = nao foi dito.
struct Pedido {
    std::vector<int> modos;  // 0 cube, 1 ship, 2 wave, 3 ball, 4 spider, 5 ufo, 6 robot
    int dificuldade = -1;    // 0 Easy ... 5 Demon
    int segundos = -1;
};

inline Pedido lerPedido(std::string t) {
    for (auto& c : t) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    std::vector<std::string> palavras(1);
    for (char c : t) {
        bool digito = std::isdigit(static_cast<unsigned char>(c));
        bool letra = std::isalpha(static_cast<unsigned char>(c)) || (c & 0x80);
        auto& atual = palavras.back();
        // separa em espacos, pontuacao e na troca entre numero e letra ("30s")
        if (!digito && !letra) { if (!atual.empty()) palavras.push_back(""); continue; }
        if (!atual.empty() && bool(std::isdigit(static_cast<unsigned char>(atual.back()))) != digito)
            palavras.push_back("");
        palavras.back() += c;
    }

    Pedido p;
    auto tem = [](std::string const& w, std::initializer_list<char const*> lista) {
        for (auto s : lista) if (w == s) return true;
        return false;
    };
    for (size_t i = 0; i < palavras.size(); i++) {
        auto const& w = palavras[i];
        if (w.empty()) continue;
        int modo = -1;
        if (tem(w, { "cube", "cubo" })) modo = 0;
        else if (tem(w, { "ship", "nave" })) modo = 1;
        else if (tem(w, { "wave" })) modo = 2;
        else if (tem(w, { "ball", "bola" })) modo = 3;
        else if (tem(w, { "spider", "aranha" })) modo = 4;
        else if (tem(w, { "ufo", "ovni" })) modo = 5;
        else if (tem(w, { "robot", "robô", "robo" })) modo = 6;
        if (modo >= 0 && std::find(p.modos.begin(), p.modos.end(), modo) == p.modos.end())
            p.modos.push_back(modo);

        if (tem(w, { "easy", "facil", "fácil" })) p.dificuldade = 0;
        else if (tem(w, { "normal", "medio", "médio" })) p.dificuldade = 1;
        else if (tem(w, { "hard", "dificil", "difícil" })) p.dificuldade = 2;
        else if (w == "harder") p.dificuldade = 3;
        else if (w == "insane") p.dificuldade = 4;
        else if (w == "demon") p.dificuldade = 5;

        if (w.size() <= 4 && std::isdigit(static_cast<unsigned char>(w[0])) && i + 1 < palavras.size()) {
            auto const& u = palavras[i + 1];
            int n = std::stoi(w);
            if (tem(u, { "s", "seg", "segs", "segundo", "segundos", "sec", "seconds" })) p.segundos = n;
            else if (tem(u, { "m", "min", "mins", "minuto", "minutos" })) p.segundos = n * 60;
        }
    }
    if (p.segundos >= 0) p.segundos = std::clamp(p.segundos, 10, 120);
    return p;
}
