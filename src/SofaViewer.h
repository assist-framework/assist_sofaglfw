#pragma once

#include <memory>

namespace assist::sofaplugin { class SofaRoot; }

namespace assist::visual::imgui {

class SofaViewer {
public:
    SofaViewer();
    ~SofaViewer();

    bool open(sofaplugin::SofaRoot * root);
    void close();
    bool isOpen() const;

    // Window navigation helpers. They never transfer ownership of either
    // window; they only show/focus windows already owned by ASSIST/SofaGLFW.
    bool showAssistWindow();
    bool focusSofaWindow();
    bool isStandaloneMode() const;

private:
    struct Impl;
    std::shared_ptr<Impl> m_impl;
};

}
