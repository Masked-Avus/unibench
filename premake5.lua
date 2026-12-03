workspace "unibench"
    configurations { "debug", "release" }
    location "build/"

    project "unibench"
        kind "None"
        language "C++"
        cppdialect "C++11"
        location ("build/%{prj.name}/" .. _ACTION)
        warnings "Extra"
        fatalwarnings "All"
        files "unibench.hpp"

    project "unibench-tests"
        kind "ConsoleApp"

        language "C++"
        cppdialect "C++11"

        location ("build/%{prj.name}/" .. _ACTION)
        objdir "obj/"
        targetname "%{prj.name}"
        targetdir "bin/%{prj.name}/%{cfg.buildcfg}"

        warnings "Extra"
        fatalwarnings "All"

        files "tests.cpp"

        filter "configurations:debug"
            symbols "On"
        
        filter { "action:gmake*", "configurations:debug" }
            buildoptions "-ggdb"

        filter "configurations:release"
            optimize "On"
