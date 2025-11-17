workspace "Converse"
    architecture "x64"
    startproject "Client"  -- default project when opening the solution
    configurations { "Debug", "Release" }

    -- Common settings for all projects
    flags { "MultiProcessorCompile" }

outputdir = "%{cfg.buildcfg}-%{cfg.architecture}"

IncludeDirs = {
    ["GLFW"] = "%{wks.location}/Client/External/GLFW/include",
    ["Glad"] = "%{wks.location}/Client/External/Glad/include",
    ["ImGui"] = "%{wks.location}/Client/External/imgui",
    ["ImGuiBackends"] = "%{wks.location}/Client/External/imgui/backends",
}

group "Dependencies"
	include "Client/External/GLFW"
    include "Client/External/Glad"
    include "Client/External/imgui"
group ""

project "Client"
    location "Client"
    kind "ConsoleApp"
    language "C++"
    cppdialect "C++23"

    targetdir ("bin/" .. outputdir .. "/%{prj.name}")
    objdir("bin-int/" .. outputdir .. "/%{prj.name}")

    

    defines {
		"GLFW_INCLUDE_NONE",
		"_CRT_SECURE_NO_WARNINGS",
	}


    links {
        "Ws2_32",
        "GLFW",
        "Glad",
        "ImGui",
        "opengl32",
        "Server",
    }

    files {
        "%{prj.name}/Source/**.h",
		"%{prj.name}/Source/**.cpp",

    }

    includedirs {
        "%{prj.name}/Source/",
        IncludeDirs.GLFW,
        IncludeDirs.Glad,
        IncludeDirs.ImGui,
        IncludeDirs.ImGuiBackends,
    }

    filter "system:windows"
        systemversion "latest"


    
        

project "Server"
    location "Server"
    kind "ConsoleApp"
    language "C++"
    cppdialect "C++23"

    targetdir ("bin/" .. outputdir .. "/%{prj.name}")
    objdir("bin-int/" .. outputdir .. "/%{prj.name}")

    files {
        "Server/**.h",
        "Server/**.cpp"
    }

    includedirs {
        "Server"
    }

    filter "system:windows"
        systemversion "latest"
        links { "Ws2_32" }  -- Winsock library
