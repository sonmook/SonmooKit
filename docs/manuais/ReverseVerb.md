# ReverseVerb 0.2.1

[Catálogo](../../README.md)

## Captura e arquivo WAV

Novas instâncias abrem em captura. Se o projeto veio da versão 0.2.0, desligue **Auto Pre-Reverb**. A captura espera o primeiro sinal e grava até oito segundos de áudio. O plugin gera a reverberação após o fim do trecho e inverte somente a cauda. Quando aparecer **Tail ready**, ouça em **Preview**.

![ReverseVerb](../imagens/ReverseVerb.png)

1. Insira o plugin na pista da voz e clique em **Capture**. Reproduza a primeira sílaba ou o ataque do instrumento. Clique em **Stop Capture**. O limite é de oito segundos.
2. Use **Play Capture** para conferir o trecho original. O plugin descarta o silêncio inicial na geração do efeito. A entrada passa normalmente durante a captura.
3. Em **Length**, escolha um, dois ou quatro tempos (1/4, 1/2 ou 1 compasso em 4/4). **Size** regula a sala, **Tone** abre os agudos e **Width** controla a largura estéreo. **Output** define o pico do arquivo em dBFS.
4. **Tremolo** oferece 1/8, 1/16 e 1/32. Com a pulsação ligada, a duração fica em dois tempos e **Depth** controla a intensidade.
5. Clique em **Preview** para ouvir a cauda invertida. Arraste **Drag to DAW** para a Playlist e alinhe o fim do clipe à entrada da voz. **Save WAV** abre a pasta do arquivo.

Os arquivos WAV estéreo de 24 bits ficam em Música/SonmooKit. A captura é temporária. Guarde o WAV antes de remover o plugin ou fechar o projeto. O projeto salva os parâmetros.

Fluxo de referência do [BackVerb](https://yoshiproducer.co.uk/pages/backverb).

## Cauda antes da voz no Mixer

O modo **Auto Pre-Reverb** é opcional. Use em uma pista de voz já gravada, com **Plugin delay compensation → Automatic** no menu do Mixer. Comece a reprodução dois segundos antes da voz. A compensação alinha a voz às outras pistas e deixa o efeito crescer antes da entrada. A pré-leitura de dois segundos também aumenta a latência de monitoração.

Comece com **Length 1/2 bar**, **Tremolo Off** e **Wet level 38%**. A duração automática tem limite de dois segundos. **Output** ajusta o ganho do efeito nesse modo. O som original mantém seu nível.
