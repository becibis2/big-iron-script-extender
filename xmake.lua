-- Big Iron Script Extender: an F4SE plugin that brings JIP LN / JohnnyGuitar NVSE
-- style functions to Fallout 4 Papyrus.
includes("extern/commonlibf4")

set_project("BigIron")
set_version("0.1.0")
set_license("GPL-3.0")
set_languages("c++23")
set_warnings("allextra")

add_rules("mode.debug", "mode.releasedbg")
add_rules("plugin.vsxmake.autoupdate")

target("BigIron")
    add_rules("commonlibf4.plugin", {
        name = "BigIron",
        author = "Big Iron Team",
        description = "Big Iron Script Extender - JIP LN / JohnnyGuitar style Papyrus functions for Fallout 4"
    })

    add_files("src/**.cpp")
    add_headerfiles("src/**.h")
    add_includedirs("src", "include")
    add_headerfiles("include/BigIronAPI.h")
    set_pcxxheader("src/pch.h")
