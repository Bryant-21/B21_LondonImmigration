#pragma once
// Pure logic: no RE:: types, so the host tests can include it.
#include "fusionframework/PluginCatalogRules.h"

#include <nlohmann/json.hpp>

#include <array>
#include <format>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace b21li::rules
{
    inline constexpr std::string_view kLondonPlugin = "LondonWorldSpace.esm";

    // Bethesda's own content: Fallout 4, its DLC and Creation Club files.
    inline bool IsVanillaFile(std::string_view name)
    {
        constexpr std::array<std::string_view, 7> official{ "fallout4.esm", "dlcrobot.esm", "dlcworkshop01.esm", "dlccoast.esm",
            "dlcworkshop02.esm", "dlcworkshop03.esm", "dlcnukaworld.esm" };
        const auto lower = fusionframework::catalog::LowerAscii(name);
        for (const auto file : official)
            if (lower == file) return true;
        return lower.starts_with("cc") && (lower.ends_with(".esl") || lower.ends_with(".esm"));
    }

    // Whether the Story Manager leaves out a quest of `file`: vanilla ones in London, London's anywhere else.
    inline bool SkipsQuest(std::string_view file, bool inLondon)
    {
        using fusionframework::catalog::LowerAscii;
        return inLondon ? IsVanillaFile(file) : LowerAscii(file) == LowerAscii(kLondonPlugin);
    }

    // The replies to one choice run from its own index up to the next choice that has words. Calls `end` with the last random
    // reply of each choice.
    template <class Choice, class Random, class End>
    void ForEachRandomEnd(std::size_t replies, Choice startsChoice, Random isRandom, End end)
    {
        std::optional<std::size_t> last;
        for (std::size_t i = 0; i < replies; ++i) {
            if (startsChoice(i) && last) end(*std::exchange(last, std::nullopt));
            if (isRandom(i)) last = i;
        }
        if (last) end(*last);
    }

    // "1:05"; a countdown never shows less than 0:00.
    inline std::string Clock(int seconds)
    {
        seconds = seconds < 0 ? 0 : seconds;
        return std::format("{}:{:02}", seconds / 60, seconds % 60);
    }

    // "ObjectID:Plugin", the toolkit's key order (fusionframework::catalog::ParseFormKey takes "Plugin:ObjectID").
    inline std::optional<fusionframework::catalog::FormKey> ParseKey(std::string_view text)
    {
        const auto colon = text.find(':');
        if (colon == std::string_view::npos) return std::nullopt;
        auto key = fusionframework::catalog::ParseFormKey(std::string(text.substr(colon + 1)) + ":" + std::string(text.substr(0, colon)));
        if (!key || key->id > 0xFFFFFF) return std::nullopt;
        return key;
    }

    struct ListAdditions
    {
        fusionframework::catalog::FormKey list;
        std::vector<fusionframework::catalog::FormKey> forms;
    };

    // {"lists": {"<list key>": ["<form key>", ...]}}; malformed keys are dropped and counted in `skipped`.
    inline std::vector<ListAdditions> ParseFormLists(const nlohmann::json& document, std::size_t& skipped)
    {
        std::vector<ListAdditions> out;
        const auto lists = document.find("lists");
        if (lists == document.end() || !lists->is_object()) return out;
        for (const auto& [listText, forms] : lists->items()) {
            const auto list = ParseKey(listText);
            if (!list || !forms.is_array()) {
                ++skipped;
                continue;
            }
            ListAdditions entry{ *list, {} };
            for (const auto& form : forms) {
                const auto key = form.is_string() ? ParseKey(form.get<std::string>()) : std::nullopt;
                if (key) entry.forms.push_back(*key);
                else ++skipped;
            }
            out.push_back(std::move(entry));
        }
        return out;
    }
}
