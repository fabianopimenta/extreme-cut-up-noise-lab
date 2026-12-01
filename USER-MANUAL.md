# USER MANUAL — FASE 2

Esta versão é o motor sonoro do instrumento. Só os controlos descritos aqui existem; o cut-up, o sampler, o sequenciador e o feedback aparecem desativados na barra lateral, com a fase em que chegam.

## Arrancar

1. Instale o APK.
2. Abra a aplicação em landscape.
3. **Baixe o volume do aparelho** antes de premir PLAY.
4. Ligue auscultadores se possível.

O rack desliza na horizontal. Cada painel é um módulo ligado ao grafo de áudio — não há controlos decorativos.

## Transporte

| Controlo | Ação |
|---|---|
| ▶ PLAY | Pede foco de áudio, abre o stream e sobe o fade em 150 ms |
| ■ STOP | Desce o fade em 150 ms até zero, fecha o stream e liberta o foco |
| PANIC | Corta o som de imediato (é emergência) e para o motor. O GAIN não é alterado |
| MUTE | Painel MASTER: silencia e volta com a rampa de 150 ms, sem estalo |

## Segundo plano

O áudio **continua a tocar** com o ecrã bloqueado ou noutra aplicação. Enquanto o motor está ativo aparece uma notificação persistente **MOTOR DE ÁUDIO ATIVO** com um botão **PARAR**; a partir daí o Android mantém o processo em primeiro plano e o aparelho não dorme.

Se a notificação não aparecer, autorize as notificações da app nas definições do sistema — o áudio toca na mesma, mas o sistema pode encerrar o processo mais cedo.

## NOISE PLETHORA

| Controlo | Intervalo | O que faz |
|---|---|---|
| WHITE / PINK / BROWN | 3 cores | inclinação espectral: branco plano, rosa −3 dB/oitava, castanho −6 dB/oitava |
| LEVEL | 0–100 % | nível da fonte |
| DENSITY | 0–100 % | 100 % = ruído contínuo; abaixo disso abre grãos de 2–18 ms, com probabilidade igual à densidade |
| PAN | L–C–R | posição estéreo, com botões rápidos L / L50 / C / R50 / R |

Densidade baixa transforma o sopro em gaguez rítmica. É o controlo que mais muda o carácter do módulo.

## EXTREME BASS

| Controlo | Intervalo | O que faz |
|---|---|---|
| FREQ | 30–150 Hz | fundamental |
| LEVEL | 0–100 % | nível da fonte |
| FM | 0–100 % | modulação de frequência a 1,5×, dá movimento metálico |
| HARM | 0–100 % | mistura do 2.º e 3.º harmónicos |
| PAN | L–C–R | posição estéreo |

Abaixo de ~45 Hz o altifalante do telemóvel não reproduz nada audível: o peso que se ouve vem dos harmónicos. Use auscultadores para ouvir o fundamental.

## DISTORTION

| Controlo | Intervalo | O que faz |
|---|---|---|
| CLEAN / SOFT / HARD / FOLD / ASYM / CRUSH | 6 modelos | `tanh`, corte duro, dobra por senoide, polarização assimétrica, redução de bits e de taxa |
| DRIVE | 0–100 % | ganho para dentro do modelo |
| MIX | 0–100 % | mistura seca/molhada |

O estágio compensa o ganho no fim: subir o DRIVE muda o timbre, não o volume percebido.

## FILTER

| Controlo | Intervalo | O que faz |
|---|---|---|
| LP / BP / HP / VOCAL / BYPASS | 5 modos | passa-baixo, passa-banda, passa-alto, banco de formantes, sem filtro |
| CUTOFF | 20 Hz–18 kHz (escala log) | frequência de corte; inativo em VOCAL |
| RESO | 0,50–24 | ressonância; inativo em VOCAL |
| VOWEL MORPH | A→E→I→O→U | só ativo em VOCAL: atravessa as cinco vogais |

O filtro é de variável de estado, por isso continua estável quando arrasta o CUTOFF depressa.

## ANALYZER

- Doze barras logarítmicas de 40 Hz a 16 kHz, lidas do sinal final.
- RMS e pico de cada canal em dBFS.
- Correlação estéreo: `+1` canais iguais, `−1` canais opostos, `0` descorrelacionados.
- Transientes por segundo: quantas subidas rápidas o detector encontrou no último segundo.

## MASTER

| Controlo | Intervalo | O que faz |
|---|---|---|
| GAIN | −60–0 dB | nível antes do limiter (começa em −12 dB) |
| CEILING | −12–0 dB | teto absoluto da saída (começa em −1 dBFS) |
| MUTE | ON/OFF | silêncio com rampa de 150 ms |

O limiter é brickwall: depois do ataque, a saída não passa do ceiling. Protege auscultadores e altifalantes, mas não torna seguro ouvir ruído alto durante muito tempo.

## SAFETY / REC

| Controlo | Ação |
|---|---|
| PANIC | corta o áudio de imediato e para o motor |
| ● GRAVAR WAV | inicia a gravação da saída master |
| 16 BIT / 24 BIT / FLOAT | profundidade do WAV (por omissão 24 bit) |

A gravação escreve em `Android/data/com.extremecutupnoise.lab/files/Music/`, com o nome `ECUNL-AAAAMMDD-HHMMSS.wav`. Não pede permissões: o ficheiro fica acessível por USB. O painel mostra a duração e as **amostras perdidas** — se o disco não acompanhar, o áudio nunca espera e o contador diz quanto ficou de fora.

Parar o motor termina a gravação e fecha o cabeçalho do WAV.

## Barra de sinal

`SIGNAL` mostra o caminho real: NOISE → BASS → PAN → DIST → FILTER → GAIN → LIMIT. Um LED apagado significa que aquele estágio está fora do caminho (nível a zero, mix a zero ou filtro em bypass).

## Barra de estado

`SR` taxa real, `BURST` frames por callback, `LAT` estimativa, `API` AAudio/OpenSL, `XRUN` underruns acumulados. O LED à direita indica motor ativo.

## Informação do motor

`INFO` (ou `?`) mostra taxa, burst, latência, backend, underruns e o âmbito exato desta fase.

## Limitações atuais

- Não há cut-up, sampler, granular, sequenciador, feedback nem presets.
- Não há MIDI.
- A gravação é sempre da saída master; não há gravação por fonte.
- Não há mixer com VCA por fonte: o balanço faz-se com LEVEL de cada módulo e o GAIN master.
- A latência indicada é uma estimativa (2 × burst / taxa), não uma medição acústica.
