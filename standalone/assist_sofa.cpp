#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

#if defined(__linux__) || defined(__APPLE__)
#include <unistd.h>
#endif

namespace {

std::filesystem::path launcherDirectory(const char * argv0)
{
#if defined(__linux__)
    std::error_code ec;
    auto self = std::filesystem::read_symlink("/proc/self/exe", ec);
    if (!ec && !self.empty())
        return self.parent_path();
#endif
    std::filesystem::path p(argv0 ? argv0 : "assist_sofa");
    if (p.has_parent_path())
        return std::filesystem::absolute(p).parent_path();
    return {};
}

std::string findAssistGui(const char * argv0)
{
    if (const char * explicitPath = std::getenv("ASSIST_GUI_EXECUTABLE"); explicitPath && *explicitPath)
        return explicitPath;

    const auto dir = launcherDirectory(argv0);
    if (!dir.empty()) {
        const auto sibling = dir / "assist_gui";
        std::error_code ec;
        if (std::filesystem::exists(sibling, ec) && !ec)
            return sibling.string();
    }

    return "assist_gui";
}

void printHelp(const char * argv0)
{
    std::cout
        << "Usage: " << (argv0 ? argv0 : "assist_sofa") << " [ASSIST arguments] <scene>\n\n"
        << "Loads the scene with ASSIST, then opens the legacy SOFA GUI.\n"
        << "The file is\n"
        << "forwarded unchanged to ASSIST, so .scn, .flow, .ts, .cm and any future\n"
        << "extension supported by AstParserRegistry keep using the normal loader.\n\n"
        << "Behaviour:\n"
        << "  - one SofaRoot opens directly in the legacy SOFA window;\n"
        << "  - multiple SofaRoots show an ASSIST selector first;\n"
        << "  - F10 shows the still-running ASSIST GUI.\n\n"
        << "Environment:\n"
        << "  ASSIST_GUI_EXECUTABLE=/path/to/assist_gui  override executable lookup\n";
}

} // namespace

int main(int argc, char ** argv)
{
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--assist-sofa-help") == 0) {
            printHelp(argv[0]);
            return 0;
        }
    }

#if defined(__linux__) || defined(__APPLE__)
    setenv("ASSIST_SOFA_AUTOSTART", "1", 1);
    setenv("ASSIST_SOFA_STANDALONE", "1", 1);

    const std::string assistMain = findAssistGui(argv[0]);
    std::vector<char*> forwarded;
    forwarded.reserve(static_cast<std::size_t>(argc) + 3);
    forwarded.push_back(const_cast<char*>(assistMain.c_str()));
    forwarded.push_back(const_cast<char*>("-load"));
    forwarded.push_back(const_cast<char*>("assist_sofaglfw"));
    for (int i = 1; i < argc; ++i)
        forwarded.push_back(argv[i]);
    forwarded.push_back(nullptr);

    execvp(assistMain.c_str(), forwarded.data());
    std::cerr << "assist_sofa: cannot execute '" << assistMain << "': "
              << std::strerror(errno) << "\n"
              << "Set ASSIST_GUI_EXECUTABLE if assist_gui is not next to assist_sofa or in PATH.\n";
    return 127;
#else
    std::cerr << "assist_sofa launcher is currently implemented for POSIX systems.\n";
    return 2;
#endif
}
