#include <SofaGui.h>
#include <assist/visual/custom_gui/CustomGUIFactory.h>
#include <assist/visual/custom_gui/CustomGUI/CustomGuiContext.h>
#include <assist/core/model/Context.h>
#include <assist/sofaplugin/SofaRoot.h>
#include <imgui.h>

namespace assist::visual::imgui {

SofaGui::SofaGui() = default;
SofaGui::~SofaGui() = default;

void SofaGui::draw(visual::MainWindow * window) {
    const bool buttonPressed = ImGui::Button("ASSIST GUI (F10)");
    const bool showAssist = buttonPressed || ImGui::IsKeyPressed(ImGuiKey_F10);
    if (showAssist) {
        auto * context = core::RootContext::getRootContext()->internalData().get_or_create<visual::CustomGuiContainer>()->getContext();
        if (window && context) window->selectTab(context->getName());
    }
    ImGui::SameLine();
    if (ImGui::Button("Open upstream SOFA GUI")) {
        auto roots = core::RootContext::getRootContext()->getFastAccess<sofaplugin::SofaRoot>();
        if (roots && !roots->get().empty()) m_viewer.open(roots->get().front());
    }
    if (m_viewer.isOpen()) {
        ImGui::SameLine();
        if (ImGui::Button("Close upstream GUI")) m_viewer.close();
    }
    auto roots = core::RootContext::getRootContext()->getFastAccess<sofaplugin::SofaRoot>();
    if (!roots || roots->get().empty()) {
        ImGui::TextUnformatted("Load a SofaRoot to display the SOFA scene.");
        return;
    }
    m_viewport.draw(window);
}

int SofaGuiInt = visual::CustomGUIFactory::RegisterClass()
    .add<SofaGui>("Render SOFA in an ASSIST tab; optionally open upstream SOFA ImGui");

}
