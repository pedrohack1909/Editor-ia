#pragma once
#include <Geode/Geode.hpp>
#include <Geode/ui/TextInput.hpp>
#include <functional>
#include "pedido.hpp"

// Janela de chat do Auto Layout
class ChatPopup : public geode::Popup {
protected:
    using Gerar = std::function<void(Pedido, std::string)>;

    Gerar m_gerar;
    std::function<void()> m_deco;
    cocos2d::CCLabelBMFont* m_fala = nullptr;
    cocos2d::CCMenu* m_opcoes = nullptr;
    geode::TextInput* m_input = nullptr;
    Pedido m_pedido;
    std::string m_texto;

    void falar(std::string const& texto) {
        m_fala->setString(texto.c_str());
        m_fala->setScale(1.f);
        m_fala->limitLabelWidth(360.f, .5f, .2f);
    }

    cocos2d::CCMenuItem* botao(cocos2d::CCNode* spr, cocos2d::SEL_MenuHandler acao, int tag, float x, float y) {
        auto item = CCMenuItemSpriteExtra::create(spr, this, acao);
        item->setTag(tag);
        item->setPosition({ x, y });
        m_opcoes->addChild(item);
        return item;
    }

    static ButtonSprite* texto(char const* t, float escala = .6f) {
        auto spr = ButtonSprite::create(t);
        spr->setScale(escala);
        return spr;
    }

    bool init(Gerar gerar, std::function<void()> deco) {
        if (!Popup::init(400.f, 260.f)) return false;
        m_gerar = std::move(gerar);
        m_deco = std::move(deco);
        this->setTitle("Auto Layout");

        m_fala = cocos2d::CCLabelBMFont::create("", "bigFont.fnt");
        m_fala->setPosition({ 200.f, 195.f });
        m_mainLayer->addChild(m_fala);

        m_opcoes = cocos2d::CCMenu::create();
        m_opcoes->setPosition({ 0.f, 0.f });
        m_opcoes->setContentSize({ 400.f, 260.f });
        m_mainLayer->addChild(m_opcoes);

        m_input = geode::TextInput::create(300.f, "Descreva o layout...");
        m_input->setCommonFilter(geode::CommonFilter::Any);
        m_input->setMaxCharCount(200);
        m_input->setPosition({ 170.f, 38.f });
        m_mainLayer->addChild(m_input);

        auto menu = cocos2d::CCMenu::create();
        menu->setPosition({ 0.f, 0.f });
        auto enviar = CCMenuItemSpriteExtra::create(texto("Enviar"), this, menu_selector(ChatPopup::onEnviar));
        enviar->setPosition({ 355.f, 38.f });
        menu->addChild(enviar);
        auto decor = CCMenuItemSpriteExtra::create(texto("Deco", .5f), this, menu_selector(ChatPopup::onDeco));
        decor->setPosition({ 365.f, 235.f });
        menu->addChild(decor);
        m_mainLayer->addChild(menu);

        this->mostrarIdeias();
        return true;
    }

    void mostrarIdeias() {
        m_opcoes->removeAllChildren();
        falar("Ola! Que layout voce quer criar hoje?");
        botao(texto("Wave e Ship - 30 s"), menu_selector(ChatPopup::onIdeia), 0, 112.f, 135.f);
        botao(texto("Demon - 1 min"), menu_selector(ChatPopup::onIdeia), 1, 292.f, 135.f);
    }

    void perguntarDificuldade() {
        m_opcoes->removeAllChildren();
        falar("Qual dificuldade voce quer no layout?");
        char const* nomes[] = { "Easy", "Normal", "Hard", "Harder", "Insane", "Demon" };
        for (int i = 0; i < 6; i++) {
            auto frame = fmt::format("diffIcon_0{}_btn_001.png", i + 1);
            auto no = cocos2d::CCNode::create();
            no->setContentSize({ 52.f, 60.f });
            auto rosto = cocos2d::CCSprite::createWithSpriteFrameName(frame.c_str());
            rosto->setPosition({ 26.f, 38.f });
            no->addChild(rosto);
            auto nome = cocos2d::CCLabelBMFont::create(nomes[i], "bigFont.fnt");
            nome->setScale(.3f);
            nome->setPosition({ 26.f, 8.f });
            no->addChild(nome);
            botao(no, menu_selector(ChatPopup::onDificuldade), i, 50.f + i * 60.f, 130.f);
        }
    }

    void receber(std::string const& t) {
        m_texto = t;
        m_pedido = lerPedido(t);
        if (m_pedido.dificuldade < 0) this->perguntarDificuldade();
        else this->concluir();
    }

    void concluir() {
        auto gerar = m_gerar;
        auto pedido = m_pedido;
        auto frase = m_texto;
        this->onClose(nullptr);
        gerar(pedido, frase);
    }

    void onIdeia(cocos2d::CCObject* s) {
        receber(static_cast<cocos2d::CCNode*>(s)->getTag() == 0 ? "wave e ship 30 s" : "demon 1 min");
    }
    void onDificuldade(cocos2d::CCObject* s) {
        m_pedido.dificuldade = static_cast<cocos2d::CCNode*>(s)->getTag();
        this->concluir();
    }
    void onEnviar(cocos2d::CCObject*) {
        std::string t = m_input->getString();
        if (!t.empty()) receber(t);
    }
    void onDeco(cocos2d::CCObject*) {
        auto deco = m_deco;
        this->onClose(nullptr);
        deco();
    }

public:
    static ChatPopup* create(Gerar gerar, std::function<void()> deco) {
        auto popup = new ChatPopup;
        if (popup->init(std::move(gerar), std::move(deco))) {
            popup->autorelease();
            return popup;
        }
        delete popup;
        return nullptr;
    }
};
