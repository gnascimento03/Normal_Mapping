cmake_minimum_required(VERSION 3.10)
project(NormalMappingCG C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

# -----------------------------------------------------------------------------
# Dependências:
#   - GLFW3   (criação de janela / contexto OpenGL / input)
#   - GLAD    (carregador de funções OpenGL - gerado em https://glad.dav1d.de)
#   - stb_image.h (já incluso em external/, single header)
#
# No Linux (Ubuntu/Debian), instale o GLFW com:
#   sudo apt-get install libglfw3-dev libgl1-mesa-dev
#
# O GLAD precisa ser gerado manualmente (ver README.md) pois é específico
# da versão do OpenGL escolhida. Coloque os arquivos gerados em:
#   external/glad/include/glad/glad.h
#   external/glad/include/KHR/khrplatform.h
#   external/glad/src/glad.c
# -----------------------------------------------------------------------------

find_package(OpenGL REQUIRED)
find_package(glfw3 REQUIRED)

include_directories(
    ${CMAKE_SOURCE_DIR}/external
    ${CMAKE_SOURCE_DIR}/external/glad/include
    ${CMAKE_SOURCE_DIR}/src
)

add_executable(normal_mapping
    src/main.c
    external/glad/src/glad.c
)

target_link_libraries(normal_mapping
    glfw
    OpenGL::GL
    ${CMAKE_DL_LIBS}
    m
)

# Copia shaders e texturas para a pasta de build, para os caminhos relativos funcionarem
file(COPY ${CMAKE_SOURCE_DIR}/shaders DESTINATION ${CMAKE_BINARY_DIR})
file(COPY ${CMAKE_SOURCE_DIR}/textures DESTINATION ${CMAKE_BINARY_DIR})
