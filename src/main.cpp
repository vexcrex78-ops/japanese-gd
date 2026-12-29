#include <Geode/Geode.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <algorithm>
#include <cctype>
#include <unordered_map>

using namespace geode::prelude;

static std::unordered_map<std::string, std::string> const& words() {
    static std::unordered_map<std::string, std::string> map = [] {
        std::unordered_map<std::string, std::string> out;
        auto json = file::readJson(Mod::get()->getResourcesDir() / "ja.json");
        if (!json) {
            log::error("Could not read ja.json: {}", json.unwrapErr());
            return out;
        }
        for (auto const& value : json.unwrap()) {
            auto key = value.getKey();
            auto text = value.asString();
            if (key && text) out[*key] = text.unwrap();
        }
        return out;
    }();
    return map;
}

static void translate(CCLabelBMFont* label) {
    std::string key = label->getString();
    if (key.empty() || key.size() > 40) return;
    std::transform(key.begin(), key.end(), key.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });

    auto found = words().find(key);
    if (found == words().end()) return;

    auto size = label->getContentSize();
    label->setFntFile("ja.fnt"_spr);
    label->setString(found->second.c_str());

    // keep the text inside the space the English text used
    auto newSize = label->getContentSize();
    if (newSize.width > 0 && newSize.height > 0) {
        float factor = std::min(size.width / newSize.width, size.height / newSize.height);
        label->setScaleX(label->getScaleX() * factor);
        label->setScaleY(label->getScaleY() * factor);
    }
}

static void walk(CCNode* node) {
    if (!node || !node->isVisible()) return;
    if (auto label = typeinfo_cast<CCLabelBMFont*>(node)) {
        // skip labels that already use our font
        if (std::string(label->getFntFile()) != std::string("ja.fnt"_spr)) translate(label);
        return;
    }
    for (auto child : CCArrayExt<CCNode*>(node->getChildren())) {
        walk(child);
    }
}

class $modify(CCScheduler) {
    void update(float dt) {
        CCScheduler::update(dt);
        walk(CCDirector::get()->getRunningScene());
    }
};
