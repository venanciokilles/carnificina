<div align="center">

# CARNIFICINA

**FPS realista em C++20 e Vulkan 1.3, sem engine pronta.**<br>
Uma escopeta de dois canos serrados, um subsolo abandonado e gente que reage como gente.

![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C?logo=cplusplus&logoColor=white)
![Vulkan 1.3](https://img.shields.io/badge/Vulkan-1.3-AC162C?logo=vulkan&logoColor=white)
![Linux e Windows](https://img.shields.io/badge/Linux%20%7C%20Windows-444)
![Conteúdo adulto](https://img.shields.io/badge/viol%C3%AAncia%20extrema-18%2B-8B0000)

<img src="docs/imagens/capa.jpg" alt="Visão da câmera corporal no subsolo, com a escopeta em punho" width="100%">

</div>

> [!WARNING]
> O jogo tem **violência extrema, sangue e desmembramento**, tudo fictício. Não é indicado para menores de 18 anos. As imagens mais fortes desta página ficam escondidas até você clicar.

## Trailer

<div align="center">

<a href="../../releases/download/trailer/Carnificina-Trailer.mp4"><img src="docs/imagens/trailer.webp" alt="Prévia do trailer: a escopeta, o mascarado e o título do jogo" width="100%"></a>

**[▶ Baixar o trailer](../../releases/download/trailer/Carnificina-Trailer.mp4)** (55 s, 1080p a 60 quadros, 84 MB, com som, **contém gore**)

</div>

## O jogo

<table>
<tr>
<td width="50%"><img src="docs/imagens/recarga.jpg" alt="Cartuchos usados saltando da escopeta aberta"></td>
<td width="50%"><img src="docs/imagens/inimigos.jpg" alt="Dois inimigos avançando ao lado da mesa"></td>
</tr>
<tr>
<td><b>Recarga feita à mão.</b> Abrir, ejetar, pegar dois cartuchos, alinhar, empurrar e fechar.</td>
<td><b>Inimigos em grupo.</b> Flanqueiam, procuram cobertura, sentem medo e gritam uns com os outros.</td>
</tr>
</table>

- **Seis pessoas**, cada uma com rosto, corpo, jeito de andar e voz próprios
- **Corpos com anatomia:** limites em cada junta, massa por parte do corpo e colisão entre corpos caídos
- **Feridas escavadas de verdade** no corpo, com pele, gordura, músculo, osso e órgãos
- **Reação à dor:** quem perde um membro segura o ferimento, cambaleia, cai ou se arrasta
- **Visual de câmera corporal**, com lente, exposição automática e borrão de movimento
- **Ray tracing** em reflexos, sombras e luz rebatida, com um modo sem ele

<div align="center"><img src="docs/imagens/rostos.jpg" alt="Os seis personagens lado a lado" width="100%"></div>

<details>
<summary><b>⚠️ Mostrar imagens com gore</b></summary>
<br>

![Tiro na cabeça, com pedaços no ar](docs/imagens/gore1.jpg)
![Corpo cortado ao meio, com a poça no chão](docs/imagens/gore2.jpg)
![Ferida aberta no peito, em cima da mesa](docs/imagens/gore3.jpg)
![Combate depois de três mortes](docs/imagens/gore4.jpg)

</details>

## Jogar

### Windows

1. Clique em **Code > Download ZIP** no topo desta página, ou [baixe direto por aqui](../../archive/refs/heads/main.zip)
2. Extraia tudo e abra o `Carnificina.exe`. Deixe-o junto das pastas `sons` e `rostos`

O programa não tem assinatura digital, então o Windows pode mostrar um aviso na primeira vez. A versão de Windows foi testada no Wine, ainda não num PC com Windows. Se algo falhar, abra uma *issue*.

### Linux

Instale g++, make, pkg-config, glslc (pacote `shaderc`), SDL3 e os cabeçalhos do Vulkan. No Arch:

```bash
sudo pacman -S --needed base-devel shaderc sdl3 vulkan-headers vulkan-icd-loader
```

Depois, na pasta do projeto:

```bash
make -j
```

```bash
./carnificina --tela-cheia
```

## Controles

| Tecla | Ação |
|---|---|
| <kbd>W</kbd> <kbd>A</kbd> <kbd>S</kbd> <kbd>D</kbd> | mover |
| <kbd>Shift</kbd> / <kbd>Espaço</kbd> | correr / pular |
| Mouse esquerdo / direito | um cano / os dois canos |
| <kbd>R</kbd> | recarregar |
| <kbd>F</kbd> / <kbd>T</kbd> | lanterna / câmera lenta |
| <kbd>F3</kbd> / <kbd>F4</kbd> | desempenho / nitidez extra |
| <kbd>F11</kbd> / <kbd>F12</kbd> | tela cheia / captura |
| <kbd>Esc</kbd>, depois <kbd>Q</kbd> | pausa, sair |

## Requisitos e desempenho

- Placa de vídeo com **Vulkan 1.3**, de preferência com 6 GB ou mais. O jogo usa cerca de 3,9 GB com texturas 4K e cai para 2K sozinho se faltar memória
- Processador com **AVX2** no Windows. No Linux, o jogo é compilado para o seu processador
- Medido numa **RX 7600 em 1080p com ray tracing:** cerca de 110 FPS em combate

**A placa travou ou o driver reiniciou no Windows?** Atualize o driver e tente o atalho `Abrir sem ray tracing.bat`. Quando a placa para de responder, o jogo tenta salvar um `erro-video.txt` na própria pasta, com a etapa em que ela parou. Mande esse arquivo numa [issue](../../issues).

Ficou lento? Use `--sem-rt` para desligar o ray tracing. `./carnificina --ajuda` lista todas as opções.

## Como funciona

| Parte | Onde |
|---|---|
| Renderizador Vulkan | `src/vk.cpp` |
| Jogo, física dos corpos e desmembramento | `src/game.cpp`, `src/corpo.cpp` |
| Pessoas, roupas e cabelo | `src/human.cpp` |
| Órgãos, costelas e coluna em volume 3D | `src/orgaos.cpp`, `shaders/gore.glsl` |
| Feridas por raymarching | `shaders/char.frag` |
| Inteligência dos inimigos | `src/ai.cpp` |
| Movimento e reação à dor | `src/motion.cpp`, `src/agony.cpp` |
| Animações feitas no Blender | `animacoes/` |
| Sons e vozes, trocáveis sem recompilar | `sons/` |

O cenário, a arma e as texturas são gerados por código quando o jogo abre. Os detalhes estão nas [notas de desenvolvimento](docs/DESENVOLVIMENTO.md).

## Créditos

- Código criado em conversa com o [Claude Code](https://claude.com/claude-code), como teste do que o modelo consegue fazer
- Cabeças baseadas no pacote [Human Base Meshes](https://www.blender.org/download/demo-files/) do Blender (CC0)
- Vozes, efeitos sonoros e a música do trailer gerados com o [ElevenLabs](https://elevenlabs.io). Os personagens são fictícios
- [SDL3](https://libsdl.org) (licença zlib), distribuída em `SDL3.dll`
