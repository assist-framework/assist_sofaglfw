#include <SofaGui.h>
#include <assist/visual/custom_gui/CustomGUIFactory.h>
#include <assist/visual/custom_gui/CustomGUI/CustomGuiContext.h>
#include <assist/core/model/Context.h>
#include <assist/sofaplugin/SofaRoot.h>
#include <assist/sofaplugin/SofaExternalViewer.h>
#include <imgui.h>
#include <cstdlib>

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
    auto roots = core::RootContext::getRootContext()->getFastAccess<sofaplugin::SofaRoot>();
    if (!roots || roots->get().empty()) {
        ImGui::TextUnformatted("Load a SofaRoot to display the SOFA scene.");
        return;
    }

    const auto & available = roots->get();
    if (m_selectedRoot >= available.size()) m_selectedRoot = 0;
    if (available.size() > 1 && ImGui::BeginCombo("SofaRoot", available[m_selectedRoot]->getName())) {
        for (size_t i=0;i<available.size();++i) {
            if (ImGui::Selectable(available[i]->getName(), i==m_selectedRoot)) m_selectedRoot = i;
        }
        ImGui::EndCombo();
    }
    if (!m_viewer.isOpen() && ImGui::Button("Open legacy SOFA GUI")) m_viewer.open(available[m_selectedRoot]);
    if (m_viewer.isOpen()) {
        ImGui::SameLine();
        if (ImGui::Button("Close legacy GUI")) m_viewer.close();
    }
    if (std::getenv("ASSIST_SOFA_STANDALONE")) return;
    m_viewport.draw(window);
}

int SofaGuiInt = visual::CustomGUIFactory::RegisterClass()
    .addWithLauncher<SofaGui>("Open the legacy SOFA viewer", [] {
        auto roots = core::RootContext::getRootContext()->getFastAccess<sofaplugin::SofaRoot>();
        return roots && !roots->get().empty() &&
            sofaplugin::SofaExternalViewer::open(roots->get().front());
    });

}
