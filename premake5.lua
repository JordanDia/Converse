workspace "ChatProject"
    architecture "x64"
    startproject "Client"  -- default project when opening the solution
    configurations { "Debug", "Release" }

    -- Common settings for all projects
    flags { "MultiProcessorCompile" }

project "Client"
    location "Client"
    kind "ConsoleApp"
    language "C++"
    cppdialect "C++23"
    targetdir "bin/%{cfg.buildcfg}"

    files { "Client/**.h", "Client/**.cpp" }

    includedirs { "Client" }

    filter "system:windows"
        systemversion "latest"
        links { "Ws2_32" }  -- Winsock library

project "Server"
    location "Server"
    kind "ConsoleApp"
    language "C++"
    cppdialect "C++23"
    targetdir "bin/%{cfg.buildcfg}"

    files { "Server/**.h", "Server/**.cpp" }
    includedirs { "Server" }

    filter "system:windows"
        systemversion "latest"
        links { "Ws2_32" }  -- Winsock library
