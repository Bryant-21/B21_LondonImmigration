#include "pch.h"

#include "Traits.h"

#include "fusionframework/Translations.h"
#include "fusionui/FusionUI.h"
#include "fusionui/GameStyle.h"
#include "fusionui/Tasks.h"
#include "fusionui/fo4/Hud.h"
#include "fusionui/fo4/Style.h"
#include "fusionui/fo76/Style.h"
#include "fusionui/fo76/Theme.h"
#include "styles/Controls.h"
#include "styles/Frames.h"
#include "styles/HudDraw.h"

#include <F4SE/API.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <mutex>
#include <vector>

namespace b21li::traits
{
    namespace
    {
        namespace fo4 = fusionui::fo4;
        namespace hd = fusionui::styles::hudDraw;
        namespace frames = fusionui::styles::frames;
        namespace controls = fusionui::styles::controls;
        using fusionframework::translations::Text;

        // The kit's 720-line units.
        constexpr float kLeft = 340.0F, kTop = 90.0F, kWidth = 600.0F, kRow = 28.0F, kText = 16.0F, kPad = 24.0F, kDescription = 84.0F;

        struct Trait
        {
            RE::BGSPerk* perk;
            std::string name, description;
            bool chosen = false;
        };

        // Written by the script and main threads while the menu is closed, by the render thread while it is open.
        std::mutex lock;
        std::vector<Trait> traits;
        int points = 0;
        std::atomic_bool pending{ false };

        void ApplyStyle()
        {
            namespace theme = fusionui::modern::theme;
            const auto style = fusionui::gamestyle::Current();
            fo4::hud::layout::SetFo76Minimal(style.minimal);
            fusionui::gamestyle::SetLondonType(style.london);
            fusionui::fo76::theme::SetScheme(style.family == theme::Family::Fallout76 ? style.scheme : fusionui::fo76::theme::ColorScheme::Hud);
            fusionui::fo76::theme::SetHighlight(style.highlight);
            theme::SetAppearanceClient("B21_LondonImmigration", { .family = theme::Family::Fallout4 });
            auto appearance = theme::CurrentAppearance();
            if (appearance.family != style.family) {
                appearance.family = style.family;
                theme::SetAppearance(appearance, false);
            }
        }

        class Menu final : public fusionui::Client
        {
        public:
            void OnContextCreated(const fusionui::FrameContext&) override { fo4::InitContext(); }

            bool PrepareAppearance() override
            {
                ApplyStyle();
                return true;
            }

            void OnFocusChanged(bool a_focused) override
            {
                // The key that closed the SPECIAL screen may still be down.
                if (a_focused) selected_ = 0, wait_ = 0.35F;
            }

            void Draw(const fusionui::FrameContext& a_frame) override
            {
                const std::scoped_lock guard(lock);
                wait_ = std::max(0.0F, wait_ - a_frame.deltaSeconds);
                const auto nav = fo4::ReadNav();
                const bool armed = wait_ <= 0.0F;
                const int done = static_cast<int>(traits.size()), rows = done + 1;
                if (armed && nav.dy != 0) selected_ = (selected_ + nav.dy + rows) % rows;
                selected_ = std::clamp(selected_, 0, done);
                const int left = points - static_cast<int>(std::ranges::count_if(traits, &Trait::chosen));

                const auto ink = fusionui::fo76::theme::MenuInk();
                fo4::BeginMenu("##b21li-traits", 0.5F, fo4::kFo76Stage);
                const float height = 52.0F + static_cast<float>(rows) * kRow + kDescription + 40.0F;
                float y = frames::TitledPanel(kLeft, kTop, kWidth, height, Text("TRAITS"), ink, true) + 6.0F;
                hd::Text(kLeft + kPad, y, kText, Text("Choices left") + "  " + std::to_string(left), ink, fo4::Align::Left, false);
                y += 28.0F;
                int pressed = -1;
                for (int i = 0; i < rows; ++i, y += kRow) {
                    const controls::Rect box{ kLeft + 12.0F, y, kWidth - 24.0F, kRow - 3.0F };
                    const bool hovered = controls::Hover(box);
                    if (hovered && controls::PointerSelects()) selected_ = i;
                    if (hovered && armed && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) pressed = i;
                    const bool on = i == selected_;
                    if (on) frames::Highlight(box, ink);
                    const auto rowInk = on ? frames::OnHighlight(ink) : ink;
                    if (i < done && traits[i].chosen) hd::Box(box.x + 8.0F, box.y + (box.height - 10.0F) / 2.0F, 10.0F, 10.0F, rowInk);
                    hd::Text(box.x + 28.0F, hd::TextTop(box.y, box.height, kText, false), kText, i < done ? traits[i].name : Text("Done"), rowInk,
                        fo4::Align::Left, false, box.width - 40.0F);
                }
                if (selected_ < done) hd::Wrapped(kLeft + kPad, y + 8.0F, 14.0F, kWidth - 2.0F * kPad, traits[selected_].description, ink, false, fo4::Align::Left);

                const auto choose = Text("Choose"), finish = Text("Done");
                const std::array<fo4::Hint, 2> hints{ { { FUSIONUI_PAD_A, fo4::AcceptKeyName(), choose.c_str() }, { FUSIONUI_PAD_B, "Tab", finish.c_str() } } };
                const int hint = controls::ScreenHints(hints, ink, armed);
                fo4::EndMenu();
                if (!armed) return;
                if (pressed < 0 && (nav.accept || hint == 0)) pressed = selected_;
                if (nav.cancel || hint == 1) pressed = done;
                if (pressed == done) Finish();
                else if (pressed >= 0 && (traits[pressed].chosen || left > 0)) traits[pressed].chosen = !traits[pressed].chosen;
            }

        private:
            void Finish()
            {
                std::vector<RE::BGSPerk*> perks;
                for (const auto& trait : traits)
                    if (trait.chosen) perks.push_back(trait.perk);
                wait_ = 1.0e9F;
                fusionui::Close(*this);
                fusionui::QueueGameTask([perks = std::move(perks)] {
                    auto* player = RE::PlayerCharacter::GetSingleton();
                    for (auto* perk : perks) player->AddPerk(perk, 0);
                    REX::INFO("{} London trait(s) chosen", perks.size());
                });
            }

            int selected_ = 0;
            float wait_ = 0.0F;
        } menu;

        void OpenTraitsMenu(std::monostate, RE::BGSListForm* a_list, std::int32_t a_points, bool)
        {
            auto* player = RE::PlayerCharacter::GetSingleton();
            if (!a_list || !player || fusionui::IsOpen(menu)) return;
            std::vector<Trait> offered;
            for (auto* form : a_list->arrayOfForms) {
                auto* perk = form ? form->As<RE::BGSPerk>() : nullptr;
                if (!perk || player->GetPerkRank(perk) != 0) continue;
                RE::BSString description;
                perk->GetDescription(description, perk);
                offered.push_back({ perk, perk->fullName.c_str(), description.c_str() });
            }
            const std::scoped_lock guard(lock);
            traits = std::move(offered);
            points = a_points;
            pending = !traits.empty();
        }
    }

    void Install()
    {
        fusionui::Register(menu, { .name = "B21_LondonImmigration Traits", .modal = true, .pausesGame = true });
    }

    bool Bind(RE::BSScript::IVirtualMachine* a_vm)
    {
        a_vm->BindNativeMethod("PRKF:PRKF", "OpenTraitsMenuFL", OpenTraitsMenu);
        return true;
    }

    void OpenPending()
    {
        if (pending && fusionui::Open(menu)) pending = false;
    }
}
