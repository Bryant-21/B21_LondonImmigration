
includes("lib/commonlibf4")
includes(path.join(os.getenv("FUSIONFRAMEWORK_DIR") or "extern/fusion-framework-fo4", "xmake.lua"))

set_project("B21_LondonImmigration")
set_version("4.1.0")
set_languages("c++23")
set_encodings("utf-8")
set_warnings("allextra")

add_rules("mode.debug", "mode.releasedbg")
set_defaultmode("releasedbg")

add_requires("doctest", "nlohmann_json")

target("B21_LondonImmigration")
    add_rules("commonlibf4.plugin", {
        name = "B21_LondonImmigration",
        author = "B21",
        description = "Runtime support for BACUP Fallout: London conversions"
    })
    set_basename("B21_LondonImmigration")
    add_files("src/**.cpp")
    add_headerfiles("src/**.h")
    add_includedirs("src")
    fusionframework_use()
    fusionui_use()
    add_includedirs("include")
    add_packages("nlohmann_json")
    add_defines("COMMONLIB_RUNTIMECOUNT=3")
    add_shflags("/PDBALTPATH:B21_LondonImmigration.pdb", { force = true })
    add_shflags("/PDBSTRIPPED:$(builddir)/B21_LondonImmigration.stripped.pdb", { force = true })
    set_pcxxheader("src/pch.h")

    after_build(function (target)
        local plugin_dir = path.join(os.projectdir(), "F4SE/Plugins")
        os.mkdir(plugin_dir)
        os.cp(target:targetfile(), plugin_dir)
        if os.isfile(target:symbolfile()) then
            os.cp(target:symbolfile(), plugin_dir)
        end
        os.cp(path.join(os.projectdir(), "assets/translations/B21_LondonImmigrationUI_*.txt"), plugin_dir)
    end)

