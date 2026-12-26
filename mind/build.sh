set -e
C="-DCMAKE_BUILD_TYPE=Release -DBUILD_SHARED_LIBS=OFF -DGGML_NATIVE=OFF -DGGML_OPENMP=OFF -DLLAMA_CURL=OFF -DLLAMA_OPENSSL=OFF -DLLAMA_BUILD_TESTS=OFF -DLLAMA_BUILD_EXAMPLES=OFF -DLLAMA_BUILD_TOOLS=OFF -DLLAMA_BUILD_SERVER=OFF -DLLAMA_BUILD_COMMON=OFF -DLLAMA_BUILD_APP=OFF"
cmake -S /home/claude/llama/src/llama_cpp_python-0.3.38/vendor/llama.cpp -B fast $C -DGGML_SSE42=ON -DGGML_AVX=ON -DGGML_AVX2=ON -DGGML_FMA=ON -DGGML_F16C=ON -DGGML_BMI2=ON >/dev/null
cmake --build fast -j2 --target llama 
cmake -S /home/claude/llama/src/llama_cpp_python-0.3.38/vendor/llama.cpp -B slow $C -DGGML_SSE42=ON -DGGML_AVX=OFF -DGGML_AVX2=OFF -DGGML_FMA=OFF -DGGML_F16C=OFF -DGGML_BMI2=OFF >/dev/null
cmake --build slow -j2 --target llama
V=src/llama_cpp_python-0.3.38/vendor/llama.cpp
for w in fast slow; do cmake --build $w -j2 --target llama 2>&1 | tail -1; g++ -O2 -std=c++17 -static -s -I$V/include -I$V/ggml/include -o mind-$w mind.cpp $w/src/libllama.a $w/ggml/src/libggml.a $w/ggml/src/libggml-cpu.a $w/ggml/src/libggml-base.a -lpthread -lm; done
