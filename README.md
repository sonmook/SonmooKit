<img src="docs/imagens/SonmooKit-Logo.svg" width="280" alt="SonmooKit">

# SonmooKit para FL Studio

[![Baixar SonmooKit para Windows x64 — pacote ZIP com os plugins VST3](docs/imagens/Baixar-SonmooKit.svg)](https://github.com/sonmook/SonmooKit/releases/latest/download/SonmooKit-VST3-x64.zip)

[![Versão mais recente](https://img.shields.io/github/v/release/sonmook/SonmooKit?label=vers%C3%A3o&color=42e4d1)](https://github.com/sonmook/SonmooKit/releases/latest)
[![Tamanho do ZIP em MB](https://img.shields.io/badge/dynamic/xml?url=https%3A%2F%2Fimg.shields.io%2Fbadge%2Fdynamic%2Fjson%3Furl%3Dhttps%253A%252F%252Fapi.github.com%252Frepos%252Fsonmook%252FSonmooKit%252Freleases%252Flatest%26query%3D%2524.assets%255B0%255D.size%26label%3DZIP&query=translate%28string%28round%28number%28substring-after%28%2F*%2F%40aria-label%2C%20%27%3A%20%27%29%29%20div%20100000%29%20div%2010%29%2C%20%27.%27%2C%20%27%2C%27%29&label=ZIP&suffix=%20MB&color=42e4d1)](https://github.com/sonmook/SonmooKit/releases/latest)
[![Downloads acumulados de todas as releases](https://img.shields.io/github/downloads/sonmook/SonmooKit/total?label=downloads&color=42e4d1)](https://github.com/sonmook/SonmooKit/releases)
· [Ver novidades](https://github.com/sonmook/SonmooKit/releases/latest)

Coleção de **22 efeitos VST3 de 64 bits para Windows**. Os plugins rodam nos slots do Mixer do FL Studio, aceitam automação e salvam seus ajustes no projeto.

[Instalação](#instalação) · [Manuais ilustrados](#manuais-ilustrados) · [Série Dial](#série-dial) · [Compilação e testes](docs/compilacao.md) · [Histórico de versões](docs/historico.md)

## Instalação

1. Feche o FL Studio e extraia o pacote VST3 compilado. Se você baixou o código pelo botão **Code → Download ZIP**, siga o [guia de compilação para Windows](docs/compilacao.md) para gerar os plugins.
2. Copie as pastas completas dos efeitos para **SonmooKit** dentro de `C:\Program Files\Common Files\VST3`. Ao final, por exemplo, o equalizador fica em `C:\Program Files\Common Files\VST3\SonmooKit\PrismEQ.vst3`.
3. No FL Studio, abra **Options → Manage plugins**. Marque **Verify plugins** e **Rescan previously verified plugins** e clique em **Find installed plugins**.
4. Abra o **Mixer**, selecione uma pista e escolha o efeito em um slot livre.

**Atualização de uma instalação existente.** Substitua apenas a pasta do efeito que deseja atualizar. Guarde cópias antigas fora dos caminhos de busca do FL Studio para evitar duplicatas. Quem usa automação anterior à versão 0.12.0 pode consultar as [mudanças nas faixas dos parâmetros](docs/revisao-0.12.0.md).

## ReverseDelay e ReverseVerb · 0.2.1

| [ReverseDelay · Manual completo](docs/manuais/ReverseDelay.md) | [ReverseVerb · Manual completo](docs/manuais/ReverseVerb.md) |
| --- | --- |
| [![Painel do ReverseDelay com quatro ecos crescentes](docs/imagens/ReverseDelay.png)](docs/manuais/ReverseDelay.md) | [![Painel do ReverseVerb com a cauda pronta para exportar](docs/imagens/ReverseVerb.png)](docs/manuais/ReverseVerb.md) |
| Repita o início da voz. Comece com **Slice** em 220 ms e **Repeats** em 4. Ative **Reverse slice** para inverter cada repetição. | Crie uma cauda que cresce até a entrada da voz. Comece com **Length** em 1/2 bar e **Tremolo** desligado. |

Para criar um clipe, desligue **Live Delay** ou **Auto Pre-Reverb**. Clique em **Capture**, toque a frase e clique em **Stop Capture**. Confira em **Preview** e arraste **Drag to DAW** para a Playlist. Alinhe o fim do WAV ao início da voz.

## PrismEQ

Equalizador de 24 bandas com equalização estática, dinâmica de banda e processamento espectral. **Versão 0.16.8**. [Manual ilustrado](docs/manuais/PrismEQ.md) · [Comparação com o Pro-Q 4](docs/prismeq-referencia.md)

[![PrismEQ 0.16.8 com o cartão da banda e o controle de Range no gráfico](docs/imagens/PrismEQ.png)](docs/manuais/PrismEQ.md)

Passe o mouse sobre uma banda e clique na frequência, no ganho ou no Q para digitar um valor. O cartão fica fixo durante a edição. Segure o fone para ouvir a região e use a seta para acessar as ações da banda. [Guia do cartão](docs/manuais/PrismEQ.md#cartão-da-banda)

Para ajustar a dinâmica, selecione uma Bell ou Shelf e escolha **Make Dynamic** ou **Make Spectral**. O controle **GAIN** define o ganho fixo. Arraste verticalmente o marcador de duas setas no gráfico para ajustar **RANGE**, a atuação máxima da banda. Com **GAIN** em 0 dB e **RANGE** em −4 dB, o efeito pode atenuar até 4 dB quando o detector atuar.

## Manuais ilustrados

Clique no nome ou na miniatura para abrir o manual do efeito. A última coluna identifica o plugin usado como referência funcional.

### Equalização

| Painel | Plugin e manual | Função | Referência funcional |
| --- | --- | --- | --- |
| <a href="docs/manuais/PrismEQ.md"><img src="docs/imagens/PrismEQ.png" width="112" alt="Painel do PrismEQ"></a> | [PrismEQ](docs/manuais/PrismEQ.md) | Equalização dinâmica e espectral | FabFilter Pro-Q 4 |
| <a href="docs/manuais/CurveTen.md"><img src="docs/imagens/CurveTen.png" width="112" alt="Painel do CurveTen"></a> | <a id="curveten"></a>[CurveTen](docs/manuais/CurveTen.md) | Equalizador de dez bandas | Q10 |
| <a href="docs/manuais/PulseEQ.md"><img src="docs/imagens/PulseEQ.png" width="112" alt="Painel do PulseEQ"></a> | <a id="pulseeq"></a>[PulseEQ](docs/manuais/PulseEQ.md) | Equalizador dinâmico | F6 |

### Dinâmica e nível

| Painel | Plugin e manual | Função | Referência funcional |
| --- | --- | --- | --- |
| <a href="docs/manuais/SoftCompressor.md"><img src="docs/imagens/SoftCompressor.png" width="112" alt="Painel do SoftCompressor"></a> | <a id="softcompressor"></a>[SoftCompressor](docs/manuais/SoftCompressor.md) | Compressão de dinâmica | Renaissance Compressor |
| <a href="docs/manuais/FETStrike.md"><img src="docs/imagens/FETStrike.png" width="112" alt="Painel do FETStrike"></a> | <a id="fetstrike"></a>[FETStrike](docs/manuais/FETStrike.md) | Compressor FET | CLA-76 |
| <a href="docs/manuais/OptoLevel2A.md"><img src="docs/imagens/OptoLevel2A.png" width="112" alt="Painel do OptoLevel 2A"></a> | <a id="optolevel-2a"></a>[OptoLevel 2A](docs/manuais/OptoLevel2A.md) | Compressor óptico | CLA-2A |
| <a href="docs/manuais/PeakCeiling.md"><img src="docs/imagens/PeakCeiling.png" width="112" alt="Painel do PeakCeiling"></a> | <a id="peakceiling"></a>[PeakCeiling](docs/manuais/PeakCeiling.md) | Limitador de picos | L1 |

### Voz, delay e estéreo

| Painel | Plugin e manual | Função | Referência funcional |
| --- | --- | --- | --- |
| <a href="docs/manuais/SonmooTune.md"><img src="docs/imagens/SonmooTune.png" width="112" alt="Painel do SonmooTune"></a> | <a id="sonmootune"></a>[SonmooTune](docs/manuais/SonmooTune.md) | Correção de afinação vocal | Waves Tune Real-Time |
| <a href="docs/manuais/SibilanceControl.md"><img src="docs/imagens/SibilanceControl.png" width="112" alt="Painel do SibilanceControl"></a> | <a id="sibilancecontrol"></a>[SibilanceControl](docs/manuais/SibilanceControl.md) | Controle de sibilância | Sibilance |
| <a href="docs/manuais/VoiceStack.md"><img src="docs/imagens/VoiceStack.png" width="112" alt="Painel do VoiceStack"></a> | <a id="voicestack"></a>[VoiceStack](docs/manuais/VoiceStack.md) | Dobra de voz | Doubler |
| <a href="docs/manuais/ReverseDelay.md"><img src="docs/imagens/ReverseDelay.png" width="112" alt="Painel do ReverseDelay"></a> | [ReverseDelay](docs/manuais/ReverseDelay.md) | Ecos do início da captura e delay reverso ao vivo | Reverser |
| <a href="docs/manuais/ReverseVerb.md"><img src="docs/imagens/ReverseVerb.png" width="112" alt="Painel do ReverseVerb"></a> | [ReverseVerb](docs/manuais/ReverseVerb.md) | Cauda invertida com prévia e exportação WAV | BackVerb |
| <a href="docs/manuais/StereoEcho.md"><img src="docs/imagens/StereoEcho.png" width="112" alt="Painel do StereoEcho"></a> | <a id="stereoecho"></a>[StereoEcho](docs/manuais/StereoEcho.md) | Delay sincronizado | H-Delay |
| <a href="docs/manuais/StereoArc.md"><img src="docs/imagens/StereoArc.png" width="112" alt="Painel do StereoArc"></a> | <a id="stereoarc"></a>[StereoArc](docs/manuais/StereoArc.md) | Imagem estéreo | S1 Imager |

### Série Dial

Oito efeitos com um controle principal. Procure por **Dial** no gerenciador do FL Studio. **Dial Drive** é o antigo DriveTone e aparece uma vez no catálogo. [Guia da série e tabela dos nomes antigos](docs/serie-um-controle.md)

| Painel | Plugin e manual | Função | Referência funcional |
| --- | --- | --- | --- |
| <a href="docs/manuais/AirLift.md"><img src="docs/imagens/AirLift.png" width="112" alt="Painel do Dial Bright"></a> | [Dial Bright](docs/manuais/AirLift.md) | Brilho progressivo | OneKnob Brighter |
| <a href="docs/manuais/BassBody.md"><img src="docs/imagens/BassBody.png" width="112" alt="Painel do Dial Bass"></a> | [Dial Bass](docs/manuais/BassBody.md) | Reforço de graves | OneKnob Phatter |
| <a href="docs/manuais/DriveTone.md"><img src="docs/imagens/DriveTone.png" width="112" alt="Painel do Dial Drive"></a> | <a id="drivetone"></a>[Dial Drive](docs/manuais/DriveTone.md) | Saturação | OneKnob Driver |
| <a href="docs/manuais/SweepTone.md"><img src="docs/imagens/SweepTone.png" width="112" alt="Painel do Dial Filter"></a> | [Dial Filter](docs/manuais/SweepTone.md) | Filtro ressonante | OneKnob Filter |
| <a href="docs/manuais/LevelLift.md"><img src="docs/imagens/LevelLift.png" width="112" alt="Painel do Dial Lift"></a> | [Dial Lift](docs/manuais/LevelLift.md) | Elevação de nível | OneKnob Louder |
| <a href="docs/manuais/DrumPress.md"><img src="docs/imagens/DrumPress.png" width="112" alt="Painel do Dial Press"></a> | [Dial Press](docs/manuais/DrumPress.md) | Compressão paralela | OneKnob Pressure |
| <a href="docs/manuais/BeatDip.md"><img src="docs/imagens/BeatDip.png" width="112" alt="Painel do Dial Pump"></a> | [Dial Pump](docs/manuais/BeatDip.md) | Pulsação sincronizada | OneKnob Pumper |
| <a href="docs/manuais/RoomBloom.md"><img src="docs/imagens/RoomBloom.png" width="112" alt="Painel do Dial Verb"></a> | [Dial Verb](docs/manuais/RoomBloom.md) | Ambiência e reverb | OneKnob Wetter |
