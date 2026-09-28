# SOFA ImGui in ASSIST

`assist_sofaglfw` bridges ASSIST with the **upstream** SofaGLFW/SofaImGui GUI.
The SofaGLFW and SofaImGui sources remain untouched: keep their Git submodule on
whatever upstream revision/branch you want (for example `master`) and update it
normally.

The plugin has two modes:

1. the ASSIST `SofaGui` tab renders loaded `SofaRoot` scenes and can optionally
   open upstream SofaImGui;
2. the `assist_sofa` executable loads through ASSIST, then opens the upstream
   legacy SOFA window as its initial GUI.

## Standalone launcher

```bash
assist_sofa scene.scn
assist_sofa scene.flow
assist_sofa scene.ts
assist_sofa scene.cm
```

`assist_sofa` does **not** implement another scene loader and does not duplicate
ASSIST initialization. It executes the normal `assist_gui`, forwards user
arguments unchanged, adds `-load assist_sofaglfw`, and enables one environment flag:

```text
ASSIST_SOFA_AUTOSTART=1
ASSIST_SOFA_STANDALONE=1
```

Consequently the scene extension is handled by the normal
`AstParserRegistry`. If `.cm`, `.flow`, `.ts`, `.scn`, or a future format loads a
`SofaRoot`, ASSIST opens the legacy SOFA GUI. If there are several roots, an
ASSIST selector lets you choose one before opening it. If a file contains no
`SofaRoot`, ASSIST remains in its ordinary interface.

The launcher first looks for `assist_gui` next to itself and then in `PATH`.
It can be overridden with:

```bash
ASSIST_GUI_EXECUTABLE=/path/to/assist_gui assist_sofa scene.scn
```

Use `assist_sofa --assist-sofa-help` for the launcher-specific help. All other
arguments are passed to `assist_gui` unchanged.

## Switching between SOFA and ASSIST

The legacy SOFA GUI owns its own GLFW window and ImGui context. ASSIST keeps
its host window and scheduler alive while the SOFA window is in front. Press
**F10** in SOFA to reveal the ASSIST window, where you can open an editor or
other specialized views. Closing SOFA also reveals ASSIST.

Normal `assist_gui` usage still offers the ASSIST `SofaGui` OpenGL tab, with an
explicit **Open legacy SOFA GUI** button.

The `ASSIST` panel uses SofaImGui's public `BaseAdditionalGUI` /
`MainAdditionGUIRegistry` extension API when that API is available in the
checked-out upstream revision. The source is owned by this plugin and injected
into the `SofaImGui` CMake target with `target_sources`; no SofaImGui source is
patched. On an older SofaImGui revision without the AdditionalGUI API, the
bridge still builds without that panel and F10 remains the navigation path.

## Normal ASSIST mode

1. Load a scene containing a `SofaRoot` and load/autoload `assist_sofaglfw`.
2. In ASSIST's **Custom Gui** selector, create **SofaGui**.
3. The SOFA scene is rendered in the ASSIST tab. Optionally open upstream
   SofaImGui with the button above the viewport.

Only one SofaImGui viewer is opened by this bridge at a time. The existing
ASSIST scheduler callback for the selected `SofaRoot` is temporarily suspended
while the upstream SofaGLFW loop owns its animation, then restored on close.

## ImGui / GLFW ABI boundary

ASSIST and SofaImGui deliberately keep their Dear ImGui integration separate.
`SofaImGui` is still linked with its own upstream-selected ImGui revision and
its ImGui symbols remain private through `src/SofaImGui.map`.

The additional SOFA-side `ASSIST` panel is therefore compiled **inside the
SofaImGui target**. It uses the upstream SofaImGui ABI and communicates with the
bridge only through three tiny C functions. The regular ASSIST plugin never
calls SofaImGui's private ImGui symbols.

ASSIST owns GLFW's process lifetime. `GlfwGuard.cpp` keeps SofaGLFW from calling
`glfwTerminate()`, while SofaGLFW continues to own and update its own window.
The bridge preserves/restores the current OpenGL context around each SOFA
frame.

Runtime SofaImGui preferences are written under
`$XDG_CONFIG_HOME/assist/sofa-glfw` (or `~/.config/assist/sofa-glfw`).
