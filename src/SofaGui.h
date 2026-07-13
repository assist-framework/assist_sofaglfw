#pragma once

#include <assist/visual/custom_gui/BaseCustomGUI.h>
#include <assist/core/factory/TreeFactory.h>
#include <assist/sofaplugin/SofaRoot.h>

// #include <SofaImGui/ImGuiGUI.h>
#include <SofaImGui/ImGuiGUIEngine.h>
#include <SofaImGui/ImGuiDataWidget.h>

#include <SofaGLFW/SofaGLFWBaseGUI.h>
#include <assist/visual/GlfwBackend.h>


namespace assist::visual::imgui {

class SofaGui : public visual::BaseCustomGUI, public sofaglfw::SofaGLFWBaseGUI {
public:
    SofaGui() {
        // auto w = GlfwBackend::getGLFWWindow(mw);
        // if (w == NULL) return;

        m_engine.init();
        auto r = core::Context::getRootContext()->getFastAccess<sofaplugin::SofaRoot>();
        for (auto root : r->get()) {
            this->groot = root->getSofaObject();
            return;
        }
    }

    void draw(visual::MainWindow* ) override {
        m_engine.drawGUI(this);
    }

private:
    sofaimgui::ImGuiGUIEngine m_engine;
};

} // namespace assist::visual::imgui
