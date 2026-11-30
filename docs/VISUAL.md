# DIREÇÃO VISUAL

Base: mockup industrial (rack metálico, acento lima) com os elementos de performance do mockup laranja (pads, knobs grandes, master/VU). O objetivo é parecer um instrumento, não uma app social ou um editor genérico.

## Tokens

| Token | Valor | Uso |
|---|---|---|
| Ink | `#0A0B0A` | fundo |
| InkSoft | `#111311` | superfícies |
| PanelTop | `#232623` | topo do painel metálico |
| PanelBottom | `#141614` | base do painel |
| MetalLine | `#3A3F39` | divisórias e contornos |
| Lime | `#B6FF3B` | primária, LED ativo, seleção |
| Amber | `#F0A23A` | subgrave, ceiling, avisos médios |
| Cyan | `#4FD6C8` | textura, análise |
| Violet | `#A78BFA` | granular |
| Red | `#FF4436` | feedback, panic, clipping |
| TextPrimary | `#E7EBE2` | valores |
| TextDim | `#8B9288` | labels |
| TextFaint | `#5F665C` | metadados |

Tipografia: labels em sans bold, 8–11 sp, maiúsculas, tracking 1–1,6 sp; valores em monospace.

## Componentes

- **ModulePanel**: gradiente metálico, contorno negro, parafusos nos cantos, título + modelo, LED de estado.
- **Knob**: arco de 270°, corpo circular, ponteiro, valor acima e label abaixo; arrasto vertical, 62 dp.
- **LevelMeter**: segmentos de 1,5 dp, lima → âmbar → vermelho, marcador de pico.
- **TransportButton**: 44 dp, contorno, glifo desenhado (sem ícones de sistema).
- **ModeChip**: número + nome + tag de fase; desativado até existir.
- **NavRail**: 74 dp, código de duas letras + label + fase.

## Layout

- Landscape obrigatório nesta fase (`sensorLandscape`).
- Barra superior 58 dp: título, transporte, preset, BPM, medidores, info.
- Rail 74 dp; rack com scroll horizontal; painéis de 206–242 dp.
- Barra de modos 40 dp; estado 26 dp.
- Alvos de toque ≥ 44 dp; knobs ≥ 62 dp.
- Sem cantos muito arredondados: raio 3–4 dp, estética de hardware.

## Regras

1. Nada de botões decorativos. O que não funciona aparece desativado com a fase.
2. O vermelho é reservado a perigo (feedback, panic, clipping).
3. A cor de lane identifica a função (subgrave âmbar, textura ciano, granular violeta).
4. Contraste alto para uso em palco e luz fraca.
5. A interface deve continuar legível em 360 dp de altura útil.
