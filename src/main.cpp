#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>

#include <Geode/loader/SettingV3.hpp>
#include <Geode/binding/ButtonSprite.hpp>
#include <Geode/cocos/label_nodes/CCLabelBMFont.h>

#include <string>
#include <ccTypes.h>
#include <vector>
#include <random>

#include <fstream>
#include <filesystem>

using namespace geode::prelude;

struct Settings {
  bool enabled = true;
  int maxLabels = 5;
  bool pauseButton = true;

  ccColor3B color;
  float opacity = 1.f;
  bool randomColor = false;
  
  float scale = 0.5f;
  int yoff = 40;
};
static Settings settings;

std::vector<std::string> phrases;

void getPhrases() {
  std::vector<std::string> temp = {
    "You got this!",
    "Keep going!",
    "One more attempt.",
    "Stay focused.",
    "That was close!",
    "We are so back.",
    "Don't choke now.",
    "Skill issue detected.",
    "The level has spoken.",
    "Have you considered winning?",
    "You're cooking!",
    "Lock in!",
    "That never happened.",
    "Blame the hitbox.",
    "Absolutely intentional.",
    "We don't talk about that.",
    "Massive W incoming.",
    "The cube has betrayed you.",
    "Perhaps try not dying.",
    "New strategy: survive."
  };
  phrases.clear();

  auto path = (Mod::get()->getSaveDir() / "phrases.txt").c_str();
  std::error_code ec;

  if (std::filesystem::exists(path, ec)) {
    std::ifstream file(path);
    std::string phrase;

    while (std::getline(file, phrase)) phrases.push_back(phrase);
  } else {
    std::ofstream file(path, std::ios::app);
    for (int i = 0; i < temp.size(); i++) file << temp[i] << "\n";
  }
}

class $modify(MyPlayLayer, PlayLayer) {
  struct Fields {
    std::vector<CCLabelBMFont*> m_labels;
  };

  bool init(GJGameLevel* lvl, bool replay) {
    if (settings.enabled) getPhrases();
    return PlayLayer::init(lvl, replay);
  }

  void destroyPlayer(PlayerObject* plr, GameObject* obj) {
    PlayLayer::destroyPlayer(plr, obj);
    if (!settings.enabled || !plr->isVanillaPlayer() || !plr->m_isDead || m_isEditor) return;

    if (m_fields->m_labels.size() >= settings.maxLabels) {
      auto label = m_fields->m_labels[0];

      m_objectLayer->removeChild(label);
      m_fields->m_labels.erase(m_fields->m_labels.begin());
    }

    float plrX = plr->getPositionX();
    float plrY = plr->getPositionY();

    std::string text = phrases[random(0, phrases.size() - 1)];
    auto label = CCLabelBMFont::create(text.c_str(), "bigFont.fnt");

    label->setScale(std::clamp(settings.scale, 0.1f, 5.0f));
    label->setPosition(CCPoint{ plrX, plrY + settings.yoff });

    label->setOpacity(static_cast<GLubyte>(std::floor(settings.opacity * 255)));
    label->setColor(!settings.randomColor ? settings.color : randomColor());

    m_objectLayer->addChild(label, 1000);
    m_fields->m_labels.push_back(label);
  }

  void keyBackClicked() {
    for (auto label : m_fields->m_labels) m_objectLayer->removeChild(label);
    m_fields->m_labels.clear();

    PlayLayer::keyBackClicked();
  }

  void removeLabels() {
    for (auto* label : m_fields->m_labels) m_objectLayer->removeChild(label);
    m_fields->m_labels.clear();
  }

  int random(int min, int max) {
    static std::random_device rd;
    static std::mt19937 gen(rd());
  
    static std::uniform_int_distribution<> dis(min, max);
    return dis(gen);
  }

  ccColor3B randomColor() {
    return ccc3(
      static_cast<GLubyte>(random(0, 255)),
      static_cast<GLubyte>(random(0, 255)),
      static_cast<GLubyte>(random(0, 255))
    );
  }
};

class $modify(MyPauseLayer, PauseLayer) {
  struct Fields {
    CCNode* m_menu;
  };

  void customSetup() {
    PauseLayer::customSetup();

    m_fields->m_menu = this->m_mainLayer->getChildByID("right-button-menu");
    if (!m_fields->m_menu) return;

    this->setupButton();
  }

  void setupButton() {
    if (!m_fields->m_menu) return;

    auto bgSpr = CCSprite::createWithSpriteFrameName("GJ_plainBtn_001.png");
    auto btnSpr = CCLabelBMFont::create("Aa", "bigFont.fnt");
    if (!bgSpr || !btnSpr) return;

    btnSpr->setScale(0.575f);
    btnSpr->setAnchorPoint({ 0.5f, 0.5f });
    btnSpr->setPosition(bgSpr->getContentSize() / 2);

    bgSpr->addChild(btnSpr);
    bgSpr->setScale(0.575f);

    auto btn = CCMenuItemSpriteExtra::create(
      bgSpr, nullptr, this, menu_selector(MyPauseLayer::openSettings)
    );
    if (!btn) return;

    btn->setID("attempt-labeler-btn");
    btn->setZOrder(-1);

    m_fields->m_menu->addChild(btn);
    m_fields->m_menu->updateLayout();
  }

  void openSettings(CCObject*) {
    geode::openSettingsPopup(Mod::get());
  }
};

$on_mod(Loaded) {
  getPhrases();

  ButtonSettingPressedEventV3(Mod::get(), "remove-labels").listen([](auto key) {
    auto* playLayer = PlayLayer::get();
    if (playLayer && key == "remove-btn") static_cast<MyPlayLayer*>(playLayer)->removeLabels();
  }).leak();

  settings.enabled = Mod::get()->getSettingValue<bool>("enable-mod");
  settings.maxLabels = Mod::get()->getSettingValue<int>("max-labels");
  settings.pauseButton = Mod::get()->getSettingValue<bool>("pause-button");

  settings.color = Mod::get()->getSettingValue<ccColor3B>("color");
  settings.opacity = Mod::get()->getSettingValue<float>("opacity");
  settings.randomColor = Mod::get()->getSettingValue<bool>("random-color");

  settings.scale = Mod::get()->getSettingValue<float>("scale");
  settings.yoff = Mod::get()->getSettingValue<int>("y-offset");

  listenForSettingChanges<bool>("enable-mod", [](bool value) {
    settings.enabled = value;
  });
  listenForSettingChanges<int>("max-labels", [](int value) {
    settings.maxLabels = value;
  });
  listenForSettingChanges<bool>("pause-button", [](bool value) {
    settings.pauseButton = value;
  });

  listenForSettingChanges<ccColor3B>("color", [](ccColor3B value) {
    settings.color = value;
  });
  listenForSettingChanges<float>("opacity", [](float value) {
    settings.opacity = value;
  });
  listenForSettingChanges<bool>("random-color", [](bool value) {
    settings.randomColor = value;
  });

  listenForSettingChanges<float>("scale", [](float value) {
    settings.scale = value;
  });
  listenForSettingChanges<int>("y-offset", [](int value) {
    settings.yoff = value;
  });
};