#include "Engine.h"
#include "Input.h"
#include "Log.h"
#include "SDL_video.h"
#include "Timer.h"
#include "component/Factory.h"
#include "lua/LuaBindings.h"
#include "physics/Wrapper.h"
#include "render/FontManager.h"
#include "render/GLTextureBackend.h"
#include "render/OpenGLRenderer.h"
#include "render/SDLRenderer.h"
#include "render/SDLTextureBackend.h"
#include "render/TextureManager.h"
#include "scene/GameObject.h"
#include "scene/SceneManager.h"
#include "scene/UI.h"
#include "utils/Config.h"
#include "utils/math/vector.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_mixer.h>
#include <SDL2/SDL_ttf.h>
#include <cstddef>
#include <optional>

SDL_Window* window = nullptr;
SDL_Renderer* renderer = nullptr;
SDL_GLContext context = nullptr;
std::unique_ptr<IRenderer> rendererInterface = nullptr;
std::unique_ptr<ITextureBackend> textureBackend = nullptr;
std::optional<Physics> physics;

int init() {

    Config cfg("config.json");
    if (!cfg.load()) {
        gameLog("config.json not found or corrupted. Creating default one.", WARNING);
        cfg.data() = {{"window",
                       {{"title", "jadidi"},
                        {"fullscreen", false},
                        {"width", 1280},
                        {"height", 720},
                        {"icon", "icon.bmp"},
                        {"renderer", "opengl"}}}};
        cfg.save();
    }

    auto windowCfg = cfg.data()["window"];
    const bool fullscreen = windowCfg.value("fullscreen", true);
    const std::string title = windowCfg.value("title", "jadidi");
    const std::string iconPath = windowCfg.value("icon", "icon.bmp");
    const std::string rendererBackend = windowCfg.value("renderer", "opengl");
    int width = windowCfg.value("width", 1280);
    int height = windowCfg.value("height", 720);

    if (rendererBackend != "opengl" && rendererBackend != "sdl") {
        gameLog("Invalid renderer backend '" + rendererBackend + "'. Defaulting to 'opengl'.", WARNING);
    }

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) != 0) {
        gameLog(std::string("SDL initialize error: ") + SDL_GetError(), ERROR);
        return 1;
    }

    if (!(IMG_Init(IMG_INIT_PNG) & IMG_INIT_PNG)) {
        gameLog(std::string("IMG_Init Error: ") + IMG_GetError(), ERROR);
        return 2;
    }

    if (initTTF() != 0) {
        gameLog(std::string("TTF initialize error: ") + TTF_GetError(), ERROR);
        return 3;
    }

    Uint32 flags = 0;
    if (rendererBackend == "opengl") {
        flags |= SDL_WINDOW_OPENGL;
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
        SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
        SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    }
    if (fullscreen) {
        flags |= SDL_WINDOW_FULLSCREEN_DESKTOP;
        SDL_Rect bounds;
        SDL_GetDisplayBounds(0, &bounds);
        width = bounds.w;
        height = bounds.h;
    } else {
        flags |= SDL_WINDOW_RESIZABLE;
    }

    window = SDL_CreateWindow(title.c_str(), SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, width, height, flags);

    if (!window) {
        gameLog(std::string("SDL_CreateWindow Error: ") + SDL_GetError(), ERROR);
        return 4;
    }

    if (SDL_Surface* icon = SDL_LoadBMP(iconPath.c_str())) {
        SDL_SetWindowIcon(window, icon);
        SDL_FreeSurface(icon);
    } else {
        gameLog(std::string("failed to load icon '") + iconPath + "': " + SDL_GetError(), WARNING);
    }

    int rendererIndex = -1;
    Uint32 rendererFlags = SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC;

    if (rendererBackend == "opengl") {
        gameLog("Initializing with OpenGL Hardware Acceleration context", INFO);
    } else {
        gameLog("Initializing with System Default Hardware Acceleration", INFO);
    }

    renderer = SDL_CreateRenderer(window, rendererIndex, rendererFlags);
    if (!renderer) {
        gameLog(std::string("SDL_CreateRenderer Error: ") + SDL_GetError(), ERROR);
        return 5;
    }

    if (rendererBackend == "opengl") {
        textureBackend = std::make_unique<GLTextureBackend>();
        gameLog("Using OpenGL Texture Backend", INFO);
    } else {
        textureBackend = std::make_unique<SDLTextureBackend>(renderer);
        gameLog("Using SDL Texture Backend", INFO);
    }

    TextureManager::instance().setBackend(textureBackend.get());
    gameLog("Texture Backend initialized", INFO);

    if (rendererBackend == "opengl") {
        rendererInterface = std::make_unique<OpenGLRenderer>(renderer);
        gameLog("Using OpenGL Renderer Backend", INFO);
    } else {
        rendererInterface = std::make_unique<SDLRenderer>(renderer);
        gameLog("Using SDL Renderer Backend", INFO);
    }

    rendererInterface->init();
    rendererInterface->resize(width, height);
    gameLog("GameEngine fully initialized", INFO);

    return 0;
}

void run() {
    registerComponents();
    bool running = true;
    Timer::initTimer();
    Lua::init();
    
    auto sceneLoaded = SceneManager::getInstance().loadScene("home");
    if (!sceneLoaded) {
        gameLog("You need a file named 'home.json' placed in your Scenes/ directory", ERROR);
        return;
    }
    Scene& gameScene = SceneManager::getInstance().getCurrentScene();

    while (running) {
        Input::BeginFrame();
        Input::Update();
        if (Input::QuitRequested()) {
            running = false;
            break;
        }

        if (Input::windowResized && rendererInterface) {
            rendererInterface->resize(Input::newWidth, Input::newHeight);
            gameLog("Window resized to " + std::to_string(Input::newWidth) + "x" + std::to_string(Input::newHeight), INFO);
        }

        const float dt = Timer::deltaTime();

        for (auto& obj : gameScene.objects) {
            if (auto* collider = obj->getComponent<BoxCollider>())
                collider->SyncToPhysics();
        }

        physics->updatePhysics(dt);
        physics->collectEvents();

        for (const auto& event : physics->getEvents()) {
            GameObject* self = event.self.resolve();
            if (!self) continue;

            for (auto& [_, comp] : self->components) {
                switch (event.type) {
                    case PhysicsEventType::CollisionEnter:
                        comp->OnCollisionEnter(event.other);
                        break;
                    case PhysicsEventType::CollisionExit:
                        comp->OnCollisionExit(event.other);
                        break;
                    case PhysicsEventType::TriggerEnter:
                        comp->OnTriggerEnter(event.other);
                        break;
                    case PhysicsEventType::TriggerExit:
                        comp->OnTriggerExit(event.other);
                        break;
                }
            }

            GameObjectHandle otherHandle(event.other.id);
            switch (event.type) {
                case PhysicsEventType::CollisionEnter:
                    if (self->onCollisionEnterCallback.valid()) {
                        sol::protected_function_result result = self->onCollisionEnterCallback(otherHandle);
                        if (!result.valid()) {
                            sol::error err = result;
                            gameLog("[LUA] onCollisionEnter error: " + std::string(err.what()), ERROR);
                        }
                    }
                    break;
                case PhysicsEventType::CollisionExit:
                    if (self->onCollisionExitCallback.valid()) {
                        sol::protected_function_result result = self->onCollisionExitCallback(otherHandle);
                        if (!result.valid()) {
                            sol::error err = result;
                            gameLog("[LUA] onCollisionExit error: " + std::string(err.what()), ERROR);
                        }
                    }
                    break;
                case PhysicsEventType::TriggerEnter:
                    if (self->onTriggerEnterCallback.valid()) {
                        sol::protected_function_result result = self->onTriggerEnterCallback(otherHandle);
                        if (!result.valid()) {
                            sol::error err = result;
                            gameLog("[LUA] onTriggerEnter error: " + std::string(err.what()), ERROR);
                        }
                    }
                    break;
                case PhysicsEventType::TriggerExit:
                    if (self->onTriggerExitCallback.valid()) {
                        sol::protected_function_result result = self->onTriggerExitCallback(otherHandle);
                        if (!result.valid()) {
                            sol::error err = result;
                            gameLog("[LUA] onTriggerExit error: " + std::string(err.what()), ERROR);
                        }
                    }
                    break;
            }
        }

        const size_t objectCount = gameScene.objects.size();

        for (size_t i = 0; i < objectCount; ++i)
        {
            GameObject* obj = gameScene.objects[i].get();

            if (obj)
                obj->Update(dt);
        }

        UIManager::getInstance()->Update();

        if (rendererInterface) {
            rendererInterface->beginFrame();
            rendererInterface->drawScene(gameScene.objects, camera);

        #ifdef DEV_MODE
            if (physics.has_value()) {
                rendererInterface->drawDebugPhysics(physics.value(), camera);
            }
            renderLog();
        #endif

            rendererInterface->endFrame();
        }

        SceneManager::getInstance().processPendingScene();
    }
}

void quit() {
    FontManager::instance().clean();
    clearAllLogs();
    textureBackend.reset();
    rendererInterface.reset();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    Lua::shutdown();
}
