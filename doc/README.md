# SOFA ImGui in ASSIST

`assist_sofaglfw` makes the upstream SOFA ImGui interface available for an
`assist::sofaplugin::SofaRoot` already loaded in ASSIST. It does not copy the
SOFA GUI or render its docking widgets inside an ASSIST panel. Instead, the
ASSIST panel launches the upstream GUI in a separate GLFW window attached to
the same SOFA scene.

## Open the GUI

1. Load a scene containing a `SofaRoot` and load `assist_sofaglfw`.
2. In ASSIST's **Custom Gui** selector, choose **SofaGui** and select **Create**.
3. In the new panel, click the name of the `SofaRoot` to inspect.
4. Close the SOFA window normally or use **Close SOFA GUI** in the ASSIST panel.

When the SOFA window is open, its own loop advances that root and draws its
scene. If ASSIST was already scheduling animation for the same root, that
scheduler callback is temporarily suspended and restored when the window
closes. Other ASSIST scenes and windows continue to run. Only one SOFA GUI
window can be open at a time because the upstream viewer shares window state.

```
ASSIST CustomGUIFactory -> SofaGui panel -> SofaViewer bridge
                                            -> upstream ImGuiGUI
                                            -> upstream SofaGLFWBaseGUI
                                            -> selected SofaRoot
```

ASSIST owns the GLFW process lifetime. The bridge preserves the previous
OpenGL context when it opens or closes the SOFA window, and destroys SOFA's
OpenGL resources with the SOFA context active. The initial window size is
1280 × 800; older saved sizes smaller than 960 × 640 are enlarged. `SofaImGui` is built
with the ImGui revision pinned by SOFA and its ImGui symbols are private to
that library; the ASSIST panel continues to use ASSIST's ImGui version.

The bridge lives in `src/`. SOFA GLFW, SOFA ImGui, docking ImGui, and
`imoguizmo` are Git submodules at pinned commits. Initialize them with
`git submodule update --init --recursive` before building; this plugin does
not fetch sources from CMake. An X11 display and an OpenGL context are
required to open the window.

Runtime preferences are written under `$XDG_CONFIG_HOME/assist/sofa-glfw`
(or `~/.config/assist/sofa-glfw` when `XDG_CONFIG_HOME` is unset). They are
never written to the ASSIST core source directory.

The SOFA window is attached to the selected scene at creation time. Opening
a different file from SOFA's own file menu changes the SOFA viewer scene, not
the ASSIST graph; reload that scene in ASSIST to reconnect both applications.
