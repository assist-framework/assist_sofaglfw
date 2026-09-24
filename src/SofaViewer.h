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

private:
    struct Impl;
    std::shared_ptr<Impl> m_impl;
};

}
