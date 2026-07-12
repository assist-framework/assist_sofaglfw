#pragma once

#include <assist/visual/custom_gui/BaseCustomGUI.h>
#include <assist/core/factory/TreeFactory.h>
#include <assist/sofaplugin/SofaRoot.h>

// #include <SofaImGui/ImGuiGUI.h>
#include <SofaImGui/ImGuiGUIEngine.h>
#include <SofaGLFW/SofaGLFWBaseGUI.h>
#include <assist/visual/GlfwBackend.h>

namespace assist::visual::imgui {

class SofaGui : public visual::BaseCustomGUI, public sofaglfw::SofaGLFWBaseGUI {
public:
    SofaGui() {


        m_engine.init();
    }

    void draw(visual::MainWindow* mw) override {
        auto w = GlfwBackend::getGLFWWindow(mw);
        if (w == NULL) return;


        m_engine.beforeDraw(w);

        auto r = core::Context::getRootContext()->getFastAccess<sofaplugin::SofaRoot>();
        for (auto root : r->get()) {

        }

        m_engine.startFrame(this);
        m_engine.endFrame();

        m_engine.afterDraw();
    }
private:

    sofaimgui::ImGuiGUIEngine m_engine;
};

} // namespace assist::visual::imgui
