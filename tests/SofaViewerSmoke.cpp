#include <SofaViewer.h>
#include <assist/sofaplugin/SofaRoot.h>
#include <assist/core/helper/Scheduler.h>
#include <GLFW/glfw3.h>
#include <imgui.h>

#include <memory>
#include <filesystem>
#include <fstream>
#include <regex>
#include <string>
#include <unistd.h>

namespace {
unsigned savedSize(const std::string & text, const std::string & key) {
    std::smatch match;
    if (!std::regex_search(text, match, std::regex(key + R"(\s*=\s*(\d+))"))) return 0;
    return static_cast<unsigned>(std::stoul(match[1]));
}
}

int main() {
    const auto config = std::filesystem::temp_directory_path()
        / ("assist_sofaglfw_smoke_" + std::to_string(getpid()));
    const auto preferences = config / "assist" / "sofa-glfw" / "imgui" / "settings.ini";
    std::filesystem::create_directories(preferences.parent_path());
    std::ofstream(preferences) << "[Window]\nrememberWindowSize = true\nwindowSizeX = 100\nwindowSizeY = 100\n";
    setenv("XDG_CONFIG_HOME", config.c_str(), 1);

    if (!glfwInit()) return 3;
    GLFWwindow * hostWindow = glfwCreateWindow(64, 64, "ASSIST host", nullptr, nullptr);
    if (!hostWindow) return 4;
    glfwMakeContextCurrent(hostWindow);
    ImGuiContext * hostImGui = ImGui::CreateContext();
    GLFWwindow * secondWindow = glfwCreateWindow(64, 64, "ASSIST second window", nullptr, nullptr);
    if (!secondWindow) return 5;
    glfwMakeContextCurrent(secondWindow);
    ImGuiContext * secondImGui = ImGui::CreateContext();
    glfwMakeContextCurrent(hostWindow);
    ImGui::SetCurrentContext(hostImGui);

    auto root = std::make_shared<assist::sofaplugin::SofaRoot>();
    root->setName("BridgeSmoke");
    root->init();

    assist::visual::imgui::SofaViewer viewer;
    for (unsigned opening = 0; opening < 2; ++opening) {
        glfwMakeContextCurrent(hostWindow);
        if (!viewer.open(root.get())) return 1;
        for (unsigned i = 0; i < 3; ++i) assist::core::helper::Scheduler::step();
        viewer.close();
        assist::core::helper::Scheduler::step();
    }
    glfwMakeContextCurrent(hostWindow);
    std::ifstream file(preferences);
    const std::string settings((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    const bool intact = savedSize(settings, "windowSizeX") >= 960
        && savedSize(settings, "windowSizeY") >= 640
        && !viewer.isOpen() && glfwGetCurrentContext() == hostWindow
        && ImGui::GetCurrentContext() == hostImGui && !glfwWindowShouldClose(hostWindow)
        && !glfwWindowShouldClose(secondWindow);
    glfwMakeContextCurrent(secondWindow);
    ImGui::SetCurrentContext(secondImGui);
    const bool secondIntact = glfwGetCurrentContext() == secondWindow
        && ImGui::GetCurrentContext() == secondImGui;
    ImGui::DestroyContext(secondImGui);
    glfwDestroyWindow(secondWindow);
    glfwMakeContextCurrent(hostWindow);
    ImGui::SetCurrentContext(hostImGui);
    ImGui::DestroyContext(hostImGui);
    glfwDestroyWindow(hostWindow);
    glfwTerminate();
    std::filesystem::remove_all(config);
    return intact && secondIntact ? 0 : 2;
}
