# Trabalho Final de Computação Gráfica — Normal Mapping

Universidade do Estado de Santa Catarina (UDESC) — CCT
Disciplina: Computação Gráfica — Prof. André Tavares da Silva

## Descrição

Este projeto implementa o algoritmo de **Normal Mapping** (mapeamento de normais)
em C usando OpenGL moderno (core profile 3.3). A cena é uma **sala fechada**
(chão, teto e 4 paredes) totalmente revestida com textura de tijolo + normal
map, decorada com **caixotes** (cubos) espalhados pelo ambiente e iluminada
por **3 luzes pontuais coloridas** (vermelha, verde e azul) orbitando pela
sala. A iluminação usa o modelo **Blinn-Phong** (ambiente + difusa + especular
por luz, com atenuação por distância).

A **tela é dividida ao meio**: o lado **ESQUERDO** renderiza a cena inteira
**COM** normal mapping e o lado **DIREITO** renderiza exatamente a mesma cena,
na mesma câmera, no mesmo instante, **SEM** normal mapping — permitindo
comparar visualmente o efeito do algoritmo em tempo real, lado a lado.

Principais conceitos da disciplina demonstrados:
- Pipeline programável (vertex e fragment shaders em GLSL);
- Transformações geométricas (model, view, projection) implementadas manualmente
  em `src/mymath.h` (sem depender do GLM, já que o trabalho é em C puro);
- Câmera livre (free-fly) com controle via mouse e teclado, restrita ao
  interior da sala;
- Iluminação Blinn-Phong com múltiplas luzes pontuais coloridas e atenuação;
- Cálculo da base **TBN** (Tangent, Bitangent, Normal) por vértice, na CPU,
  usada no fragment shader para transformar a normal do mapa de volta ao
  espaço do mundo;
- Reaproveitamento de uma única geometria de quad para montar as 6 paredes
  da sala via diferentes matrizes de modelo (translação + rotação + escala);
- Repetição de textura (tiling) via UV multiplicado no vertex shader,
  parametrizado por parede;
- Carregamento de texturas (mapas difusos e normais) via `stb_image.h`;
- **Comparação simultânea em tela dividida** entre a cena com e sem normal
  mapping, renderizando duas vezes por frame com `glViewport`.

## Estrutura de pastas

```
normal_mapping_project/
├── CMakeLists.txt
├── README.md
├── src/
│   ├── main.c        -> programa principal
│   ├── shader.h       -> utilitário para compilar/linkar shaders GLSL
│   └── mymath.h       -> vec3/mat4 (substitui o GLM em C)
├── shaders/
│   ├── normal_mapping.vs / .fs   -> shaders do objeto com normal map
│   └── light.vs / .fs            -> shaders do cubo que representa a luz
├── textures/
│   ├── brickwall.jpg          -> mapa difuso (textura de cor)
│   └── brickwall_normal.jpg   -> mapa de normais
└── external/
    ├── stb_image.h    -> (incluso) carregamento de imagens
    └── glad/          -> (você precisa gerar, veja abaixo)
```

## Dependências

- **GLFW3** — criação de janela, contexto OpenGL e input.
- **GLAD** — carregador de funções OpenGL (precisa ser gerado para a sua
  plataforma, pois depende da versão do OpenGL/loader escolhidos).
- **stb_image.h** — já incluso em `external/`.

### 1. Instalar o GLFW

**Linux (Ubuntu/Debian):**
```bash
sudo apt-get update
sudo apt-get install libglfw3-dev libgl1-mesa-dev cmake build-essential
```

**Windows:** use [vcpkg](https://github.com/microsoft/vcpkg) (`vcpkg install glfw3`)
ou baixe os binários pré-compilados em https://www.glfw.org/download.html.

**macOS:**
```bash
brew install glfw cmake
```

### 2. Gerar o GLAD

Acesse **https://glad.dav1d.de/**, configure:
- Language: **C/C++**
- Specification: **OpenGL**
- API gl: **Version 3.3**
- Profile: **Core**
- Marque "Generate a loader"

Clique em **GENERATE** e baixe o `.zip`. Extraia o conteúdo de forma que fique:
```
external/glad/include/glad/glad.h
external/glad/include/KHR/khrplatform.h
external/glad/src/glad.c
```

### 3. Compilar com CMake

```bash
mkdir build && cd build
cmake ..
cmake --build . -j
```

O executável `normal_mapping` (ou `normal_mapping.exe` no Windows) será gerado
dentro de `build/`, junto com as pastas `shaders/` e `textures/` copiadas
automaticamente pelo CMake.

### 4. Executar

```bash
cd build
./normal_mapping
```

> **Importante:** execute o binário sempre a partir da pasta `build/` (ou de
> onde as pastas `shaders/` e `textures/` estejam ao lado do executável),
> pois os caminhos dos shaders/texturas no código são relativos.

## Controles

| Tecla / Ação           | Efeito                                             |
|-------------------------|-----------------------------------------------------|
| `W A S D`                | Move a câmera pela sala (frente/trás/esquerda/direita) |
| Mouse                    | Olha ao redor (free-look)                           |
| Scroll do mouse          | Zoom (ajusta o FOV)                                 |
| `ESPAÇO`                 | Liga/desliga a animação automática das 3 luzes      |
| `ESC`                    | Fecha a aplicação                                   |

> A comparação com/sem normal mapping é sempre visível simultaneamente:
> lado esquerdo da tela = COM, lado direito = SEM. Não é mais necessário
> apertar nenhuma tecla para alternar — os dois estados são renderizados
> ao mesmo tempo, lado a lado, com a mesma câmera.

## Como funciona o Normal Mapping (resumo técnico)

1. **Tangentes e bitangentes**: para cada triângulo do plano, calculamos os
   vetores tangente (T) e bitangente (B), que junto com a normal (N) formam
   uma base ortonormal local à superfície (matriz TBN) — ver `build_plane()`
   em `main.c`.
2. **Vertex shader**: a matriz TBN é usada para transformar a posição da luz,
   da câmera e do fragmento do espaço do mundo para o **espaço tangente**.
3. **Fragment shader**: a normal usada na iluminação não é mais a normal fixa
   da superfície, mas sim lida do `normalMap` (textura RGB), remapeada de
   `[0,1]` para `[-1,1]`. Isso permite simular reentrâncias e saliências
   (como as juntas de argamassa dos tijolos) sem aumentar a quantidade de
   geometria.
4. **Blinn-Phong**: com a normal "perturbada" pelo normal map, aplicamos o
   modelo de iluminação ambiente + difusa (Lambert) + especular (Blinn-Phong)
   normalmente, mas agora sensível aos pequenos detalhes da superfície.

## Créditos das texturas de exemplo

As texturas `brickwall.jpg` e `brickwall_normal.jpg` são as texturas de
exemplo clássicas do tutorial de Normal Mapping do site LearnOpenGL
(Joey de Vries), amplamente usadas para fins didáticos. Podem ser substituídas
por quaisquer outras texturas difusa + normal map (por exemplo, geradas em
sites como https://cpetry.github.io/NormalMap-Online/).

## Lista de tarefas por membro do grupo

Ver arquivo `LISTA_DE_TAREFAS.md` (modelo a ser preenchido conforme exigido
pelo enunciado do trabalho, com data/hora de início e fim de cada tarefa).
