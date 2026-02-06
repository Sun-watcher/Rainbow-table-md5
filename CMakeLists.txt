cmake_minimum_required(VERSION 3.10)
project(TP1)

set(CMAKE_CXX_STANDARD 17)

# Option pour activer/désactiver OpenMP
option(USE_OPENMP "Enable OpenMP parallelization" ON)

# Ajouter support OpenMP si activé
if(USE_OPENMP)
    find_package(OpenMP REQUIRED)
    add_compile_definitions(USE_OPENMP)
    message(STATUS "OpenMP support: ENABLED")
else()
    message(STATUS "OpenMP support: DISABLED")
endif()

# Ajouter cJSON comme sous-projet
add_subdirectory(libs/cJSON)

# Sources communs à tous les exécutables
set(PROJET_SOURCES
    src/md5.c
    src/rainbow_tables.c
)

# Headers
set(PROJET_HEADERS
    include/md5.h
    include/rainbow_tables.h
)

# Liste des mains
set(PROJET_MAIN
    src/main.c
)

# Création d’un exécutable par main
foreach(MAIN_FILE ${PROJET_MAIN})
    get_filename_component(EXE_NAME ${MAIN_FILE} NAME_WE)

    add_executable(${EXE_NAME}
        ${PROJET_SOURCES}
        ${MAIN_FILE}
        ${PROJET_HEADERS}
    )

    target_include_directories(${EXE_NAME} PRIVATE include/ libs/cJSON)
    
    if(USE_OPENMP)
        target_link_libraries(${EXE_NAME} PRIVATE m gmp gmpxx ntl cjson OpenMP::OpenMP_C)
    else()
        target_link_libraries(${EXE_NAME} PRIVATE m gmp gmpxx ntl cjson)
    endif()
endforeach()
