# Sistema de Monitoramento IoT para Vinheria Agnello
### Checkpoint 02 - Edge Computing & Computer Systems (2026.1)

---

## 📋 Descrição do Projeto
Este projeto consiste em um sistema inteligente de monitoramento ambiental baseado em **Edge Computing** desenvolvido para a **Vinheria Agnello**. O objetivo principal é garantir a integridade e a máxima qualidade no armazenamento de vinhos finos (especialmente brancos e espumantes), controlando rigorosamente três fatores críticos que causam alterações orgânicas indesejadas na bebida:

1. **Luminosidade:** Deve ser mantida em penumbra constante para evitar reações químicas provocadas por raios ultravioleta.
2. **Temperatura:** O ambiente ideal exige constância próxima aos **13°C**, com flutuações severamente prejudiciais se ultrapassarem 3°C (faixa segura definida entre **10°C e 16°C**).
3. **Humidade:** Deve ser mantida próxima a **70%** (faixa de segurança entre **60% e 80%**). Humidade baixa resseca a rolha e oxida o vinho; humidade alta danifica rótulos e prolifera fungos.

O sistema realiza a leitura automatizada dos sensores, calcula médias dinâmicas para estabilização dos dados, exibe alertas visuais/sonoros multinível em tempo real, registra logs históricos com carimbo de data/hora (Timestamp) em memória não-volátil e oferece uma interface física interativa.

---

## 🚀 Funcionalidades Principais
* **Calibração Automática e Contínua do LDR:** O sistema ajusta-se sozinho às condições de iluminação do ambiente dinamicamente, mapeando as leituras analógicas brutas em uma escala de luminosidade de 0% a 100%, eliminando a necessidade de valores fixos (*hardcoded*).
* **Processamento Baseado em Médias Móveis:** Coleta leituras a cada 1 segundo e calcula a média ponderada a cada 2 segundos (otimizado para dinâmicas de apresentação e excelente experiência de usuário - UX), atualizando os atuadores e o display de forma suave.
* **Alertas Inteligentes Multinível:** * **Estado OK (Luz até 20% + Clima Ideal):** Ativa apenas o **LED Verde**. O ambiente está perfeito.
  * **Estado de Atenção (Luz entre 21% e 50%):** Ativa o **LED Amarelo** e emite um sinal sonoro contínuo no **Buzzer**.
  * **Estado Crítico (Luz acima de 50% OU Temperatura/Humidade fora das faixas de segurança):** Ativa o **LED Vermelho** e o **Buzzer** em volume máximo. O display LCD indica o parâmetro violado.
* **Data Logger em Memória EEPROM:** Registra permanentemente as médias de temperatura, humidade e luz acompanhadas pelo exato segundo em que foram coletadas através do relógio RTC. O armazenamento utiliza uma estrutura de **Buffer Circular** limitada a 1000 bytes para proteger a vida útil da memória do microcontrolador.
* **Modo Relógio em Tempo Real (Interrupção por Botão):** Ao manter o botão de menu pressionado por pelo menos 1 segundo, o monitoramento é pausado de forma segura e o Display exibe um relógio digital atualizado em tempo real diretamente do chip RTC.

---

## 🛠️ Componentes Utilizados e Pinagem

### Mapeamento de Hardware (Arduino Uno)
| Componente | Pino no Arduino | Tipo de Sinal | Função |
| :--- | :--- | :--- | :--- |
| **Sensor LDR (Fotoresístor)** | `A1` | Analógico (Input) | Captação do nível de luminosidade local |
| **Sensor DHT22 (Clima)** | `2` | Digital (Input) | Leitura digital de Temperatura e Humidade |
| **Buzzer Ativo** | `7` | Digital (Output) | Alerta sonoro para estados de Atenção e Crítico |
| **LED Verde** | `9` | Digital (PWM/Output) | Sinalização visual de ambiente em conformidade (OK) |
| **LED Amarelo** | `10` | Digital (PWM/Output) | Sinalização visual de estado de Atenção (Luz Média) |
| **LED Vermelho** | `11` | Digital (PWM/Output) | Sinalização visual de estado Crítico (Clima/Luz Ruins) |
| **Pushbutton (Botão)** | `6` | Digital (Input_Pullup) | Gatilho para ativação do relógio em tempo real |
| **Display LCD 16x2 I2C** | `A4 (SDA) / A5 (SCL)` | Comunicação I2C | Interface visual principal do operador |
| **Módulo RTC DS1307** | `A4 (SDA) / A5 (SCL)` | Comunicação I2C | Fornecimento de data e hora exatas para o sistema |

---

## 💻 Estrutura de Arquivos do Repositório
* `sketch.ino`: Código-fonte unificado em C++ com a lógica de controle, gerenciamento de tempo sem bloqueios e regras de negócio.
* `diagram.json`: Arquivo de configuração de hardware para reprodução imediata do circuito no simulador Wokwi.
* `README.md`: Este manual completo de operação, arquitetura e especificações do projeto.

---

## 📖 Manual de Operação e Uso

### 1. Inicialização e Animação de Boot
Assim que o Arduino é conectado à alimentação (ou a simulação é iniciada), o display LCD inicializa os barramentos de comunicação e exibe uma tela de boas-vindas customizada com o logotipo gráfico animado da Vinheria Agnello (ícone estilizado de uma taça de vinho). 

### 2. Monitoramento Contínuo e Leitura do Display
Após a tela de boas-vindas, o sistema entra em modo de operação normal. O display LCD é dividido em duas linhas informativas:
* **Linha 1:** Apresenta o ícone de um Sol customizado, seguido pelo estado atual da luminosidade escrito por extenso (`Baixa`, `Media` ou `Alta!`) e a porcentagem exata calculada em tempo real (ex: `15%`).
* **Linha 2:** Exibe de forma compacta os valores médios de Temperatura (`T:XX.XC`) e Humidade (`U:XX%`).

### 3. Simulando Variações e Testando os Alertas
Para validar o funcionamento no ambiente simulado do Wokwi:
* **Alterar Clima:** Clique em cima do componente azul do sensor **DHT22**. Arraste os controles deslizantes (*sliders*). Coloque a temperatura em `13°C` e humidade em `70%` para observar o sistema em conformidade (LED Verde aceso). Altere a temperatura para valores fora de `10°C` a `16°C` para ver o LED Vermelho e o Buzzer dispararem instantaneamente.
* **Alterar Luz:** Clique sobre o componente do sensor **LDR**. Mexa na barra de luminosidade. Ao arrastar para o escuro, a porcentagem cai e o LED Verde acende. Na região central, o LED Amarelo e o Buzzer entram em ação. Na região de luz forte, o LED Vermelho assume o controle.

### 4. Consultando o Relógio RTC em Tempo Real
Mantenha o botão azul pressionado. Se o clique durar menos de 1 segundo, o display exibirá o aviso `Segure por 1s!`. Se mantiver pressionado por 1 segundo ou mais, a tela mudará para o modo relógio, exibindo o texto `Hora atual:` na primeira linha e o horário (`HH:MM:SS`) avançando em tempo real na segunda linha. O relógio continuará rodando na tela enquanto você segurar o botão. Assim que o botão for solto, o sistema limpa a tela e retorna ao monitoramento ambiental em menos de um segundo.

---

## ⚡ Detalhes Técnicos de Arquitetura de Software
* **Programação Não-Bloqueante (Multitasking Baseado em `millis()`):** O código foi integralmente projetado sem a utilização da função `delay()` dentro do fluxo principal do `loop()`. Isso garante que o microcontrolador consiga varrer o estado do botão de menu milhares de vezes por segundo, garantindo precisão instantânea no clique, enquanto executa as leituras dos sensores de forma assíncrona exatamente a cada 1 segundo.
* **Proteção contra Divisão por Zero:** A lógica possui um algoritmo de segurança na calibração contínua que impede que os limites mínimo e máximo de luz fiquem iguais, blindando a função `map()` contra falhas matemáticas críticas de compilação ou execução.
* **Otimização de Memória na EEPROM:** Como a memória EEPROM possui um limite de ciclos de escrita por endereço, os dados são salvos em estruturas compactas sequenciais. O uso do buffer circular faz com que o endereço retorne a zero ao atingir o byte 1000, evitando a corrupção do restante da memória do chip e permitindo o registro infinito por sobreposição dos dados mais antigos.

---

## 🔧 Dependências de Software (Bibliotecas Necessárias)
Caso pretenda compilar este código localmente na IDE do Arduino ou configurar manualmente as dependências no Wokwi, certifique-se de instalar as seguintes bibliotecas através do *Library Manager*:
1. `LiquidCrystal I2C` por Frank de Brabander
2. `DHT sensor library` por Adafruit
3. `Adafruit Unified Sensor` por Adafruit
4. `RTClib` por Adafruit
