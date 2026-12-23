#!/bin/bash
# Compila o Carnificina.exe no Linux com mingw-w64. Uso: windows/compila.sh CAMINHO/SDL3.dll   (rode `make` antes: usa os shaders já compilados)
set -e; cd "$(dirname "$0")/.."; DLL=$1; O=build/win; T=x86_64-w64-mingw32; mkdir -p $O/inc; [ -f "$DLL" ] || { echo "falta o SDL3.dll"; exit 1; }
for d in SDL3 vulkan vk_video; do ln -sfn /usr/include/$d $O/inc/$d; done
{ echo "LIBRARY SDL3.dll"; echo EXPORTS; $T-objdump -p "$DLL" | grep -oE "\bSDL_[A-Za-z0-9_]+$" | sort -u; } > $O/sdl3.def; $T-dlltool -d $O/sdl3.def -l $O/libSDL3.a
{ echo "LIBRARY vulkan-1.dll"; echo EXPORTS; grep -ohE "\bvk[A-Z][A-Za-z0-9]+" src/vk.cpp | sort -u | while read f; do grep -qE "VKAPI_CALL $f\(" /usr/include/vulkan/vulkan_core.h && echo $f; done; } > $O/vulkan.def; $T-dlltool -d $O/vulkan.def -l $O/libvulkan-1.a
# x86-64-v3 = qualquer processador com AVX2 (2013 em diante); a opção do montador evita uma falha conhecida do mingw com AVX e pilha desalinhada
F="-O3 -march=x86-64-v3 -ffast-math -std=c++20 -Wa,-muse-unaligned-vector-move -D__USE_MINGW_ANSI_STDIO=1 -DNOMINMAX -w -I$O/inc -Ibuild -Ibuild/spv"
printf '%s\n' src/*.cpp | xargs -P 8 -I{} sh -c "$T-g++ $F -c {} -o $O/\$(basename {} .cpp).o"
$T-windres windows/carnificina.rc $O/res.o
$T-g++ -O3 -static -mwindows -Wl,--stack,16777216 -s $O/*.o -o $O/Carnificina.exe -L$O -lSDL3 -lvulkan-1; ls -la $O/Carnificina.exe
