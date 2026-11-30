//
// Created by ded on 31.10.2026.
//

#pragma once

namespace cgems::client::render::entity {
    class CGemsSceneEntitiesCollection;
}

namespace cgems::client::render::scene::imgui {
    struct CGemsVkImGuiTextureData;
}

namespace cgems::client::render::scene::deferred::context {
    class CGemsSceneResourcesInitializer;
}

namespace cgems::test_logic {
    void initSceneResources(client::render::scene::deferred::context::CGemsSceneResourcesInitializer& sceneResourcesInitializer);

    void initSceneObjects(client::render::entity::CGemsSceneEntitiesCollection& entitiesCollection);

    std::vector<client::render::scene::imgui::CGemsVkImGuiTextureData> iniImGui();

    void renderImGuiWindow();

    void updateInput(double deltaTime);
}