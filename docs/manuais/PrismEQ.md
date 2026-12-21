# PrismEQ 0.16.8

[Catálogo SonmooKit](../../README.md) · [Pesquisa e comparação com o Pro-Q 4](../prismeq-referencia.md)

Equalizador VST3 x64 para o Mixer do FL Studio. Ele abre com a curva plana e 24 posições de banda disponíveis. Use **Live** para monitorar uma voz durante a gravação. Use **Spectral ready** quando precisar atenuar uma ressonância sem baixar toda a região. Para ouvir o ponto de partida, deixe **Character** em **Clean** e **Mix** em 100%.

![Interface do PrismEQ com a leitura de uma banda sob o ponteiro](../imagens/PrismEQ.png)

## Cartão da banda

Passe o mouse sobre o ponto. Clique na frequência, no ganho ou no Q para digitar um valor. O cartão e o campo ficam juntos durante a digitação, mesmo quando a automação move a banda. **Enter** aplica o valor e **Esc** cancela. Nos filtros de corte, o campo central edita a inclinação. Clique no nome do filtro para abrir a faixa de oito formatos e escolher pelo desenho.

O botão de energia suspende a banda e mantém seu ponto disponível para reativação. Segure o fone para escutar a região e solte para voltar à mixagem. O **×** exclui a banda.

A seta abre o menu de ações, também disponível pelo clique direito no ponto. **Invert Gain** inverte o ganho de Bell e Shelf. **Shape**, **Slope** e **Stereo Placement** ajustam o filtro, a inclinação dos cortes e os canais. **Copy** e **Cut** guardam os ajustes enquanto este editor estiver aberto. **Paste** cria uma banda em uma posição livre e também está disponível com clique direito no espaço vazio. **Split** transforma uma banda estéreo em duas bandas independentes, uma à esquerda e outra à direita.

## Editar a curva

| Ação | Resultado |
| --- | --- |
| Dois cliques em um espaço livre | Cria Low Cut na borda esquerda, High Cut na direita e Bell no restante do gráfico. |
| Arrastar um ponto | Na horizontal, muda a frequência. Na vertical, muda o ganho dos filtros que têm ganho. |
| Rolar sobre o ponto | Nos cortes, muda a inclinação. Em uma Bell, ajusta Q. |
| Alt + dois cliques em um espaço livre | Procura o maior pico próximo no espectro visível e posiciona uma banda nele. |
| Shift + arrastar da esquerda para a direita | Esboça uma curva. Ao soltar, o PrismEQ cria uma banda Bell no extremo de cada trecho acima ou abaixo da linha central. |
| Clique direito no ponto | Abre o menu com **Make Dynamic**, **Make Spectral**, **Clear Dynamics** e **Delete**. |
| Alt + Shift + clique no gráfico | Cria diretamente uma banda espectral, se houver uma posição livre. |
| Escolher uma banda em **Bands** | Exibe os parâmetros daquela banda. **Band active** permite ligá-la ou desligá-la mantendo seus ajustes. |

Os campos numéricos permitem ajustes precisos. O gráfico cobre 16 Hz a 21 kHz e ±18 dB. As oito formas disponíveis são Bell, Low Shelf, High Shelf, High Cut, Low Cut, Notch, Band Pass e All Pass. Os controles de ganho atuam em Bell e nos dois shelves. All Pass altera a fase. Os cortes globais **HP** e **LP** oferecem 6, 12, 18 ou 24 dB/oitava.

## Low Cut e High Cut

Dê dois cliques na borda esquerda do gráfico para cortar graves ou na direita para cortar agudos. Arraste na horizontal para escolher a frequência e na vertical para ajustar Q. Com 12 dB/oitava, Q em 1 produz cerca de −3 dB na frequência escolhida. Aumente Q para destacar a região do corte.

Use a roda sobre o ponto para percorrer 0, 6, 12, 18, 24, 36, 48, 72 e 96 dB/oitava e Brickwall. Segure Shift ao rolar para escolher valores intermediários. O botão **Slopes** abre a lista. Em 0 dB/oitava a banda deixa o sinal passar. **Brickwall** produz a transição mais abrupta. Esses ajustes pertencem a cada banda. Os filtros globais ficam em **Tools**.

## Trabalhar no gráfico

Passe o mouse sobre um ponto ativo para consultar a banda, o tipo de filtro, a frequência e o Q. Em Bell e Shelves, o cartão mostra o ganho. Em Low Cut e High Cut, mostra a inclinação. Ao afastar o ponteiro, o cartão desaparece. A cor sob a curva identifica a contribuição da banda selecionada. Clique em um ponto para abrir o painel abaixo do gráfico. **FREQ**, **GAIN** e **Q** ajustam a banda selecionada. A linha dourada mostra a resposta estática combinada; as curvas coloridas identificam as bandas. O campo **FREQ** aceita valores como 2400, 2.4 kHz ou 2,4 kHz. **Details** expande os controles de dinâmica. Clique em um espaço livre para recolher o painel.

Em uma Bell ou Shelf, abra o menu com o botão direito. **Make Dynamic** ativa a dinâmica de banda e **Make Spectral** ativa a dinâmica por frequência, inclusive a partir de Live. Em uma banda com Range zerado, o ganho positivo inicia a dinâmica em +2 dB. Ganho zero ou negativo inicia em −2 dB. Um Range já definido é mantido ao converter a banda. Ganho, frequência e Q continuam ajustáveis. A área colorida entre as curvas indica o alcance da dinâmica.

**Gain e Range.** Arraste o centro de GAIN para ajustar o ganho fixo. Arraste o anel externo para cima ou para baixo para definir a atuação máxima. O controle RANGE ao lado de Q edita o mesmo valor e permite digitá-lo. No gráfico, arraste o marcador com duas setas na extremidade da faixa colorida. O movimento vertical ajusta Range em Dynamic e Spectral e pode atravessar 0 dB. O ponto redondo continua ajustando frequência e ganho. Alt + roda sobre o ponto também ajusta o Range de Bell e Shelves. A marca amarela no anel acompanha a atuação durante a reprodução. Exemplo para voz: Bell em 3 kHz, Gain 0 dB e Range −4 dB. Em Dynamic, a banda pode recuar até 4 dB. Em Spectral, os picos dentro dela podem recuar até esse limite. Para escolher quando o efeito entra, abra Details, desligue Auto threshold e ajuste Threshold enquanto a voz toca.
**Disable Dynamics** suspende o movimento preservando os ajustes. **Enable Dynamics** retoma a atuação. **Clear Spectral** volta à dinâmica convencional mantendo o Range. **Clear Dynamics** zera o Range e volta à equalização estática. **Details** abre os controles manuais. Desmarque **Auto threshold** para usar o limiar em dBFS. Nas bandas criadas pelo gráfico, o limiar automático acompanha o nível do sinal. Em modo espectral, aumente **Density** para restringir a ação a picos mais estreitos. **3 dB/oct tilt** dá maior peso relativo às frequências altas no detector.

O motor **Auto**, padrão em novas instâncias, usa zero amostras de latência com bandas estáticas ou dinâmicas convencionais e 1.024 amostras com uma banda espectral ativa. Limpar a última banda espectral devolve a latência a zero. **Spectral ready** mantém a compensação fixa durante a sessão.

## Escutar uma região e acompanhar a atuação

Passe o mouse sobre um ponto e siga até o cartão. Segure o **fone** para escutar a região da banda. Solte para retomar a escuta anterior. Em Low Cut, você ouve os graves cortados. Em High Cut, ouve os agudos cortados. Enquanto segura o fone, arraste horizontalmente para varrer a frequência. Nas bandas Bell e Shelf, o arraste vertical regula o volume de escuta e Ctrl + arraste vertical regula Q. Nos cortes, o arraste vertical ajusta Q. Clique no **×** do cartão para remover aquela banda. As demais conservam seus números e automações.

Para manter a escuta ligada, selecione um ponto ativo e clique em **Solo band**, na barra superior. O botão aceso indica escuta isolada da entrada principal. Arraste o ponto ou ajuste Frequency e Q para ouvir a região. Clique novamente para voltar à mixagem. Ao selecionar outra banda, o solo desliga. **Listen to key**, no painel abaixo do gráfico, continua disponível para conferir o sinal do detector, inclusive um sidechain externo.

**Bands** abre uma grade interna com as 24 posições. A linha dourada indica a equalização estática. Quando há uma banda dinâmica ativa, a linha verde-água **Live EQ** acompanha a resposta estática somada à atuação. Em **Make Spectral**, a linha inclui os ganhos individuais dos bins da FFT no canal de visualização. Quando não há atuação, as linhas coincidem.

## Dinâmica e sidechain

1. Comece com uma banda **Bell**, **Gain** em 0 e **Range** em −6 dB. O sinal permanece próximo da curva estática até atingir o **Threshold**.
2. Em **Split**, o nível da região selecionada controla a banda inteira. **Wide** usa um detector de banda larga. **Listen to key** permite ouvir o detector. **Attack** e **Release** definem a velocidade dessa reação. **Adaptive release** modifica a recuperação da dinâmica convencional.
3. Para uma ressonância que aparece só em algumas sílabas, escolha **Spectral ready** no rodapé e **Spectral** em **Detection**. Cada faixa estreita da FFT tem seu próprio detector. A frequência e o Q delimitam a área de atuação. O indicador **Movement**, em **Details**, mostra o maior movimento da banda; a curva estática e o espectro de saída ajudam a interpretar o resultado.
4. Um **Range** positivo permite reforço dinâmico. Em estéreo, escolha **Stereo**, **Mid**, **Side**, **Left** ou **Right** por banda. Em mono, o processamento usa o canal disponível.
5. Para abrir espaço no instrumental quando a voz entra, envie a voz ao insert do instrumental como sidechain, conecte a entrada auxiliar no wrapper do FL Studio e escolha **External** na banda. Use **Listen to key** para conferir o roteamento.

**Live** processa os filtros e a dinâmica convencional com zero amostras de latência reportada. Bandas configuradas como Spectral mantêm apenas sua curva estática nesse modo. **Spectral ready** introduz 1.024 amostras (21,3 ms a 48 kHz), inclusive com as bandas planas. A compensação é informada ao host. Escolha o motor antes de gravar ou iniciar uma passagem crítica.

## Comparar timbres

Abra **Tools** para acessar os cortes globais, o release adaptativo e a comparação de timbres. Reproduza a passagem de origem e clique em **Capture source**. Depois envie a referência à mesma instância e clique em **Capture reference**, mantendo a mesma seleção do analisador. Cada captura reúne 48 quadros com sinal. **Pre L+R** mede a entrada; as outras opções medem a saída. Feita a captura, volte a reproduzir a origem e clique em **Apply match**.

O PrismEQ compara sete regiões entre 80 Hz e 5,12 kHz, desconta a diferença média de volume e acrescenta bandas nas posições livres. A correção por região fica limitada a ±9 dB e regiões com pouca energia são ignoradas. Confira o resultado alternando **Band active**. As bandas ficam salvas no projeto; os perfis capturados duram enquanto o painel está aberto.

## Saída e projeto

**Clean** preserva o processamento linear dos filtros estáticos. **Soft** e **Dense** acrescentam saturação em intensidades diferentes. **Mix** mistura o sinal original alinhado no tempo ao processado. **Out** ajusta o nível final. O espectro e os medidores permitem acompanhar o efeito durante a reprodução. Os parâmetros das bandas, o motor e os controles de saída aceitam automação e são salvos pelo host.

Para instalar, copie a pasta completa **PrismEQ.vst3** para `C:\Program Files\Common Files\VST3\SonmooKit`. No FL Studio, abra **Options → Manage plugins → Find installed plugins** e procure **PrismEQ**.
