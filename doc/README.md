# SOFA ImGui in ASSIST

`assist_sofaglfw` bridges ASSIST with the **upstream** SofaGLFW/SofaImGui GUI.
The SofaGLFW and SofaImGui sources remain untouched: keep their Git submodule on
whatever upstream revision/branch you want (for example `master`) and update it
normally.

The plugin has two modes:

1. the normal ASSIST `SofaGui` panel can open SofaImGui for any loaded
   `SofaRoot`;
2. the `assist_sofa` executable starts ASSIST in a SOFA-primary standalone
   mode.

## Standalone launcher

```bash
assist_sofa scene.scn
assist_sofa scene.flow
assist_sofa scene.ts
assist_sofa scene.cm
```

`assist_sofa` does **not** implement another scene loader and does not duplicate
ASSIST initialization. It executes the normal `assist_main`, forwards all
arguments unchanged and enables two environment flags:

```text
ASSIST_SOFA_STANDALONE=1
ASSIST_SOFA_AUTOSTART=1
```

Consequently the scene extension is handled by the normal
`AstParserRegistry`. If `.cm`, `.flow`, `.ts`, `.scn`, or a future format loads a
`SofaRoot`, the first `SofaRoot` is automatically opened with upstream
SofaImGui. If a file contains no `SofaRoot`, ASSIST simply remains the visible
interface.

The launcher first looks for `assist_main` next to itself and then in `PATH`.
It can be overridden with:

```bash
ASSIST_MAIN_EXECUTABLE=/path/to/assist_main assist_sofa scene.scn
```

Use `assist_sofa --assist-sofa-help` for the launcher-specific help. All other
arguments are passed to `assist_main` unchanged.

## Switching between SOFA and ASSIST

In standalone mode the ASSIST GLFW window is **hidden, not destroyed** after
SofaImGui has opened. This is important: ASSIST still owns the application
lifetime and scheduler.

From the SOFA window:

- press **F10** to show and focus ASSIST;
- open **Windows > ASSIST** to display the small upstream SofaImGui extension
  panel, then click **Show / focus ASSIST**;
- closing the SOFA GUI brings the ASSIST window back instead of leaving the
  application with no visible window;
- closing the ASSIST host while the SOFA standalone window is active hides the
  host instead of terminating the process.

The `ASSIST` panel uses SofaImGui's public `BaseAdditionalGUI` /
`MainAdditionGUIRegistry` extension API when that API is available in the
checked-out upstream revision. The source is owned by this plugin and injected
into the `SofaImGui` CMake target with `target_sources`; no SofaImGui source is
patched. On an older SofaImGui revision without the AdditionalGUI API, the
bridge still builds without that panel and F10 remains the navigation path.

## Normal ASSIST mode

1. Load a scene containing a `SofaRoot` and load/autoload `assist_sofaglfw`.
2. In ASSIST's **Custom Gui** selector, create **SofaGui**.
3. Click the `SofaRoot` name.
4. Use **Focus SOFA GUI** to return to SofaImGui, or close it normally.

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
