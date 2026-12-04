#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/ui/TextInput.hpp>
#include <Geode/utils/web.hpp>
#include <Geode/utils/async.hpp>
#include <functional>
#include "gerador.hpp"

using namespace geode::prelude;

static void aviso(std::string const& texto) {
    FLAlertLayer::create("Editor IA", texto, "OK")->show();
}

class EscolhaPopup : public Popup {
protected:
    std::function<void(int)> m_escolher;

    bool init(std::string const& titulo, std::vector<std::string> const& nomes, std::function<void(int)> f) {
        if (!Popup::init(380.f, 230.f)) return false;
        m_escolher = std::move(f);
        this->setTitle(titulo.c_str());
        auto size = m_mainLayer->getContentSize();
        auto menu = CCMenu::create();
        menu->setPosition({ 0.f, 0.f });
        for (int i = 0; i < static_cast<int>(nomes.size()); i++) {
            auto botao = CCMenuItemSpriteExtra::create(
                ButtonSprite::create(nomes[i].c_str()), this, menu_selector(EscolhaPopup::onEscolha));
            botao->setTag(i);
            botao->setPosition({ size.width * (i % 2 ? 0.72f : 0.28f), size.height - 65.f - (i / 2) * 42.f });
            menu->addChild(botao);
        }
        m_mainLayer->addChild(menu);
        return true;
    }

    void onEscolha(CCObject* sender) {
        int i = static_cast<CCNode*>(sender)->getTag();
        auto f = m_escolher;
        this->onClose(nullptr);
        f(i);
    }

public:
    static EscolhaPopup* create(std::string const& titulo, std::vector<std::string> const& nomes, std::function<void(int)> f) {
        auto popup = new EscolhaPopup;
        if (popup->init(titulo, nomes, std::move(f))) {
            popup->autorelease();
            return popup;
        }
        delete popup;
        return nullptr;
    }
};

class PedidoPopup : public Popup {
protected:
    TextInput* m_input = nullptr;
    std::function<void(std::string)> m_enviar;

    bool init(std::function<void(std::string)> enviar) {
        if (!Popup::init(360.f, 160.f)) return false;
        m_enviar = std::move(enviar);
        this->setTitle("O que a IA deve fazer?");
        auto size = m_mainLayer->getContentSize();
        m_input = TextInput::create(320.f, "ex: wave dificil com tema hell");
        m_input->setCommonFilter(CommonFilter::Any);
        m_input->setMaxCharCount(200);
        m_input->setPosition({ size.width / 2, 90.f });
        m_mainLayer->addChild(m_input);
        auto menu = CCMenu::create();
        menu->addChild(CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Enviar"), this, menu_selector(PedidoPopup::onEnviar)));
        menu->setPosition({ size.width / 2, 35.f });
        m_mainLayer->addChild(menu);
        return true;
    }

    void onEnviar(CCObject*) {
        std::string texto = m_input->getString();
        if (texto.empty()) return;
        auto enviar = m_enviar;
        this->onClose(nullptr);
        enviar(texto);
    }

public:
    static PedidoPopup* create(std::function<void(std::string)> enviar) {
        auto popup = new PedidoPopup;
        if (popup->init(std::move(enviar))) {
            popup->autorelease();
            return popup;
        }
        delete popup;
        return nullptr;
    }
};

class $modify(IAEditorUI, EditorUI) {
    struct Fields {
        async::TaskHolder<web::WebResponse> pedido;
        bool ocupado = false;
    };

    bool init(LevelEditorLayer* layer) {
        if (!EditorUI::init(layer)) return false;
        auto menu = CCMenu::create();
        menu->addChild(CCMenuItemSpriteExtra::create(
            ButtonSprite::create("IA"), this, menu_selector(IAEditorUI::onIA)));
        auto win = CCDirector::get()->getWinSize();
        menu->setPosition({ 90.f, win.height - 60.f });
        menu->setID("ia-menu"_spr);
        this->addChild(menu, 100);
        return true;
    }

    void onIA(CCObject*) {
        Ref<EditorUI> self = this;
        EscolhaPopup::create("Editor IA", { "Auto Build", "Auto Deco", "Pedir a IA" }, [self](int i) {
            auto ui = static_cast<IAEditorUI*>(self.data());
            if (i == 0) ui->menuBuild();
            else if (i == 1) ui->menuDeco();
            else ui->menuPedido();
        })->show();
    }

    void menuBuild() {
        Ref<EditorUI> self = this;
        EscolhaPopup::create("Auto Build",
            { "Cube", "Ship", "Wave", "Ball", "Spider", "UFO", "Robot", "Completo" },
            [self](int modo) {
                EscolhaPopup::create("Dificuldade", { "Facil", "Medio", "Dificil" }, [self, modo](int dif) {
                    static_cast<IAEditorUI*>(self.data())->construir(modo, dif);
                })->show();
            })->show();
    }

    void menuDeco() {
        Ref<EditorUI> self = this;
        EscolhaPopup::create("Auto Deco", { "Hell", "Dark", "Neon", "Gelo", "Tech" }, [self](int tema) {
            static_cast<IAEditorUI*>(self.data())->decorar(tema);
        })->show();
    }

    void menuPedido() {
        if (m_fields->ocupado) return aviso("Aguarde a resposta anterior.");
        if (Mod::get()->getSettingValue<std::string>("gemini-key").empty())
            return aviso("Coloque a chave do Gemini nas configuracoes do mod.");
        Ref<EditorUI> self = this;
        PedidoPopup::create([self](std::string texto) {
            static_cast<IAEditorUI*>(self.data())->enviar(texto);
        })->show();
    }

    float fimDoLevel() {
        float fim = 0.f;
        if (m_editorLayer->m_objects)
            for (auto obj : CCArrayExt<GameObject*>(m_editorLayer->m_objects))
                fim = std::max(fim, obj->getPositionX());
        return fim;
    }

    void colocar(Gerador const& g) {
        if (g.total == 0) return;
        m_editorLayer->createObjectsFromString(g.out, false, true);
        Notification::create(fmt::format("{} objetos criados", g.total), NotificationIcon::Success)->show();
    }

    // grava as cores direto no level, assim aparecem ja no editor
    void definirCor(int canal, int const (&rgb)[3]) {
        auto acao = m_editorLayer->m_effectManager->getColorAction(canal);
        if (!acao) return;
        ccColor3B cor = ccc3(rgb[0], rgb[1], rgb[2]);
        acao->m_color = cor;
        acao->m_fromColor = cor;
        acao->m_toColor = cor;
    }

    // constroi depois do ultimo objeto do level
    void construir(int modo, int dif) {
        Gerador g;
        g.x = std::max(300.f, std::floor(this->fimDoLevel() / 30.f) * 30.f + 315.f);
        g.construir(modo, dif);
        this->colocar(g);
    }

    // decora a selecao; sem selecao, decora o level todo
    void decorar(int tema) {
        auto sel = this->getSelectedObjects();
        CCArray* alvo = (sel && sel->count() > 0) ? sel : m_editorLayer->m_objects;
        if (!alvo || alvo->count() == 0) return aviso("Construa algo antes de decorar.");
        std::vector<CCPoint> blocos;
        float minX = 1e9f, maxX = 0.f;
        for (auto obj : CCArrayExt<GameObject*>(alvo)) {
            auto p = obj->getPosition();
            minX = std::min(minX, p.x);
            maxX = std::max(maxX, p.x);
            if (obj->m_objectID == 1 && blocos.size() < 1500) blocos.push_back({ p.x, p.y - 90.f });
        }
        int base = Gerador::canalBase(tema);
        for (int i = 0; i < 4; i++) this->definirCor(base + i, Gerador::PALETA[tema][i]);
        this->definirCor(1000, Gerador::PALETA[tema][4]);
        this->definirCor(1001, Gerador::PALETA[tema][5]);
        Gerador g;
        g.decorar(tema, blocos, minX, std::min(maxX, minX + 60000.f));
        this->colocar(g);
    }

    void enviar(std::string const& texto) {
        std::string sistema =
            "Voce planeja levels de Geometry Dash. Responda somente JSON no formato "
            "{\"acoes\":[{\"tipo\":\"build\",\"modo\":2,\"dificuldade\":1},{\"tipo\":\"deco\",\"tema\":0}]}. "
            "modo: 0 cube, 1 ship, 2 wave, 3 ball, 4 spider, 5 ufo, 6 robot, 7 level completo. "
            "dificuldade: 0 facil, 1 medio, 2 dificil. tema: 0 hell, 1 dark, 2 neon, 3 gelo, 4 tech. "
            "No maximo 8 acoes. Varie os modos e coloque deco depois dos builds.";

        auto partesSistema = matjson::Value::array();
        partesSistema.push(matjson::makeObject({ { "text", sistema } }));
        auto partesUsuario = matjson::Value::array();
        partesUsuario.push(matjson::makeObject({ { "text", texto } }));
        auto conteudos = matjson::Value::array();
        conteudos.push(matjson::makeObject({ { "role", "user" }, { "parts", partesUsuario } }));
        auto corpo = matjson::makeObject({
            { "systemInstruction", matjson::makeObject({ { "parts", partesSistema } }) },
            { "contents", conteudos },
            { "generationConfig", matjson::makeObject({ { "responseMimeType", "application/json" } }) }
        });

        auto req = web::WebRequest();
        req.header("x-goog-api-key", Mod::get()->getSettingValue<std::string>("gemini-key"));
        req.header("content-type", "application/json");
        req.bodyJSON(corpo);
        auto url = fmt::format("https://generativelanguage.googleapis.com/v1beta/models/{}:generateContent",
            Mod::get()->getSettingValue<std::string>("gemini-model"));

        m_fields->ocupado = true;
        Notification::create("IA pensando...", NotificationIcon::Loading, 2.f)->show();
        m_fields->pedido.spawn(req.post(url), [this](web::WebResponse res) { this->receber(std::move(res)); });
    }

    void receber(web::WebResponse res) {
        m_fields->ocupado = false;
        if (!res.ok())
            return aviso(fmt::format("A API devolveu erro {}. Confira chave, limite gratis e modelo.", res.code()));
        auto json = res.json();
        if (!json) return aviso("Resposta invalida.");
        auto data = json.unwrap();
        std::string texto;
        for (auto const& parte : data["candidates"][0]["content"]["parts"])
            texto += parte["text"].asString().unwrapOr("");
        auto plano = matjson::parse(texto);
        if (!plano) return aviso("Nao consegui ler o plano da IA.");
        auto valor = plano.unwrap();

        int feitas = 0;
        float inicio = 1e9f;
        for (auto const& acao : valor["acoes"]) {
            if (feitas >= 8) break;
            auto tipo = acao["tipo"].asString().unwrapOr("");
            auto numero = [&](char const* nome, int maximo) {
                return static_cast<int>(std::clamp(acao[nome].asDouble().unwrapOr(0), 0.0, double(maximo)));
            };
            if (tipo == "build") {
                inicio = std::min(inicio, this->fimDoLevel());
                this->construir(numero("modo", 7), numero("dificuldade", 2));
                feitas++;
            } else if (tipo == "deco") {
                this->decorar(numero("tema", 4));
                feitas++;
            }
        }
        if (feitas == 0) aviso("A IA nao escolheu nenhuma acao.");
    }
};
