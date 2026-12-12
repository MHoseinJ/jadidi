#include "OpenGLRenderer.h"
#include "SDL_video.h"
#include "component/Sprite.h"
#include "component/Text.h"
#include "core/Engine.h"
#include "core/Log.h"
#include "core/Units.h"
#include "glad/glad.h"
#include "scene/GameObject.h"
#include <SDL_error.h>
#include <algorithm>
#include <cmath>

OpenGLRenderer::OpenGLRenderer(SDL_Renderer* renderer) : sdlRenderer(renderer), dirtyList(true) {}

OpenGLRenderer::~OpenGLRenderer() {
    if (quadVAO != 0)
        glDeleteVertexArrays(1, &quadVAO);

    if (quadVBO != 0)
        glDeleteBuffers(1, &quadVBO);

    if (batchVAO != 0)
        glDeleteVertexArrays(1, &batchVAO);

    if (batchVBO != 0)
        glDeleteBuffers(1, &batchVBO);

    spriteShader.reset();
}

void OpenGLRenderer::init() {
    context = SDL_GL_CreateContext(window);
    if (!context) {
        gameLog(std::string("Failed to create OpenGL context: ") + SDL_GetError(), ERROR);
        return;
    }

    if (SDL_GL_MakeCurrent(window, SDL_GL_GetCurrentContext()) != 0) {
        gameLog("Failed to make GL context current: " + std::string(SDL_GetError()), ERROR);
        return;
    }

    if (SDL_GL_SetSwapInterval(1) != 0) {
        gameLog(
            "Failed to enable VSync: " + std::string(SDL_GetError()),
            WARNING
        );
    }

    if (!gladLoadGLLoader((GLADloadproc)SDL_GL_GetProcAddress)) {
        gameLog("Failed to load GL functions", ERROR);
        return;
    }

    SDL_GetWindowSize(window, &screenWidth, &screenHeight);

    spriteShader = std::make_unique<Shader>("Shaders/sprite.vert", "Shaders/sprite.frag");
    if (spriteShader->ID == 0) {
        gameLog("Failed to create sprite shader", ERROR);
        return;
    }

    initQuad();

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    gameLog("OpenGLRenderer Initialized successfully", INFO);
}

void OpenGLRenderer::addToBatch(unsigned int textureID, float x, float y, float w, float h,
                                float uvOffX, float uvOffY, float uvScX, float uvScY,
                                float rotation) {
    if (textureID != currentBatchTexture && !batchVertices.empty()) {
        flushBatch();
    }
    currentBatchTexture = textureID;

    if (batchVertices.size() + 24 > MAX_BATCH_SPRITES * 24) {
        flushBatch();
    }

    float cx = x + w / 2.0f;
    float cy = y + h / 2.0f;
    float rad = rotation * 3.14159265358979f / 180.0f;
    float cosR = std::cos(rad);
    float sinR = std::sin(rad);

    auto rotatePoint = [&](float px, float py, float& outX, float& outY) {
        float dx = px - cx;
        float dy = py - cy;
        outX = cx + dx * cosR - dy * sinR;
        outY = cy + dx * sinR + dy * cosR;
    };

    float rx0, ry0, rx1, ry1, rx2, ry2, rx3, ry3;
    rotatePoint(x,     y,     rx0, ry0);
    rotatePoint(x + w, y,     rx1, ry1);
    rotatePoint(x,     y + h, rx2, ry2);
    rotatePoint(x + w, y + h, rx3, ry3);

    batchVertices.insert(batchVertices.end(), {
        rx2, ry2, uvOffX,          uvOffY + uvScY,
        rx1, ry1, uvOffX + uvScX,  uvOffY,
        rx0, ry0, uvOffX,          uvOffY
    });

    batchVertices.insert(batchVertices.end(), {
        rx2, ry2, uvOffX,          uvOffY + uvScY,
        rx3, ry3, uvOffX + uvScX,  uvOffY + uvScY,
        rx1, ry1, uvOffX + uvScX,  uvOffY
    });
}

void OpenGLRenderer::flushBatch() {
    if (batchVertices.empty())
        return;

    float identity[16] = {
        1.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 1.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 1.0f, 0.0f,
        0.0f, 0.0f, 0.0f, 1.0f
    };

    spriteShader->setMat4("model", identity);
    spriteShader->setVec2("uvOffset", 0.0f, 0.0f);
    spriteShader->setVec2("uvScale", 1.0f, 1.0f);
    spriteShader->setBool("useTexture", true);
    spriteShader->setVec4(
        "spriteColor",
        1.0f,
        1.0f,
        1.0f,
        1.0f
    );

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, currentBatchTexture);

    glBindBuffer(GL_ARRAY_BUFFER, batchVBO);

    glBufferSubData(
        GL_ARRAY_BUFFER,
        0,
        batchVertices.size() * sizeof(float),
        batchVertices.data()
    );

    glBindVertexArray(batchVAO);

    glDrawArrays(
        GL_TRIANGLES,
        0,
        static_cast<GLsizei>(batchVertices.size() / 4)
    );

    glBindVertexArray(0);

    batchVertices.clear();
}

void OpenGLRenderer::initQuad() {

    float vertices[] = {
        // position      // tex coords
        0.0f, 1.0f,      0.0f, 1.0f,
        1.0f, 0.0f,      1.0f, 0.0f,
        0.0f, 0.0f,      0.0f, 0.0f,

        0.0f, 1.0f,      0.0f, 1.0f,
        1.0f, 1.0f,      1.0f, 1.0f,
        1.0f, 0.0f,      1.0f, 0.0f
    };


    glGenVertexArrays(1, &quadVAO);
    glGenBuffers(1, &quadVBO);

    glBindVertexArray(quadVAO);
    glBindBuffer(GL_ARRAY_BUFFER, quadVBO);

    glBufferData(
        GL_ARRAY_BUFFER,
        sizeof(vertices),
        vertices,
        GL_STATIC_DRAW
    );

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(
        0,
        2,
        GL_FLOAT,
        GL_FALSE,
        4 * sizeof(float),
        (void*)0
    );

    glEnableVertexAttribArray(1);
    glVertexAttribPointer(
        1,
        2,
        GL_FLOAT,
        GL_FALSE,
        4 * sizeof(float),
        (void*)(2 * sizeof(float))
    );

    glGenVertexArrays(1, &batchVAO);
    glGenBuffers(1, &batchVBO);

    glBindVertexArray(batchVAO);
    glBindBuffer(GL_ARRAY_BUFFER, batchVBO);

    glBufferData(
        GL_ARRAY_BUFFER,
        MAX_BATCH_SPRITES * 6 * 4 * sizeof(float),
        nullptr,
        GL_DYNAMIC_DRAW
    );

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(
        0,
        2,
        GL_FLOAT,
        GL_FALSE,
        4 * sizeof(float),
        (void*)0
    );

    glEnableVertexAttribArray(1);
    glVertexAttribPointer(
        1,
        2,
        GL_FLOAT,
        GL_FALSE,
        4 * sizeof(float),
        (void*)(2 * sizeof(float))
    );

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

void OpenGLRenderer::setupProjection() {
    float left = 0.0f;
    auto right = static_cast<float>(screenWidth);
    auto bottom = static_cast<float>(screenHeight);
    float top = 0.0f;
    float nearVal = -1.0f;
    float farVal = 1.0f;

    float proj[16] = {2.0f / (right - left),
                      0.0f,
                      0.0f,
                      0.0f,
                      0.0f,
                      2.0f / (top - bottom),
                      0.0f,
                      0.0f,
                      0.0f,
                      0.0f,
                      -2.0f / (farVal - nearVal),
                      0.0f,
                      -(right + left) / (right - left),
                      -(top + bottom) / (top - bottom),
                      -(farVal + nearVal) / (farVal - nearVal),
                      1.0f};

    spriteShader->setMat4("projection", proj);
}

void OpenGLRenderer::renderColor(
    float x,
    float y,
    float width,
    float height,
    SDL_Color color,
    float rotation)
{
    float cx = x + width * 0.5f;
    float cy = y + height * 0.5f;

    float rad = rotation * 3.14159265358979f / 180.0f;
    float cosR = std::cos(rad);
    float sinR = std::sin(rad);

    float model[16] = {
         width * cosR,
         width * sinR,
         0.0f,
         0.0f,

        -height * sinR,
         height * cosR,
         0.0f,
         0.0f,

         0.0f,
         0.0f,
         1.0f,
         0.0f,

         cx - (width * 0.5f) * cosR + (height * 0.5f) * sinR,
         cy - (width * 0.5f) * sinR - (height * 0.5f) * cosR,
         0.0f,
         1.0f
    };

    spriteShader->setMat4("model", model);

    spriteShader->setVec2(
        "uvOffset",
        0.0f,
        0.0f
    );

    spriteShader->setVec2(
        "uvScale",
        1.0f,
        1.0f
    );

    spriteShader->setBool("useTexture", false);

    spriteShader->setVec4(
        "spriteColor",
        color.r / 255.0f,
        color.g / 255.0f,
        color.b / 255.0f,
        color.a / 255.0f
    );

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, 0);

    glBindVertexArray(quadVAO);

    glDrawArrays(
        GL_TRIANGLES,
        0,
        6
    );

    glBindVertexArray(0);
}

void OpenGLRenderer::sortObjectsByZIndex() {
    std::sort(renderList.begin(), renderList.end(), [](GameObject* a, GameObject* b) {
        const auto aSprite = a->getComponent<Sprite>();
        const auto bSprite = b->getComponent<Sprite>();
        if (!aSprite && !bSprite)
            return false;
        if (!aSprite)
            return true;
        if (!bSprite)
            return false;
        return aSprite->z_index < bSprite->z_index;
    });
}

void OpenGLRenderer::beginFrame() {
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT);
}

void OpenGLRenderer::drawScene(std::vector<std::unique_ptr<GameObject>>& objects, const Camera& camera) {
    if (!spriteShader || objects.empty())
        return;

    renderList.clear();
    renderList.reserve(objects.size());
    for (auto& obj : objects) {
        renderList.push_back(obj.get());
    }

    if (dirtyList && !renderList.empty()) {
        sortObjectsByZIndex();
    }

    spriteShader->use();
    setupProjection();

    // draw sprites
    batchVertices.clear();
    currentBatchTexture = 0;

    for (const auto* obj : renderList) {
        const auto sprite = obj->getComponent<Sprite>();
        if (!sprite || sprite->srcRect.w <= 0 || sprite->srcRect.h <= 0)
            continue;

        Vector2 worldPos = obj->transform.getWorldPosition();
        Vector2 worldScale = obj->transform.getWorldScale();
        float worldRot = obj->transform.getWorldRotation();

        const int w = static_cast<int>(sprite->srcRect.w * worldScale.x * camera.zoom);
        const int h = static_cast<int>(sprite->srcRect.h * worldScale.y * camera.zoom);

        float relX = (worldPos.x - camera.transform.getWorldPosition().x) * camera.zoom * Units::PixelsPerMeter;
        float relY = (camera.transform.getWorldPosition().y - worldPos.y) * camera.zoom * Units::PixelsPerMeter;


        float x = relX + (screenWidth / 2.0f) - (w / 2.0f);
        float y = relY + (screenHeight / 2.0f) - (h / 2.0f);

        if (sprite->hasTexture && sprite->texture.glTexture != 0) {
            float uvOffX = static_cast<float>(sprite->srcRect.x) / sprite->texture.width;
            float uvOffY = static_cast<float>(sprite->srcRect.y) / sprite->texture.height;
            float uvScX = static_cast<float>(sprite->srcRect.w) / sprite->texture.width;
            float uvScY = static_cast<float>(sprite->srcRect.h) / sprite->texture.height;

            addToBatch(sprite->texture.glTexture, x, y, w, h, uvOffX, uvOffY, uvScX, uvScY, -obj->transform.getWorldRotation());
        } else {
            flushBatch();
            renderColor(x, y, w, h, sprite->color, -worldRot);
        }
    }
    flushBatch();

    // draw texts
    batchVertices.clear();
    currentBatchTexture = 0;

    for (const auto* obj : renderList) {
        const auto text = obj->getComponent<Text>();
        if (!text || !text->texture.isValid() || text->srcRect.w <= 0 || text->srcRect.h <= 0)
            continue;

        if (text->texture.glTexture == 0)
            continue;

        Vector2 worldPos = obj->transform.getWorldPosition();
        Vector2 worldScale = obj->transform.getWorldScale();
        float worldRot = obj->transform.getWorldRotation();

        const int w = static_cast<int>(text->srcRect.w * worldScale.x * camera.zoom);
        const int h = static_cast<int>(text->srcRect.h * worldScale.y * camera.zoom);

        float relX = (worldPos.x - camera.transform.getWorldPosition().x) * camera.zoom * Units::PixelsPerMeter;
        float relY = (camera.transform.getWorldPosition().y - worldPos.y) * camera.zoom * Units::PixelsPerMeter;

        float x = relX + (screenWidth / 2.0f) - (w / 2.0f);
        float y = relY + (screenHeight / 2.0f) - (h / 2.0f);

        float uvOffX = static_cast<float>(text->srcRect.x) / text->texture.width;
        float uvOffY = static_cast<float>(text->srcRect.y) / text->texture.height;
        float uvScX = static_cast<float>(text->srcRect.w) / text->texture.width;
        float uvScY = static_cast<float>(text->srcRect.h) / text->texture.height;

        addToBatch(text->texture.glTexture, x, y, w, h, uvOffX, uvOffY, uvScX, uvScY, -worldRot);
    }
    flushBatch();
}

void OpenGLRenderer::endFrame() {
    SDL_GL_SwapWindow(window);
    dirtyList = false;
}

void OpenGLRenderer::renderLogs(int g_textures_created, int height) {
    spriteShader->use();
    setupProjection();

    batchVertices.clear();
    currentBatchTexture = 0;

    for (size_t i = 0; i < AllLogs.size(); i++) {
        auto& entry = AllLogs[i];

        if (!entry.texture.isValid()) {
            entry.texture = createTextureWithText(entry.message, renderer, chooseColor(entry.type), "font", 16);
            if (entry.texture.isValid())
                ++g_textures_created;
            if (!entry.texture.isValid())
                continue;
        }

        float w = entry.texture.width;
        float h = entry.texture.height;
        float y = height - (static_cast<int>(i) * (h + 5) + 50);
        float x = 25;

        if (entry.texture.glTexture) {
            addToBatch(entry.texture.glTexture, x, y, w, h, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f);
        }
    }
    flushBatch();
}

void OpenGLRenderer::resize(int width, int height) {
    screenWidth = width;
    screenHeight = height;
    glViewport(0, 0, width, height);
}

void OpenGLRenderer::drawDebugPhysics(const Physics& physics, const Camera& camera) {
    auto debugShapes = physics.getDebugShapes();
    if (debugShapes.empty()) return;

    spriteShader->use();
    setupProjection();

    const float lineWidth = 1.0f;

    for (const auto& shape : debugShapes) {
        if (shape.worldVertices.size() < 2) continue;

        SDL_Color color = shape.isTrigger ? SDL_Color{155, 48, 255, 255} : SDL_Color{0, 255, 0, 255};

        for (size_t i = 0; i < shape.worldVertices.size(); ++i) {
            const Vector2& p1 = shape.worldVertices[i];
            const Vector2& p2 = shape.worldVertices[(i + 1) % shape.worldVertices.size()];

            float relX1 = (p1.x - camera.transform.getWorldPosition().x) * camera.zoom * Units::PixelsPerMeter;
            float relY1 = (camera.transform.getWorldPosition().y - p1.y) * camera.zoom * Units::PixelsPerMeter;
            float x1 = relX1 + (screenWidth / 2.0f);
            float y1 = relY1 + (screenHeight / 2.0f);

            float relX2 = (p2.x - camera.transform.getWorldPosition().x) * camera.zoom * Units::PixelsPerMeter;
            float relY2 = (camera.transform.getWorldPosition().y - p2.y) * camera.zoom * Units::PixelsPerMeter;
            float x2 = relX2 + (screenWidth / 2.0f);
            float y2 = relY2 + (screenHeight / 2.0f);

            float dx = x2 - x1;
            float dy = y2 - y1;
            float length = std::sqrt(dx * dx + dy * dy);
            if (length < 0.001f) continue;

            float angleRad = std::atan2(dy, dx);
            float angleDeg = angleRad * 180.0f / 3.14159265358979f;

            float cx = (x1 + x2) * 0.5f;
            float cy = (y1 + y2) * 0.5f;

            float rectX = cx - length * 0.5f;
            float rectY = cy - lineWidth * 0.5f;

            renderColor(rectX, rectY, length, lineWidth, color, angleDeg);
        }
    }
}
