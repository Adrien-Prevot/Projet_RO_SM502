
cmake_minimum_required(VERSION 3.20)
project(transport_rech_ope2 C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(MODULES
        modules/lecture_donnees.c
        modules/affichage.c
        modules/methodes_initiales.c
        modules/graphe_parcours.c
        modules/marche_pied.c
        modules/resolution.c
)

add_executable(programme_principal
        programme_principal.c
        ${MODULES}
)

add_executable(generer_traces
        generer_traces.c
        ${MODULES}
)

add_executable(etude_complexite
        etude_complexite.c

)

if(CMAKE_C_COMPILER_ID STREQUAL "GNU")
    target_compile_options(programme_principal PRIVATE -O2 -Wall -Wextra)
    target_compile_options(generer_traces PRIVATE -O2 -Wall -Wextra)

    target_compile_options(etude_complexite PRIVATE
            -O3
            -march=native
            -Wall
            -Wextra
            -fopenmp
    )

    target_link_options(etude_complexite PRIVATE -fopenmp)
endif()
