# Pedal_DSP

Projeto modular em C para processamento de áudio de guitarra usando arquivos WAV PCM 16 bits mono.

## Estrutura do projeto

- `data/`: armazenamento de áudio e resultados.
  - `data/input/`: arquivos WAV de entrada usados para processar.
  - `data/output/`: arquivos WAV gerados após aplicar os efeitos.
- `include/`: headers públicos do projeto.
  - `include/bitcrusher.h`, `delay.h`, `distortion.h`, `fuzz.h`, `overdrive.h`, `realtime.h`, `wav.h`
  - `include/dsp.h`: enumeração e interface de efeitos.
- `src/`: código-fonte principal do processamento de áudio.
  - `src/bitcrusher.c`, `delay.c`, `distortion.c`, `fuzz.c`, `overdrive.c`, `realtime.c`, `wav.c`
  - `src/dsp.c`: seleção e aplicação de efeitos.
  - `src/main.c`: entrada do aplicativo principal.
- `tests/`: testes do projeto.
  - `tests/test_bitcrusher.c`, `tests/test_delay.c`, `tests/test_distortion.c`
  - `tests/test_runner.c`: runner de testes.
- `bin/` e `build/`: saídas de compilação e artefatos.
- `pico/`: subprojeto com mock para Raspberry Pi Pico.
  - `pico/CMakeLists.txt`: configuração do build para o mock Pico.
  - `pico/main.c`: código de exemplo/integração para o mock Pico.
  - `pico/mock_sdk/`: headers do SDK falso usado para compilação de teste.
- `x64/`: diretório de build do Visual Studio para `Debug` e `Release`.

## Como compilar no Visual Studio

1. Abra `PedaleiraDSP.sln` no Visual Studio.
2. Selecione a configuração `Debug` ou `Release` e plataforma `x64`.
3. Compile a solução (`Build > Build Solution`).

## Como executar

`PedaleiraDSP.exe input.wav output.wav distortion`

Exemplos:
- `PedaleiraDSP.exe data/input/entrada.wav data/output/saida.wav distortion`
- `PedaleiraDSP.exe data/input/entrada.wav data/output/saida.wav fuzz`
- `PedaleiraDSP.exe data/input/entrada.wav data/output/saida.wav delay`

## Como adicionar novos efeitos

1. Crie um novo header em `include/`.
2. Crie a implementação em `src/`.
3. Adicione o efeito ao enum em `include/dsp.h`.
4. Atualize `src/dsp.c` para selecionar e aplicar o novo efeito.

## Explicação matemática resumida

- Distortion: clipping duro com limiar configurável.
- Overdrive: saturação suave usando `tanh(x * drive)`.
- Fuzz: saturação forte baseada em `1 - exp(-|x| * drive)`.
- Delay: buffer circular com mix dry/wet.
- Bitcrusher: quantização de bits com redução de resolução.
