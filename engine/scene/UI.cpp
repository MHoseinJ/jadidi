#include "UI.h"

#include "SceneManager.h"
#include "component/Button.h"
#include "component/Collider.h"
#include "core/Input.h"
#include "core/Log.h"
#include "lua/LuaApi.h"
#include <string>

UIManager *UIManager::getInstance() {
    static UIManager instance;
    return &instance;
}

void UIManager::Update() {
    const auto mousePos = Input::GetMouseWorldPos();
    Scene& scene = SceneManager::getInstance().getCurrentScene();
    auto& objects = scene.objects;

    for (int i = 1; i <= 3; ++i) {
        if (!Input::IsMouseButtonPressed(i)) continue;

        int biggest_zorder = std::numeric_limits<int>::min();
        Button* target = nullptr;

        for (auto& object : objects) {
            const auto collision = object->getComponent<BoxCollider>();
            if (!collision) continue;

            const auto button = object->getComponent<Button>();
            if (!button) continue;

            if (button->zOrder > biggest_zorder && IsColliding(&mousePos, collision)) {
                biggest_zorder = button->zOrder;
                target = button;
            }
        }

        if (target) {
            target->callFunction(i);
        }
    }
}