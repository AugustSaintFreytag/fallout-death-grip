cmake_minimum_required(VERSION 3.25)
project(SaintsDeathGrip LANGUAGES CXX)

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
	message(FATAL_ERROR "FalloutNV is 32-bit: configure with -A Win32")
endif()

set(SDG_DEPLOY_DIR "F:/Games/Tale of Two Wastelands/mods/Saint's Death Grip"
	CACHE PATH "MO2 mod folder to deploy into (empty = no deploy)")

add_library(SaintsDeathGrip SHARED
	source/main.cpp

	source/config/settings.cpp

	source/debug/drop_probe.cpp
	source/debug/shot_probe.cpp

	source/engine/actors.cpp
	source/engine/forms.cpp
	source/engine/game_time.cpp
	source/engine/havok.cpp
	source/engine/muzzle_flash.cpp
	source/engine/scene.cpp
	source/engine/weapons.cpp

	source/fixes/weapon_node.cpp

	source/grip/barrel_aim.cpp
	source/grip/discharge.cpp
	source/grip/discharge_roll.cpp
	source/grip/grips.cpp
	source/grip/loot_condition.cpp
	source/grip/muzzle_flashes.cpp
	source/grip/separation.cpp

	source/hooks/drop_hooks.cpp
	source/hooks/fire_hooks.cpp

	source/utils/log.cpp
	source/utils/memory.cpp
	source/utils/random.cpp
	source/utils/threads.cpp
)

target_include_directories(SaintsDeathGrip PRIVATE include source)
target_compile_features(SaintsDeathGrip PRIVATE cxx_std_20)
target_compile_definitions(SaintsDeathGrip PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS)
target_compile_options(SaintsDeathGrip PRIVATE /W4 /permissive- /utf-8 /Zi)
target_link_options(SaintsDeathGrip PRIVATE /DEBUG /INCREMENTAL:NO /OPT:REF /OPT:ICF)

# Static CRT, so users do not need the VC++ redistributable.
set_property(TARGET SaintsDeathGrip PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

if(SDG_DEPLOY_DIR)
	add_custom_command(TARGET SaintsDeathGrip POST_BUILD
		COMMAND ${CMAKE_COMMAND} -E make_directory "${SDG_DEPLOY_DIR}/nvse/plugins"
		COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_FILE:SaintsDeathGrip>" "${SDG_DEPLOY_DIR}/nvse/plugins/"
		COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_PDB_FILE:SaintsDeathGrip>" "${SDG_DEPLOY_DIR}/nvse/plugins/"
		COMMAND ${CMAKE_COMMAND} "-DSRC=${CMAKE_CURRENT_SOURCE_DIR}/data/SaintsDeathGrip.ini" "-DDST=${SDG_DEPLOY_DIR}/nvse/plugins/SaintsDeathGrip.ini" -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/deploy_ini.cmake"
		COMMENT "Deploying to ${SDG_DEPLOY_DIR}")
endif()
