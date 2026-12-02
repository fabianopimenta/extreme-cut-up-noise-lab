# Diretrizes de Física DSP: Autenticidade Analógica no Cut-Up Harsh Noise

Para evitar que o motor C++ soe limpo, digital ou semelhante a glitch/IDM comportado, a implementação das Fases 3, 4 e 5 deve obedecer a estas 4 regras físicas no loop de áudio:

## 1. Eliminação de Zero-Crossing e Crossfade nos Cortes
* Em motores convencionais, aplica-se fade-in/out de 5ms para evitar cliques. No Cut-Up Noise, o clique é o instrumento principal.
* **Regra:** Remover qualquer suavização (*smoothing* ou *envelope ramp*) nas transições de estado do Cut-Up Engine. Ao alternar entre som e silêncio (ou entre fontes), cortar a onda bruscamente no meio do ciclo (*hard discontinuity*), gerando o estalo elétrico seco típico da fita magnética cortada.

## 2. Distorção em Cascata + Assimétrica (Emulação de Pedais)
Distorções simples (`tanh(x * gain)`) soam como onda quadrada 8-bit. Implementar cadeia não-linear de 3 estágios em série:
1. **Pré-amplificação com DC Offset:** Injetar deslocamento contínuo (`+0.15f`) antes do clipping para esmagar mais um hemiciclo que o outro (*clipping assimétrico*), gerando harmônicos pares sujos e orgânicos.
2. **Filtro Passa-Banda Ressonante Intermediário:** Inserir filtro SVF Band-Pass com ressonância (`Q`) extrema (próxima à auto-oscilação) entre o 1º e o 2º estágio de distorção para criar os gritos metálicos típicos do Japanoise.
3. **Wavefolder + Hard Limiter:** Esmagar o sinal resultante em uma parede sonora com *crest factor* entre 1 e 3 dB.

## 3. Simulação de Fita Cassete e Instabilidade Mecânica
* **Wow & Flutter Extremo:** Modular a taxa de leitura (*playback rate* / frequência) com um LFO aleatório *Sample & Hold* para simular motor de gravador cassete engasgando.
* **Injeção de Sub-Grave Sujo:** Misturar a onda senoidal grave (`Extreme Bass`, 45 Hz – 80 Hz) **antes** da cadeia de distorção, fazendo com que os transientes do ruído empurrem o grave (efeito de cone de alto-falante rasgando).

## 4. Silence Gate Absoluto e Imprevisível
* Evitar padrões rítmicos regulares que o cérebro humanize como batida.
* **Regra:** Alternar rajadas ensurdecedoras (`0.0 dBFS`) com blocos de silêncio digital absoluto (`0.0f`) em durações estocásticas assimétricas (ex: rajadas de 12ms a 90ms vs. vácuos de 30ms a 450ms), zerando instantaneamente qualquer ressonância/feedback residual quando o gate fechar.
