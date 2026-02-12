# Projeto-final-Embarcatech
# Mobilidade Inteligente: Monitoramento de Ônibus Elétrico

## 📋 Resumo

Este projeto apresenta o desenvolvimento de um sistema embarcado voltado para **Smart Cities**, focado no monitoramento em tempo real da lotação de passageiros e da autonomia de bateria em ônibus elétricos. Utilizando a placa **BitDogLab**, a solução integra sensores simulados e transmissão de dados via Wi-Fi para a plataforma **ThingSpeak**, permitindo a gestão remota da frota.

## 🚀 Tecnologias e Componentes

**Placa Principal:** BitDogLab (baseada no Raspberry Pi Pico W).

**Linguagem:** C (Raspberry Pi Pico SDK v2.0.1).

**Display:** OLED SSD1306 para visualização local.

**Feedback Visual:** Matriz de LEDs WS2812B e LED RGB.
 
**Protocolo de Comunicação:** HTTP GET via biblioteca lwIP.
 
**Cloud IoT:** ThingSpeak para monitoramento remoto.

## 🛠️ Funcionalidades e Implementação

### 1. Controle de Passageiros

A entrada e saída de passageiros é simulada via botões físicos (Botão A para incrementar e Botão B para decrementar). O sistema utiliza uma matriz de LEDs para indicar visualmente a lotação:

**Verde:**  $0 \le \text{Passageiros} \le 20$.
 
**Amarelo:** $21 \le \text{Passageiros} \le 34$.
 
**Vermelho:** $\text{Passageiros} \ge 35$.


### 2. Simulação de Autonomia

Como o protótipo não dispõe de sensores reais de bateria, a autonomia foi simulada de forma linear decrescente. A cada 3 segundos, a autonomia diminui 1 km. O estado é indicado pelo LED RGB:

**Verde:** Autonomia $> 150$ km.

**Amarelo:** $60 < \text{Autonomia} \le 150$ km.

**Vermelho:** Autonomia $\le 60$ km.

### 3. Integração com Nuvem (IoT)

Os dados são formatados em uma requisição HTTP e enviados ao ThingSpeak a cada 10 segundos.


## 📊 Fluxograma de Funcionamento

O sistema opera em um loop que monitora entradas, atualiza periféricos locais e realiza transmissões periódicas para a nuvem.

## 🎯 Conclusão

O projeto validou a viabilidade de sistemas de baixo custo para otimização do transporte público. Testes mostraram estabilidade na conexão Wi-Fi e precisão na atualização dos dados. Trabalhos futuros incluem o uso de sensores de presença reais e algoritmos para otimização de rotas.

---

Projeto desenvolvido por **EU mesmo** como parte da formação **EmbarcaTech**.

