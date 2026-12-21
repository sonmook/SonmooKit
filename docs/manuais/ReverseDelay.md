# ReverseDelay 0.2.1

[Catálogo](../../README.md)

![ReverseDelay](../imagens/ReverseDelay.png)

## Criar ecos antes da voz

1. Deixe **Live Delay** desligado. Clique em **Capture**, toque a primeira palavra e clique em **Stop Capture**. O plugin espera o primeiro sinal e captura até oito segundos. **Play Capture** toca o original.
2. **Slice** escolhe quanto do início repetir. Comece com 220 ms. Deixe **Reverse slice** desligado para ouvir a primeira sílaba na ordem original. Ligue para tocar esse trecho de trás para frente.
3. **Sync** define o intervalo entre ecos. Em **Free**, ajuste **Time**. Cada trecho cabe dentro de um intervalo. Escolha de uma a quatro repetições em **Repeats**. A última é a mais forte. **Feedback** define o nível das anteriores. Com 0% só a última soa. O limite de 12 segundos reduz a contagem quando necessário.
4. Ajuste as bordas em **Crossfade**, o brilho em **Tone** e o pico em **Output**. Com 120 BPM, 1/4 e quatro repetições, o arquivo tem dois segundos.
5. Clique em **Preview**. Arraste **Drag to DAW** para a Playlist e alinhe o fim do WAV à entrada da voz. **Save WAV** abre a pasta Música/SonmooKit. O WAV é estéreo de 24 bits. A captura é temporária. Salve o WAV antes de fechar o projeto.

## Live Delay

Projetos da versão 0.1.0 reabrem com este modo ligado. Desligue-o para acessar a captura. O efeito grava uma janela de áudio e toca o trecho de trás para frente durante a próxima janela. A primeira repetição chega após a primeira janela completa.

- **Sync** acompanha o BPM. Escolha 1/4 para inverter um tempo por vez. 1 bar representa quatro tempos. Em Free, use **Time** de 30 a 4.000 ms.
- **Crossfade** suaviza a entrada e a saída de cada trecho. Comece em 6% e aumente se ouvir cortes nas bordas.
- **Feedback** devolve até 85% do eco ao gravador. **Tone** filtra os agudos das repetições.
- **Mix** regula a mistura. Experimente 30% em voz ou 100% em um canal de envio.

A duração acompanha o andamento. O início das janelas segue o processamento do plugin e pode diferir da grade da Playlist. Referência de operação do [Kilohearts Reverser](https://kilohearts.com/products/reverser).
