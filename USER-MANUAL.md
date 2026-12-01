# USER MANUAL — FASE 1

Esta versão é a fundação do instrumento. Só os controlos descritos aqui existem; os restantes aparecem desativados com a fase em que chegam.

## Arrancar

1. Instale o APK.
2. Abra a aplicação em landscape.
3. **Baixe o volume do aparelho** antes de premir PLAY.
4. Ligue auscultadores se possível.

## Transporte

| Controlo | Ação |
|---|---|
| ▶ PLAY | Pede foco de áudio, abre o stream e sobe o fade em 150 ms |
| ■ STOP | Desce o fade em 150 ms até zero, fecha o stream e liberta o foco |
| PANIC | Corta o som de imediato (por desenho, é emergência) e para o motor. O GAIN não é alterado |
| MUTE | Painel MASTER: silencia e volta com a rampa de 150 ms, sem estalo |

O ecrã permanece ligado enquanto a app está visível.

## Segundo plano

O áudio **continua a tocar** com o ecrã bloqueado ou noutra aplicação. Enquanto o motor está ativo aparece uma notificação persistente **MOTOR DE ÁUDIO ATIVO** com um botão **PARAR**; a partir daí o Android mantém o processo em primeiro plano e o aparelho não dorme.

Se a notificação não aparecer, autorize as notificações da app nas definições do sistema — o áudio toca na mesma, mas o sistema pode encerrar o processo mais cedo.

Ao premir STOP (na app ou na notificação) o serviço termina e a notificação desaparece.

## SOURCE (sinal de teste)

Fonte de verificação, não artística.

| Knob | Intervalo | O que faz |
|---|---|---|
| SUB HZ | 30–150 Hz | frequência do seno |
| SINE | 0–100 % | nível do seno |
| NOISE | 0–100 % | nível de ruído branco |

Arraste na vertical. O valor é aplicado por atómico, sem cortar o áudio.

## MASTER

| Controlo | Intervalo | O que faz |
|---|---|---|
| GAIN | −60–0 dB | nível antes do limiter (começa em −12 dB) |
| CEILING | −12–0 dB | teto absoluto da saída (começa em −1 dBFS) |
| MUTE | ON/OFF | silêncio imediato |

O limiter é brickwall: depois do ataque, a saída não passa do ceiling. Isto protege auscultadores e altifalantes, mas não torna seguro ouvir ruído alto durante muito tempo.

## ANALYZER

Mostra RMS e pico de cada canal em dBFS. O espectro, a forma de onda e o vetorscópio chegam na Fase 2.

## Barra de estado

`SR` taxa real, `BURST` frames por callback, `LAT` estimativa, `API` AAudio/OpenSL, `XRUN` underruns acumulados. O LED à direita indica motor ativo.

## Informação do motor

`INFO` (ou `?`) mostra taxa, burst, latência, backend, underruns e o âmbito exato desta fase.

## Limitações atuais

- Não há cut-up, sampler, granular, sequenciador, feedback nem presets.
- Não há gravação nem exportação.
- Não há MIDI.
- O sinal é mono replicado em estéreo.
- A latência indicada é uma estimativa (2 × burst / taxa), não uma medição acústica.
