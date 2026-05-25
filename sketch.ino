// ==============================================================================
// 1. IMPORTAÇÃO DE BIBLIOTECAS
// ==============================================================================
#include <Wire.h>               // Biblioteca nativa para comunicação I2C (usada pelo LCD e RTC)
#include <LiquidCrystal_I2C.h>  // Controla o display LCD via módulo I2C (usa só 2 pinos de dados)
#include <DHT.h>                // Controla o sensor de temperatura e umidade DHT
#include <RTClib.h>             // Controla o módulo de Relógio em Tempo Real (Real Time Clock)
#include <EEPROM.h>             // Permite gravar dados na memória não-volátil do Arduino (não apaga quando desliga)

// ==============================================================================
// 2. MAPEAMENTO DE HARDWARE (PINOS)
// Usamos #define para economizar memória RAM. O compilador troca essas palavras
// pelos números antes de compilar.
// ==============================================================================
#define LDR_PIN A1       // Pino analógico onde o sensor de luz está ligado
#define DHTPIN 2         // Pino digital de dados do sensor DHT
#define DHTTYPE DHT22    // Define o modelo do DHT (poderia ser DHT11)
#define BUZZER_PIN 7     // Pino do alto-falante (buzzer)
#define LED_VERDE 9      // Pino do LED de status "Tudo OK"
#define LED_AMARELO 10   // Pino do LED de status "Atenção"
#define LED_VERMELHO 11  // Pino do LED de status "Perigo/Crítico"
#define BTN_MENU 6       // Pino do botão para acessar o relógio/menu

// ==============================================================================
// 3. INSTANCIAÇÃO DE OBJETOS
// Criamos os "controles" para cada componente complexo usando as bibliotecas.
// ==============================================================================
DHT dht(DHTPIN, DHTTYPE);           // Cria o objeto 'dht' passando o pino e o tipo
LiquidCrystal_I2C lcd(0x27, 16, 2); // Cria o 'lcd'. 0x27 é o endereço padrão I2C; 16 colunas, 2 linhas
RTC_DS1307 rtc;                     // Cria o objeto 'rtc' para o modelo DS1307

// ==============================================================================
// 4. VARIÁVEIS GLOBAIS
// Variáveis que podem ser acessadas e alteradas por qualquer parte do código.
// ==============================================================================
// LDR - Começam invertidas para a calibração automática funcionar logo na 1ª leitura
int luzMin = 1023; 
int luzMax = 0;    

// Controle de tempo sem usar delay() (Técnica Non-Blocking)
unsigned long tempoAnterior = 0; // Guarda a última vez (em milissegundos) que lemos os sensores
int contadorLeituras = 0;        // Conta quantas leituras já fizemos para calcular a média
float somaTemp = 0;              // Acumulador de temperatura
float somaUmid = 0;              // Acumulador de umidade
long somaLuz = 0;                // Acumulador de luminosidade

// Ponteiro para gravar na EEPROM sem sobrescrever o mesmo dado
int enderecoEEPROM = 0;

// ==============================================================================
// 5. GRÁFICOS CUSTOMIZADOS (ARRAYS DE BYTES)
// Cada número binário (0b...) representa uma linha de 5 pixels do LCD. 
// 1 acende o pixel, 0 apaga.
// ==============================================================================
byte logo[8] = {
  0b10001, 0b01010, 0b01110, 0b00100,
  0b00100, 0b00100, 0b01110, 0b00000 // Forma uma taça de vinho
};

byte sol[8] = {
  0b00100, 0b10101, 0b01110, 0b11111,
  0b01110, 0b10101, 0b00100, 0b00000 // Forma um ícone de sol
};

byte alerta[8] = {
  0b00100, 0b00100, 0b00100, 0b00100,
  0b00100, 0b00000, 0b00100, 0b00000 // Forma um ponto de exclamação
};

// ==============================================================================
// 6. PROTÓTIPOS DE FUNÇÕES
// Avisa o compilador que essas funções existem lá embaixo, evitando erros de escopo
// ==============================================================================
void entrarNoMenu();
void processarAlertas(float temp, float umid, int luz);
void salvarLogEEPROM(float temp, float umid, int luz);

// ==============================================================================
// 7. SETUP - RODA APENAS UMA VEZ AO LIGAR O ARDUINO
// ==============================================================================
void setup() {
  Serial.begin(9600); // Inicia a comunicação com o computador (Monitor Serial)
  
  // Configura a direção de cada pino (entrada ou saída de energia)
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(LED_VERDE, OUTPUT);
  pinMode(LED_AMARELO, OUTPUT);
  pinMode(LED_VERMELHO, OUTPUT);
  
  // INPUT_PULLUP liga um resistor interno do Arduino no pino do botão.
  // Evita que o pino fique "flutuando" e lendo ruído elétrico.
  pinMode(BTN_MENU, INPUT_PULLUP); 

  // Inicia os módulos físicos
  dht.begin();
  lcd.init();
  lcd.backlight(); // Liga a luz de fundo do display
  
  // Envia os desenhos de bytes para a memória interna do display LCD
  lcd.createChar(0, logo);
  lcd.createChar(1, sol);
  lcd.createChar(2, alerta);

  // Inicia e verifica o Relógio
  if (!rtc.begin()) {
    Serial.println("RTC nao encontrado!");
  }
  if (!rtc.isrunning()) {
    // Se o relógio estiver zerado, ajusta para a data/hora que o código foi compilado
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  }

  // Animação inicial
  lcd.setCursor(0, 0);       // Vai para coluna 0, linha 0
  lcd.print("Boas vindas "); // Escreve o texto
  lcd.write(0);              // Desenha o caractere criado na posição 0 (a taça)
  delay(2500);               // Pausa tudo por 2,5 segundos para a pessoa ler
  lcd.clear();               // Limpa a tela
}

// ==============================================================================
// 8. LOOP - RODA INFINITAMENTE ENQUANTO TIVER ENERGIA
// ==============================================================================
void loop() {
  
  // Verifica se o botão foi apertado. (LOW significa apertado porque usamos INPUT_PULLUP)
  if (digitalRead(BTN_MENU) == LOW) {
    entrarNoMenu(); // Chama a função do menu
    return;         // O "return" força o loop a recomeçar, ignorando o código abaixo dele
  }

  // Lógica de Temporizador (Lê os sensores a cada 1000ms = 1 segundo)
  // millis() é um cronômetro interno do Arduino que conta o tempo desde que foi ligado.
  if (millis() - tempoAnterior >= 1000) {
    tempoAnterior = millis(); // Atualiza a marcação de tempo

    // Faz as leituras brutas dos sensores
    float t = dht.readTemperature();
    float h = dht.readHumidity();
    int l = analogRead(LDR_PIN);

    // --- Calibração Contínua Automática ---
    // Vai atualizando os limites de luz conhecidos sempre que achar um valor novo
    if (l > luzMax) luzMax = l;
    if (l < luzMin) luzMin = l;
    
    // Trava de segurança: Se min e max forem iguais, a função map() dá erro matemático
    if (luzMax == luzMin) {
      luzMax = luzMin + 1;
    }

    // isnan = "Is Not a Number". Verifica se o DHT falhou na leitura
    if (!isnan(t) && !isnan(h)) {
      somaTemp += t; // Adiciona o valor atual no acumulador (somaTemp = somaTemp + t)
      somaUmid += h;
      
      // map() transforma a leitura bruta do LDR (ex: de 300 a 800) em porcentagem (0 a 100)
      int perc = map(l, luzMax, luzMin, 0, 100);
      
      // Travas para garantir que a porcentagem não passe de 100 nem fique negativa
      if (perc < 0) perc = 0;
      if (perc > 100) perc = 100;
      somaLuz += perc;
      
      contadorLeituras++; // Registra que fizemos uma leitura com sucesso
    }

    // Quando juntar 2 leituras (passaram 2 segundos), calcula as médias
    if (contadorLeituras >= 2) {
      float mediaTemp = somaTemp / 2.0;
      float mediaUmid = somaUmid / 2.0;
      int mediaLuz = somaLuz / 2;

      // Manda as médias calculadas para as funções que controlam as regras e gravam dados
      processarAlertas(mediaTemp, mediaUmid, mediaLuz);
      salvarLogEEPROM(mediaTemp, mediaUmid, mediaLuz);

      // Zera todas as variáveis para começar a calcular a próxima rodada do zero
      somaTemp = 0; somaUmid = 0; somaLuz = 0; contadorLeituras = 0;
    }
  }
}

// ==============================================================================
// 9. REGRAS DE NEGÓCIO E INTERFACE (DISPLAYS E LEDS)
// Recebe as médias, atualiza a tela e liga/desliga as saídas
// ==============================================================================
void processarAlertas(float temp, float umid, int luz) {
  lcd.clear(); // Limpa sujeira antiga da tela
  
  // Define que é "Verdadeiro" se a temperatura ou umidade saírem da faixa ideal do vinho
  bool alertaTemp = (temp < 10.0 || temp > 16.0);
  bool alertaUmid = (umid < 60.0 || umid > 80.0);

  // --- Linha 1 do LCD: Tratamento Visual da Luz ---
  lcd.setCursor(0, 0);
  lcd.write(1); // Desenha o Sol
  
  // Escreve os textos baseados na porcentagem de luz
  if (luz <= 20) {
    lcd.print(" Baixa ");
  } 
  else if (luz <= 50) {
    lcd.write(2); // Desenha a Exclamação
    lcd.print(" Media ");
  } 
  else {
    lcd.write(2); // Desenha a Exclamação
    lcd.print(" Alta! ");
  }
  
  // Posiciona no final da primeira linha e mostra o valor numérico
  lcd.setCursor(11, 0);
  lcd.print(luz);
  lcd.print("%");

  // --- Linha 2 do LCD: Mostra os valores de T e U ---
  lcd.setCursor(0, 1);
  lcd.print("T:");
  lcd.print(temp, 1); // ", 1" indica que queremos mostrar apenas 1 casa decimal
  lcd.print(" U:");
  lcd.print(umid, 0); // ", 0" remove as casas decimais (exibe número inteiro)
  lcd.print("%");

  // --- Atuadores ---
  // Por segurança, apaga todos os LEDs e o Buzzer antes de decidir quem deve ligar
  digitalWrite(LED_VERDE, LOW);
  digitalWrite(LED_AMARELO, LOW);
  digitalWrite(LED_VERMELHO, LOW);
  digitalWrite(BUZZER_PIN, LOW);

  // Lógica de Ativação (Regras de Criticidade)
  if (luz > 50 || alertaTemp || alertaUmid) {
    // Se a luz for altíssima OU clima zoar: Alerta Vermelho e Apito ativados
    digitalWrite(LED_VERMELHO, HIGH);
    digitalWrite(BUZZER_PIN, HIGH);
  } 
  else if (luz > 20 && luz <= 50) {
    // Se clima ok, mas luz média: Alerta Amarelo e Apito ativados
    digitalWrite(LED_AMARELO, HIGH);
    digitalWrite(BUZZER_PIN, HIGH);
  } 
  else {
    // Se nada de ruim acontecer: LED Verde ligado
    digitalWrite(LED_VERDE, HIGH);
  }
}

// ==============================================================================
// 10. DATA LOGGER (GRAVAÇÃO EM MEMÓRIA NÃO-VOLÁTIL)
// Salva as informações de forma sequencial na plaquinha.
// ==============================================================================
void salvarLogEEPROM(float temp, float umid, int luz) {
  DateTime agora = rtc.now(); // Puxa a hora/data atual do módulo RTC
  
  // Grava o timestamp (segundos desde 1970) e avança o endereço pelo tamanho do dado
  EEPROM.put(enderecoEEPROM, agora.unixtime());
  enderecoEEPROM += sizeof(uint32_t); // uint32_t ocupa 4 bytes
  
  // Grava a temperatura
  EEPROM.put(enderecoEEPROM, temp);
  enderecoEEPROM += sizeof(float);    // float ocupa 4 bytes
  
  // Grava a umidade
  EEPROM.put(enderecoEEPROM, umid);
  enderecoEEPROM += sizeof(float);

  // Cria um buffer circular: A EEPROM do Uno tem só 1024 bytes de limite.
  // Se chegar perto do final, volta pro zero para não dar erro, sobrescrevendo os mais antigos.
  if (enderecoEEPROM > 1000) {
    enderecoEEPROM = 0;
  }
}

// ==============================================================================
// 11. FUNÇÃO DO MENU (LONG PRESS DO BOTÃO)
// Exibe a hora do relógio se o botão for segurado por 1 segundo.
// ==============================================================================
void entrarNoMenu() {
  unsigned long tempoInicio = millis();
  unsigned long atualizacaoAnterior = 0;
  bool modoRelogio = false;
  
  // Fica preso aqui enquanto o botão estiver pressionado
  while (digitalRead(BTN_MENU) == LOW) {
    
    // Se o botão for segurado por mais de 1 segundo, ativa o modo relógio
    if (!modoRelogio && (millis() - tempoInicio >= 1000)) {
      modoRelogio = true;
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Hora atual:");
    }
    
    // Se estiver no modo relógio, atualiza os segundos na tela a cada 200ms
    if (modoRelogio && (millis() - atualizacaoAnterior >= 200)) {
      atualizacaoAnterior = millis();
      DateTime agora = rtc.now(); // Puxa o horário atualizado do chip
      
      lcd.setCursor(0, 1);
      
      // Formatação dos dígitos para manter sempre dois algarismos
      if (agora.hour() < 10) lcd.print('0');
      lcd.print(agora.hour(), DEC);
      lcd.print(':');
      
      if (agora.minute() < 10) lcd.print('0');
      lcd.print(agora.minute(), DEC);
      lcd.print(':');
      
      if (agora.second() < 10) lcd.print('0');
      lcd.print(agora.second(), DEC);
    }
  }
  
  // Se soltar o botão antes de dar 1 segundo total
  if (!modoRelogio) {
    lcd.clear();
    lcd.print("Segure por 1s!");
    delay(1000);
  }
  
  lcd.clear(); // Limpa a tela ao soltar o botão para voltar aos sensores
}