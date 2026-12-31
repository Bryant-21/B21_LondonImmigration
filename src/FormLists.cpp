#include "pch.h"

#include "FormLists.h"

#include "Rules.h"

#include "fusionframework/FormLookup.h"
#include "fusionframework/PluginCatalog.h"

namespace b21li::formlists
{
    void Apply()
    {
        std::size_t added = 0, missing = 0, skipped = 0;
        for (const auto& document : fusionframework::catalog::LoadDocuments("B21_LondonImmigration", "FormLists")) {
            for (const auto& entry : rules::ParseFormLists(document.json, skipped)) {
                auto* list = fusionframework::forms::LookupForm<RE::BGSListForm>(entry.list.id, entry.list.plugin);
                if (!list) {
                    missing += entry.forms.size();
                    continue;
                }
                for (const auto& key : entry.forms) {
                    auto* form = fusionframework::forms::LookupForm(key.id, key.plugin);
                    if (!form) ++missing;
                    else if (!list->ContainsItem(form)) {
                        list->arrayOfForms.push_back(form);
                        ++added;
                    }
                }
            }
        }
        REX::INFO("form lists: {} London forms added ({} not loaded, {} malformed keys)", added, missing, skipped);
    }
}
