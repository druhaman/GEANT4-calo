#----------------------------------------------------------------------------
# Сборка проекта "SamplingCalo" (модель сэмплинг-калориметра) на Geant4.
#----------------------------------------------------------------------------
cmake_minimum_required(VERSION 3.16...3.31)
project(SamplingCalo)

# std::filesystem используется независимо от стандарта сборки Geant4.
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Ищем установленный Geant4. Если доступна визуализация/GUI — подключаем её.
option(WITH_GEANT4_UIVIS "Build with Geant4 UI and Vis drivers" ON)
if(WITH_GEANT4_UIVIS)
  find_package(Geant4 REQUIRED ui_all vis_all)
else()
  find_package(Geant4 REQUIRED)
endif()

include(${Geant4_USE_FILE})
include_directories(${PROJECT_SOURCE_DIR}/include)

file(GLOB sources ${PROJECT_SOURCE_DIR}/src/*.cc)
file(GLOB headers ${PROJECT_SOURCE_DIR}/include/*.hh)

add_executable(calo calo.cc ${sources} ${headers})
target_link_libraries(calo ${Geant4_LIBRARIES})

# Пути к библиотекам выбранной на этом компьютере установки.
set(g4_runtime_dirs "")
foreach(g4lib IN LISTS Geant4_LIBRARIES)
  if(TARGET ${g4lib})
    get_target_property(g4type ${g4lib} TYPE)
    if(g4type STREQUAL "SHARED_LIBRARY")
      list(APPEND g4_runtime_dirs "$<TARGET_FILE_DIR:${g4lib}>")
    endif()
  endif()
endforeach()
list(REMOVE_DUPLICATES g4_runtime_dirs)
set_property(TARGET calo APPEND PROPERTY BUILD_RPATH "${g4_runtime_dirs}")
# LD_LIBRARY_PATH нужен также для транзитивных зависимостей Geant4 в Linux.
file(GENERATE OUTPUT "${PROJECT_BINARY_DIR}/runtime-env.sh"
  CONTENT "export LD_LIBRARY_PATH=\"$<JOIN:$<REMOVE_DUPLICATES:${g4_runtime_dirs}>,:>\${LD_LIBRARY_PATH:+:\$LD_LIBRARY_PATH}\"\n")

# Копируем макросы в каталог сборки, чтобы запускать программу прямо оттуда.
file(GLOB macros RELATIVE ${PROJECT_SOURCE_DIR} ${PROJECT_SOURCE_DIR}/macros/*.mac)
foreach(m ${macros})
  get_filename_component(name ${m} NAME)
  configure_file(${PROJECT_SOURCE_DIR}/${m} ${PROJECT_BINARY_DIR}/${name} COPYONLY)
endforeach()
