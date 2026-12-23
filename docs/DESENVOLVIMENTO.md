# Notas de desenvolvimento

Onde fica cada coisa e como testar. Para compilar e jogar, veja o [README](../README.md).

Ver os modelos de perto: `./carnificina --headless --estudio 10 --folha "-10,1.67,3.8,0,0" --saida capturas` (10 e 11 mostram três pessoas cada; `--folha` aceita várias câmeras separadas por `;`).

`--demo` joga sozinho e mostra FPS médio, 1% piores e tempo de cada passe ao terminar.

Texturas: 4096x4096 com relevo de 16 bits (o jogo usa uns 3,9 GB de memória de vídeo). Se houver menos de 3,8 GB livres ao abrir, cai para 2048 sozinho e avisa no terminal. `--som ARQ.f32` grava o áudio junto com `--headless` (estéreo, float, 48 kHz).

- `animacoes/animacoes.blend`: os movimentos, para ver no Blender; `gera.py` exporta tudo para `src/clipes.inc`
- `rostos/0.sdf` a `5.sdf`: as seis cabeças; precisam ficar ao lado do executável. Partem de cabeças esculpidas do pacote gratuito Human Base Meshes do Blender (CC0), misturadas e ajustadas em `pessoas.py`. Para refazer: `exporta.py` (no Blender) tira as cabeças do pacote, `pessoas.py PASTA` cria `p0.tri` a `p5.tri` e `assa.cpp` transforma cada uma em `.sdf`
- Para mudar uma pessoa: ossos e idade em `GENTE` (`rostos/pessoas.py`), cabelo e barba em `PEOPLE` (`src/human.cpp`), olhos, boca, sobrancelha e cor do cabelo no fim de `shaders/body.glsl`, pele em `Game::spawn` (`src/game.cpp`)
- `sons/voz1` a `voz6`: gritos e falas, uma voz por pessoa; dá para trocar os `.wav` sem recompilar. Numere em sequência (`viu_1.wav`, `viu_2.wav`…): cada voz passa por todas antes de repetir
- `sons/efeitos`: tiro, recarga, passos, impactos, carne, queda e ambiente (`passo_1.wav`, `passo_2.wav`…). Dá para trocar ou acrescentar variações sem recompilar; se faltar um arquivo, o jogo usa um som sintetizado no lugar
- Dificuldade: dano do golpe e da pistola em `src/ai.cpp` (`hurt(8…` e `hurt(6…`), regeneração e meio segundo sem novo dano em `src/game.cpp` (`hitT`)
- Expressões: `shaders/face.glsl` (`faceMorph` = músculos, `dobra` = rugas ao contrair); teste com `--estudio 21 --cara raiva,dor,palpebra` (0 a 1)
- `src/corpo.cpp`: anatomia dos corpos caídos (limites de cada junta, massa, rigidez muscular), mãos soltas e colisão entre corpos
- `src/orgaos.cpp`: anatomia do tronco (órgãos, costelas, coluna) num volume 3D; `shaders/gore.glsl`: cores e texturas dos tecidos. `--foco 5` (ou 6) põe a câmera no ferimento; `--estudio 50` mostra as peças
- `src/ordena.h`: ordem dos triângulos e blocos do cenário (só desempenho, não muda a imagem). `--tempos ARQ.csv` grava o tempo de cada passe por quadro
- `shaders/gen.comp`: gerador das texturas
- `src/human.cpp`: as seis pessoas (tabela `PEOPLE`), anatomia, roupas e esqueleto; `growHair` cria os fios de cabelo, barba, sobrancelhas e cílios
- `src/assets.cpp`: arma, objetos e cenário
- `src/viewmodel.cpp`: bodycam (câmera no peito, solta da mira) e recarga da escopeta (tabela `KEYS`); as poses das mãos ficam em `src/assets.cpp`
- `src/motion.cpp`: movimento dos vivos: passos plantados no chão, peso, gestos, golpes e o jeito de cada pessoa (`style`)
- `src/agony.cpp`: reação à perda de braço ou perna e a agonia no chão
- `src/ai.cpp`: grupos, flancos, cobertura, medo e a escolha de quem ataca (`director`)
- `shaders/face.glsl`: expressões e as proporções próprias de cada pessoa (`bodyShape`)
- `src/game.cpp`: jogo, ragdoll e desmembramento
- `src/vk.cpp`: renderizador
- `shaders/char.frag`: feridas escavadas no corpo
- `shaders/gi.frag`, `rt.glsl`, `giblur.frag`: luz rebatida por ray tracing; `expo.frag`, `mblur.frag`, `tone.frag`: exposição, borrão de movimento e lente da bodycam
- `shaders/face.glsl`: expressões do rosto (raiva, dor, boca aberta, pálpebras); `--estudio 40` e `41` mostram as expressões de perto
