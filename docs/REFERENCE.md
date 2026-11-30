# REFERÊNCIA — *Sickness* e o rig Eurorack

Este documento preserva os dados do PDF `Rig Eurorack para Harsh Noise Wall – projeto completo`, fornecido no início do projeto e transcrito aqui porque o original não estava disponível para arquivo no repositório. Serve de alvo mensurável para o preset `SICKNESS — DENSE WALL REFERENCE`, não de promessa de reprodução.

## Métricas documentadas

| Métrica | Valor |
|---|---|
| Duração | ~63 minutos |
| RMS | −3,3 dBFS |
| Amostras acima de 0,98 | 17,7 % |
| Envelope | −10,7 a −0,4 dB |
| Segundos acima de −6 dB | 85 % |
| Oscilação lenta | 0,05–0,08 Hz |
| Período de modulação | ~13–18 s |
| Banda predominante | 40–80 Hz |
| 640 Hz–2,5 kHz | ~−8/−9 dB |
| Inclinação espectral | ~−19 dB/década |
| Picos graves | 59–61 Hz e 75–76 Hz |
| Subgrave adicional | 35–36 Hz |
| Final | 95 % da energia abaixo de 150 Hz |
| Centroide final | ~71 Hz |
| Picos finais | 43 Hz e 65 Hz |
| Correlação L/R | 0,45 |
| Saltos > 6 dB | ~11 por minuto |

## Limitação documental

A análise foi feita sobre um **MP3 de 48 kbps**, com banda útil até ~8 kHz. Os valores descrevem esse ficheiro, não o espetro completo do master original. Não se afirma que o áudio foi analisado integralmente nem que o preset o replica.

## Como o preset será validado (Fase 5)

O analisador offline calculará, sobre o resultado do próprio app:

- RMS e distribuição do envelope.
- Espectro por bandas e inclinação.
- Centroide espectral.
- Correlação estéreo.
- Densidade de transientes (saltos > 6 dB/min).
- Percentagem de amostras acima de 0,98.

A comparação é uma ferramenta de calibração; o objetivo artístico é uma identidade própria, não uma cópia.

## Arquitetura original (resumo)

O PDF descreve análise de sinal, cadeia Eurorack, quatro configurações de patch, feedback, modulação lenta e composição de drones. Esses dados são referência documental; a arquitetura da app é o grafo descrito em `ARCHITECTURE.md`.

## Nota artística

As referências (Kazumoto Endo, K2, T.E.F., entre outros) informam técnicas de corte, colagem e dinâmica. Nenhuma gravação, preset ou identidade sonora de terceiros é copiada ou distribuída.
