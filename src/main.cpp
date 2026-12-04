#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/ui/TextInput.hpp>
#include <Geode/utils/web.hpp>
#include <Geode/utils/async.hpp>
#include <algorithm>
#include <functional>
#include <set>

using namespace geode::prelude;

static void aviso(std::string const& texto) {
    FLAlertLayer::create("Editor IA", texto, "OK")->show();
}

class PedidoPopup : public Popup {
protected:
    TextInput* m_input = nullptr;
    std::function<void(std::string)> m_enviar;

    bool init(std::function<void(std::string)> enviar) {
        if (!Popup::init(360.f, 160.f)) return false;
        m_enviar = std::move(enviar);
        this->setTitle("O que a IA deve fazer?");
        auto size = m_mainLayer->getContentSize();

        m_input = TextInput::create(320.f, "ex: decoracao neon azul");
        m_input->setCommonFilter(CommonFilter::Any);
        m_input->setMaxCharCount(200);
        m_input->setPosition({ size.width / 2, 90.f });
        m_mainLayer->addChild(m_input);

        auto menu = CCMenu::create();
        auto botao = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Enviar"), this, menu_selector(PedidoPopup::onEnviar));
        menu->addChild(botao);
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
        auto botao = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("IA"), this, menu_selector(IAEditorUI::onIA));
        menu->addChild(botao);
        auto win = CCDirector::get()->getWinSize();
        menu->setPosition({ 90.f, win.height - 60.f });
        menu->setID("ia-menu"_spr);
        this->addChild(menu, 100);
        return true;
    }

    void onIA(CCObject*) {
        if (m_fields->ocupado) return aviso("Aguarde a resposta anterior.");
        if (Mod::get()->getSettingValue<std::string>("gemini-key").empty())
            return aviso("Coloque a chave da API nas configuracoes do mod.");
        Ref<EditorUI> self = this;
        PedidoPopup::create([self](std::string texto) {
            static_cast<IAEditorUI*>(self.data())->enviar(texto);
        })->show();
    }

    void enviar(std::string const& texto) {
        // area de trabalho: a selecao, ou o inicio do level
        float minX = 0, maxX = 600, minY = 0, maxY = 300;
        auto sel = this->getSelectedObjects();
        if (sel && sel->count() > 0) {
            minX = minY = 1e9f;
            maxX = maxY = -1e9f;
            for (unsigned int i = 0; i < sel->count(); i++) {
                auto obj = static_cast<GameObject*>(sel->objectAtIndex(i));
                auto p = obj->getPosition();
                minX = std::min(minX, p.x);
                maxX = std::max(maxX, p.x);
                // o editor soma 90 ao y por causa do chao
                minY = std::min(minY, p.y - 90.f);
                maxY = std::max(maxY, p.y - 90.f);
            }
        }

        std::string sistema =
            "Voce constroi em um editor de Geometry Dash. Responda SOMENTE um array JSON, sem texto. "
            "Cada item: {\"id\":int,\"x\":number,\"y\":number,\"scale\":number,\"deco\":bool}. "
            "ids permitidos: 1 bloco, 8 espinho, 40 slab, 211 quadrado de cor, 289 rampa. "
            "Uma celula tem 30 unidades; y=15 fica no chao. deco=true significa sem hitbox. "
            "Maximo de 300 itens. Para decorar use so id 211 com deco=true.";
        std::string usuario = fmt::format(
            "Area: x de {:.0f} a {:.0f}, y de {:.0f} a {:.0f}. Pedido: {}",
            minX, maxX, minY, maxY, texto);

        auto textoSistema = matjson::makeObject({ { "text", sistema } });
        auto partesSistema = matjson::Value::array();
        partesSistema.push(textoSistema);
        auto textoUsuario = matjson::makeObject({ { "text", usuario } });
        auto partesUsuario = matjson::Value::array();
        partesUsuario.push(textoUsuario);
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
        auto url = fmt::format(
            "https://generativelanguage.googleapis.com/v1beta/models/{}:generateContent",
            Mod::get()->getSettingValue<std::string>("gemini-model"));

        m_fields->ocupado = true;
        Notification::create("IA pensando...", NotificationIcon::Loading, 2.f)->show();
        m_fields->pedido.spawn(
            req.post(url),
            [this](web::WebResponse res) { this->receber(std::move(res)); });
    }

    void receber(web::WebResponse res) {
        m_fields->ocupado = false;
        if (!res.ok())
            return aviso(fmt::format("A API devolveu erro {}. Confira chave, limite gratis e modelo.", res.code()));

        auto json = res.json();
        if (!json) return aviso("Resposta invalida.");
        auto data = json.unwrap();

        std::string texto;
        for (auto const& parte : data["candidates"][0]["content"]["parts"]) {
            texto += parte["text"].asString().unwrapOr("");
        }
        auto ini = texto.find('[');
        auto fim = texto.rfind(']');
        if (ini == std::string::npos || fim == std::string::npos || fim < ini)
            return aviso("A IA nao devolveu objetos.");
        auto lista = matjson::parse(texto.substr(ini, fim - ini + 1));
        if (!lista) return aviso("Nao consegui ler a lista da IA.");

        static std::set<int> const permitidos = { 1, 8, 40, 211, 289 };
        auto itens = lista.unwrap();
        std::string objetos;
        int total = 0;
        for (auto const& item : itens) {
            int id = static_cast<int>(item["id"].asDouble().unwrapOr(0));
            if (!permitidos.count(id) || total >= 300) continue;
            double x = std::clamp(item["x"].asDouble().unwrapOr(0), 0.0, 300000.0);
            double y = std::clamp(item["y"].asDouble().unwrapOr(15), 0.0, 2000.0);
            double s = std::clamp(item["scale"].asDouble().unwrapOr(1), 0.1, 4.0);
            bool deco = item["deco"].asBool().unwrapOr(false);
            objetos += fmt::format("1,{},2,{:.1f},3,{:.1f},32,{:.2f}", id, x, y, s);
            if (deco) objetos += ",121,1";
            objetos += ";";
            total++;
        }
        if (total == 0) return aviso("Nenhum objeto valido.");
        m_editorLayer->createObjectsFromString(objetos, false, false);
        Notification::create(fmt::format("{} objetos criados", total), NotificationIcon::Success)->show();
    }
};
