#pragma once

//
// Charge le vrai imgui.h
//
#include_next <imgui.h>
#include_next <imgui_impl_opengl3.h>

// -------------------------------------------------
// Compatibilité des couleurs Docking
//
// ATTENTION : ces couleurs n'existent pas dans master.
// Elles ne doivent jamais être réellement utilisées.
// On les mappe sur des couleurs existantes uniquement
// pour permettre la compilation.
// -------------------------------------------------

#ifndef IMGUI_HAS_DOCK

#ifndef ImGuiCol_DockingPreview
#define ImGuiCol_DockingPreview ImGuiCol_DragDropTarget
#endif

#ifndef ImGuiCol_DockingEmptyBg
#define ImGuiCol_DockingEmptyBg ImGuiCol_WindowBg
#endif

#endif

//
// Compatibilité avec Dear ImGui master sans docking
//

#ifndef IMGUI_HAS_DOCK


// -------------------------------------------------
// Types docking absents de la branche master
// -------------------------------------------------

typedef int ImGuiDockNodeFlags;


// -------------------------------------------------
// Flags docking
//
// Valeur volontairement nulle.
// Le but est uniquement de permettre la compilation.
// Le docking sera désactivé.
// -------------------------------------------------

#ifndef ImGuiDockNodeFlags_None
#define ImGuiDockNodeFlags_None                     0
#define ImGuiDockNodeFlags_KeepAliveOnly            0
#define ImGuiDockNodeFlags_NoDockingInCentralNode   0
#define ImGuiDockNodeFlags_PassthruCentralNode      0
#define ImGuiDockNodeFlags_DockSpace                0
#endif


// -------------------------------------------------
// Config docking
//
// SofaImGui ne l'utilise plus actuellement car la ligne
// est commentée:
//
// io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
//
// Mais on laisse la compatibilité au cas où.
// -------------------------------------------------

#ifndef ImGuiConfigFlags_DockingEnable
#define ImGuiConfigFlags_DockingEnable 0
#endif


// -------------------------------------------------
// ImGuiWindowFlags docking absents de master
//
// En mode sans docking, NoDocking n'a aucun effet.
// -------------------------------------------------

#ifndef ImGuiWindowFlags_NoDocking
#define ImGuiWindowFlags_NoDocking 0
#endif


// -------------------------------------------------
// Multi-viewport flag absent de certaines versions
// master.
// Sans backend plateforme associé, il ne fait rien.
// -------------------------------------------------

#ifndef ImGuiConfigFlags_ViewportsEnable
#define ImGuiConfigFlags_ViewportsEnable 0
#endif

namespace ImGui {

// -------------------------------------------------
// DockSpace
//
// Ne crée aucun dockspace.
// Les fenêtres restent des fenêtres ImGui normales.
// -------------------------------------------------

inline ImGuiID DockSpace(ImGuiID id,
    const ImVec2& = ImVec2(0,0),
    ImGuiDockNodeFlags = 0) {
    //
    // Pas de docking disponible.
    // On retourne simplement l'identifiant.
    //
    return id;
}

// -------------------------------------------------
// DockBuilder API
// -------------------------------------------------

inline void DockBuilderRemoveNode(ImGuiID ) {}

inline void DockBuilderAddNode(ImGuiID ,ImGuiDockNodeFlags = 0) {}

inline void DockBuilderSetNodeSize(ImGuiID ,ImVec2 ) {}

inline ImGuiID DockBuilderSplitNode(ImGuiID id,
    ImGuiDir ,
    float ,
    ImGuiID* ,
    ImGuiID* ) {
    //
    // Aucun découpage réel.
    //
    return id;
}

inline void DockBuilderDockWindow(const char* ,ImGuiID ) {}

inline void DockBuilderFinish(ImGuiID ) {}

// -------------------------------------------------
// Multi viewport compatibility
// Sans support viewport, on ignore l'appel.
// -------------------------------------------------

inline void SetNextWindowViewport(ImGuiID) {}

inline void UpdatePlatformWindows() {}

inline void RenderPlatformWindowsDefault() {}

} // namespace ImGui

inline bool ImGui_ImplOpenGL3_CreateFontsTexture()
{
    return ImGui_ImplOpenGL3_CreateDeviceObjects();
}

inline void ImGui_ImplOpenGL3_DestroyFontsTexture()
{
    ImGui_ImplOpenGL3_DestroyDeviceObjects();
}


#endif // IMGUI_HAS_DOCK
