#include <SofaGui.h>
#include <assist/visual/custom_gui/CustomGUIFactory.h>
#include <assist/core/model/Context.h>
#include <assist/sofaplugin/SofaRoot.h>
#include <imgui.h>

namespace assist::visual::imgui {

SofaGui::SofaGui() = default;
SofaGui::~SofaGui() = default;

void SofaGui::draw(visual::MainWindow *) {
    if (m_viewer.isOpen()) {
        ImGui::TextUnformatted("The upstream SOFA ImGui interface is open in its own GLFW window.");
        ImGui::TextUnformatted("F10 from the SOFA window returns to ASSIST.");
        if (ImGui::Button("Focus SOFA GUI")) m_viewer.focusSofaWindow();
        ImGui::SameLine();
        if (ImGui::Button("Close SOFA GUI")) m_viewer.close();
        return;
    }

    auto roots = core::RootContext::getRootContext()->getFastAccess<sofaplugin::SofaRoot>();
    if (!roots || roots->get().empty()) {
        ImGui::TextUnformatted("Load a SofaRoot before opening the SOFA GUI.");
        return;
    }

    ImGui::TextUnformatted("Open a SOFA scene in the upstream docking GUI:");
    for (auto * root : roots->get()) {
        if (!root) continue;
        ImGui::PushID(root);
        if (ImGui::Button(root->getName())) m_viewer.open(root);
        ImGui::PopID();
    }
}

int SofaGuiInt = visual::CustomGUIFactory::RegisterClass()
    .add<SofaGui>("Open the upstream SOFA ImGui interface for an Assist SofaRoot");

}
