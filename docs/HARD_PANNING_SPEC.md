# Relatório Técnico: Compilação Hard Panning (Referência Estética & Masterização)

## 1. Contextualização e Conceito Estético
*Hard Panning: The Ultimate Contemporary Cut-Up Harsh Noise International Compilation* (Triangle Records / Somnolent Shelter, 2014) sintetiza a mutação do cut-up harsh noise. Em oposição ao Harsh Noise Wall (HNW) estático, a obra foca na hiperatividade dinâmica, micro-edição não-linear e espacialização estéreo radical (**hard panning 100% L / 100% R**), fragmentando a massa sonora em eventos rítmicos de alta densidade espectral e desorientação psicoacústica.

## 2. Arquitetura Sonora: Equipamentos e Cadeias de Sinal
* **Fontes de Geração (Input Stage):**
  * **No-Input Mixing Boards:** Mesas analógicas (Mackie, Boss, Behringer) com Aux Sends roteadas para canais de entrada, gerando auto-oscilação controlada por ganho e EQ.
  * **Transdutores e Eletroacústica:** Microfones piezo acoplados a sucata metálica (junk noise), molas e captadores eletromagnéticos.
  * **Mídia Magnética e Circuit Bending:** Gravadores cassete multipista (Tascam Portastudio) com fitas degradadas, samplers lo-fi (Boss SP-202/303) e circuitos em curto-circuito.
* **Processamento e Dinâmica (Gain & Gate Stage):**
  * **Gain Staging Extremo:** Cascateamento de pedais de distorção/fuzz (Boss MT-2, HM-2, DOD Death Metal, ProCo RAT) para saturação quadrada (*hard clipping*) e compressão extrema.
  * **Gating e Interrupção:** Noise gates ultrarrápidos (Boss NS-2) e killswitches manuais para cortes secos de voltagem e vácuos de silêncio absoluto.
  * **Modulação:** Ring modulators, pitch shifters com rastreamento instável e delays curtos no limite da realimentação.
* **Espacialização e Pós-Produção:**
  * **Dual-Mono Assimétrico:** Separação total entre canais L e R com fontes independentes, gerando conflito de fase e sensação de movimento brusco.
  * **Micro-edição:** Cortes cirúrgicos digitais, rearranjo de blocos de milissegundos e inversões rápidas de panorama.

## 3. Masterização, Comportamento de Fase e Dinâmica de Volume
* **Microdinâmica vs. Macrodinâmica:**
  * **Microdinâmica Achatada (Sustain Máximo):** Durante as rajadas, o *crest factor* aproxima-se de **1 a 3 dB** (aspecto de tijolo / brickwall) devido à saturação analógica prévia e clipping digital.
  * **Macrodinâmica Extrema (Contrastes Abruptos):** Alterna picos próximos a `0.0 dBFS` com quedas instantâneas para silêncio digital absoluto (`-∞ dBFS` / `0.0f`).
* **Correlação de Fase e Imagem Estéreo:**
  * Sinais L e R totalmente descorrelacionados: o medidor de correlação de fase deve oscilar constantemente entre **0 e -1** (fora de fase).
  * **Proibido** o uso de stereo wideners artificiais ou M/S EQ que colapsem a separação dual-mono.
* **Gerenciamento Espectral e Brickwall Limiting:**
  * Acúmulo de harmônicos ímpares cria ressonâncias severas entre **2 kHz e 8 kHz** e energia subsônica abaixo de **30 Hz**.
  * Aplicar filtro High-Pass (HPF) íngreme em ~30 Hz no estágio final para limpar DC offset e subgraves inaudíveis, seguido de limitadores brickwall dual-mono independentes (nunca linked) para conter *intersample peaks* sem suavizar o ataque dos cortes.

## 4. Análise Técnica do Elenco (Presets de Assinatura)
* **01. Sickness (EUA):** Manipulação cirúrgica de feedback analógico, microfones de contato e edições digitais abruptas com transientes cortantes. Alterna rajadas de ruído branco saturado com cortes secos de silêncio absoluto.
* **02. T.E.F. (EUA):** Colagens dinâmicas baseadas em samples triturados, saturação de fita e oscilação extrema de ganho. Tensão entre respiros de baixa amplitude e explosões súbitas de médios-agudos.
* **07. Xome (EUA):** Síntese caótica derivada de circuit bending, pedais em realimentação e fontes eletroacústicas sujas. Timbres metálicos rasgados com modulação errática de frequência e fase.
* **08. Boar (EUA):** Massa sonora densa e abrasiva focada em saturação de pedais analógicos e compressão pesada. Pressão contínua nos médios-graves recortada por rupturas rítmicas brutais.
* **11. Developer (EUA):** Estática estéreo de alta precisão com canais L/R independentes, field recordings degradados e cut-ups frenéticos. Deslocamentos bruscos de panorama e texturas granuladas em alta frequência.
* **13. Kazumoto Endo (Japão):** Processamento DSP agressivo sobre fontes digitais quebradas, samplers e pedais, gerando cortes milimétricos e glitches. Velocidade extrema de montagem e clareza nos transientes.
* **14. Kazuma Kubota (Japão):** Ruído eletroacústico estruturado que funde sintetizadores modulares, objetos amplificados e micro-edição digital. Estática de alta voltagem com silêncios tensos e espacialização cirúrgica.
* **15. Hanzo Hasashi (Japão):** Cut-up harsh noise de agudos incisivos e raspagem metálica, camadas dinâmicas e alternâncias rápidas entre saturação e vácuo.
* **16. Tourette (Japão):** Híbrido de ambient sombrio e cut-up noise com mudanças bruscas de impedância e textura. Contrasta drones subterrâneos com descargas repentinas de distorção hiper-comprimida.
* **17. Facialmess (Reino Unido):** Paredes de ruído extremo movidas a pedais encadeados, feedback vocal e fitas saturadas. Sonoridade crua, orgânica e sem polimento digital, com forte saturação harmônica.
* **18. Magic City (Reino Unido):** Manipulação eletroacústica e junk noise com foco em atrito físico, microfonia controlada e cortes secos.
