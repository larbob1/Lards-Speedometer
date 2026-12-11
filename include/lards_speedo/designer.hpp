#pragma once
#include "theme_export.hpp"
#include "builtin_templates.hpp"
#include <array>
#include <cstddef>
#include <utility>

namespace lards_speedo {
// Standalone editor state; deliberately not used by the gameplay runtime.
// Each successful edit is one undo step. Invalid edits are transactional.
class Designer {
public:
    static constexpr std::size_t history_limit=32;
    Designer() noexcept {
        current_.layers[0]={LayerKind::speed,100,55,48,0,0,0,0xffffffffu,{}};
        current_.layers[1]={LayerKind::unit,100,85,12,0,0,0,0xb4bdcaffu,{}};
        current_.count=2;
    }
    const CustomTheme& theme() const noexcept {return current_;}
    bool can_undo() const noexcept {return undo_count_!=0;}
    bool can_redo() const noexcept {return redo_count_!=0;}
    bool replace_theme(const CustomTheme& candidate) noexcept {
        if(!valid_custom_theme(candidate))return false;
        // Ensure text remains representable by the shared file format.
        for(std::size_t i=0;i<candidate.count;++i){
            const auto& layer=candidate.layers[i];
            if(layer.kind==LayerKind::text){
                const std::string_view value(layer.text.data());
                if(theme_detail::trim(value)!=value)return false;
            }
        }
        push(undo_,undo_count_,current_);
        current_=candidate;redo_count_=0;return true;
    }
    bool use_template(Theme choice) noexcept {
        CustomTheme candidate;
        return builtin_template(choice,candidate)&&replace_theme(candidate);
    }
    bool import_text(std::string_view text) noexcept {
        CustomTheme candidate;
        return parse_custom_theme(text,candidate)&&replace_theme(candidate);
    }
    std::string export_text() const {return export_custom_theme(current_);}
    bool add(const Layer& layer) noexcept {
        if(current_.count>=current_.layers.size())return false;
        auto next=current_;next.layers[next.count++]=layer;
        return replace_theme(next);
    }
    bool edit(std::size_t index,const Layer& layer) noexcept {
        if(index>=current_.count)return false;
        auto next=current_;next.layers[index]=layer;
        return replace_theme(next);
    }
    bool remove(std::size_t index) noexcept {
        if(index>=current_.count)return false;
        auto next=current_;
        for(std::size_t i=index+1;i<next.count;++i)next.layers[i-1]=next.layers[i];
        next.layers[--next.count]={};
        return replace_theme(next);
    }
    bool reorder(std::size_t from,std::size_t to) noexcept {
        if(from>=current_.count||to>=current_.count)return false;
        if(from==to)return true;
        auto next=current_;const auto layer=next.layers[from];
        if(from<to)for(std::size_t i=from;i<to;++i)next.layers[i]=next.layers[i+1];
        else for(std::size_t i=from;i>to;--i)next.layers[i]=next.layers[i-1];
        next.layers[to]=layer;return replace_theme(next);
    }
    bool set_range(unsigned mph) noexcept {
        if(mph==current_.max_mph)return true;
        auto next=current_;next.max_mph=mph;return replace_theme(next);
    }
    bool undo() noexcept {
        if(!can_undo())return false;
        push(redo_,redo_count_,current_);current_=undo_[--undo_count_];return true;
    }
    bool redo() noexcept {
        if(!can_redo())return false;
        push(undo_,undo_count_,current_);current_=redo_[--redo_count_];return true;
    }
    Layout preview(double metres_per_second,Unit unit) const noexcept {
        Settings s;s.unit=unit;
        return make_custom_layout(make_display({metres_per_second,true,true},s),current_);
    }
private:
    using History=std::array<CustomTheme,history_limit>;
    static void push(History& history,std::size_t& count,const CustomTheme& value) noexcept {
        if(count==history.size()){
            for(std::size_t i=1;i<count;++i)history[i-1]=history[i];
            --count;
        }
        history[count++]=value;
    }
    CustomTheme current_{};
    History undo_{},redo_{};
    std::size_t undo_count_{},redo_count_{};
};
} // namespace lards_speedo
