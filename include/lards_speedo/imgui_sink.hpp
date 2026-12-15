#pragma once
#include "render.hpp"
#include "selector_overlay.hpp"
#include <imgui.h>
#include <cfloat>

namespace lards_speedo {
// Use only inside the host's active ImGui frame, with its own ImGui DLL/context.
// This sink creates no windows, hooks, input capture or graphics device.
class ImGuiSink {
public:
    explicit ImGuiSink(ImDrawList& draw) noexcept : draw_(draw) {}
    static ImU32 color(std::uint32_t rgba) noexcept {
        return IM_COL32((rgba>>24)&255u,(rgba>>16)&255u,(rgba>>8)&255u,rgba&255u);
    }
    void line(float x,float y,float x2,float y2,float width,std::uint32_t rgba) {
        draw_.AddLine(ImVec2(x,y),ImVec2(x2,y2),color(rgba),width);
    }
    void rectangle(float x,float y,float w,float h,std::uint32_t rgba) {
        draw_.AddRectFilled(ImVec2(x,y),ImVec2(x+w,y+h),color(rgba));
    }
    void arc(float x,float y,float radius,float start,float end,float width,std::uint32_t rgba) {
        constexpr float rad=3.14159265358979323846f/180.0f;
        if(radius<=0 || end<=start) return;
        const int segments=std::clamp(static_cast<int>(std::ceil((end-start)/6.0f)),2,64);
        draw_.PathClear();
        draw_.PathArcTo(ImVec2(x,y),radius,start*rad,end*rad,segments);
        draw_.PathStroke(color(rgba),0,width);
    }
    void text(float x,float y,float size,std::uint32_t rgba,const char* value) {
        ImFont* font=ImGui::GetFont();
        if(!font || size<=0) return;
        const ImVec2 extent=font->CalcTextSizeA(size,FLT_MAX,0,value);
        draw_.AddText(font,size,ImVec2(x-extent.x*0.5f,y-extent.y*0.5f),color(rgba),value);
    }
    void text_fit(float x,float y,float size,std::uint32_t rgba,const char* value,float max_width) {
        ImFont* font=ImGui::GetFont();
        if(!font||size<=0||max_width<=0)return;
        const auto extent=font->CalcTextSizeA(size,FLT_MAX,0,value);
        if(extent.x>max_width)size*=max_width/extent.x;
        text(x,y,size,rgba,value);
    }
private:
    ImDrawList& draw_;
};

inline void draw_imgui(const Layout& layout,const Viewport& viewport) {
    if(layout.count==0 || !ImGui::GetCurrentContext()) return;
    if(auto* draw=ImGui::GetForegroundDrawList()) {
        if(!std::isfinite(viewport.x)||!std::isfinite(viewport.y)||
            !std::isfinite(viewport.scale)||viewport.scale<=0||viewport.scale>10)return;
        draw->PushClipRect(ImVec2(viewport.x,viewport.y),
            ImVec2(viewport.x+200*viewport.scale,viewport.y+120*viewport.scale),true);
        // Balance our clip stack even if a drawing operation throws.
        struct ClipGuard {
            ImDrawList& draw;
            ~ClipGuard(){draw.PopClipRect();}
        } clip{*draw};
        ImGuiSink sink(*draw);
        render(layout,viewport,sink);
    }
}
inline bool draw_selector_imgui(const UiSnapshot& ui,float width,float height) {
    if(!selector_drawable(ui,width,height)||!ImGui::GetCurrentContext()||!ImGui::GetFont())return false;
    if(auto* draw=ImGui::GetForegroundDrawList()) {
        ImGuiSink sink(*draw);
        render_selector(ui,width,height,sink);
        return true;
    }
    return false;
}
} // namespace lards_speedo
