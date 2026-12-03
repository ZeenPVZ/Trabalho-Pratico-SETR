/*
 * ============================================================================
 *  SETR — Trabalho Prático "Smart Mobility"
 *  Sistema B — Monitorização das condições de circulação
 *  Requisito adicional: IoT DASHBOARD (dados enviados pela série para um
 *                       dashboard no PC, em linhas "DADOS;...")
 *  Plataforma: Arduino Uno físico (maquete) — o Tinkercad não tem DHT11/22
 * ============================================================================
 *
 *  Funcionamento:
 *   - De 2 em 2 s lê a temperatura e a humidade do DHT e compara-as com
 *     4 limiares configuráveis (atenção e crítico, para T e para H):
 *       NORMAL : T e H abaixo dos limiares de atenção
 *       ATENCAO: pelo menos uma ultrapassa o limiar de atenção
 *                -> 1.ª linha do LCD com a mensagem de aviso
 *       ALERTA : as duas ultrapassam o limiar crítico
 *                -> mensagem intermitente no LCD + buzzer intermitente
 *   - A 2.ª linha do LCD mostra sempre os valores medidos.
 *   - Botões para ajustar os limiares sem reprogramar:
 *       MENU : entra no modo de edição / passa ao limiar seguinte /
 *              depois do último, sai e guarda
 *       +  / - : aumenta / diminui o limiar mostrado
 *     Os limiares ficam guardados na EEPROM (mantêm-se ao desligar).
 *   - Monitor série: limiares no arranque + valores a cada leitura.
 *
 *  Ligações (Arduino Uno):
 *   - LCD 16x2: RS->12, E->11, D4->5, D5->4, D6->3, D7->2, RW->GND,
 *               VSS->GND, VDD->5V, A->220 Ω->5V, K->GND
 *   - Potenciómetro 10 kΩ: extremos a 5V e GND, cursor (meio) -> V0 do LCD
 *   - DHT11 (módulo de 3 pinos): DATA->7, VCC->5V, GND->GND
 *   - Buzzer: + -> 8, - -> GND
 *   - Botões (uma perna no pino, a outra no GND; usa INPUT_PULLUP):
 *       MENU -> 9, + -> 10, - -> 6
 *
 *  Bibliotecas: LiquidCrystal e EEPROM (já incluídas no IDE),
 *               "DHT sensor library" e "Adafruit Unified Sensor" (Adafruit)
 * ============================================================================
 */

#include <LiquidCrystal.h>
#include <DHT.h>
#include <EEPROM.h>

// ----------------------------- Pinos ----------------------------------------
const uint8_t PIN_DHT       = 7;
const uint8_t PIN_BUZZER    = 8;
const uint8_t PIN_BTN_MENU  = 9;
const uint8_t PIN_BTN_MAIS  = 10;
const uint8_t PIN_BTN_MENOS = 6;

#define TIPO_DHT DHT11            // mudar para DHT22 se for esse o sensor

LiquidCrystal lcd(12, 11, 5, 4, 3, 2);   // RS, E, D4, D5, D6, D7
DHT dht(PIN_DHT, TIPO_DHT);

// --------------------------- Temporizações ----------------------------------
const unsigned long PERIODO_LEITURA_MS = 2000;   // DHT11: no máximo 1 leitura/s
const unsigned long PERIODO_PISCA_MS   = 500;    // intermitência do alerta
const unsigned long DEBOUNCE_MS        = 50;
const unsigned long TIMEOUT_EDICAO_MS  = 15000;  // sai da edição sem teclas
const unsigned int  FREQ_BUZZER_HZ     = 2000;

// ----------------------------- Limiares -------------------------------------
struct Limiares {
  int16_t tAten;   // °C
  int16_t tCrit;   // °C
  int16_t hAten;   // %
  int16_t hCrit;   // %
};
const Limiares LIM_DEFEITO = {28, 32, 70, 85};
Limiares lim;

// Limites físicos do DHT11 (0–50 °C, 20–90 %)
const int16_t T_MIN = 0,  T_MAX = 50;
const int16_t H_MIN = 20, H_MAX = 95;

// EEPROM: byte 0 = marca de validade, a seguir a struct dos limiares
const uint8_t EEPROM_MARCA = 0xB5;
const int     EEPROM_END_LIM = 1;

// Parâmetros editáveis (mesma ordem da struct)
const uint8_t N_PARAMS = 4;
const char* const NOMES_PARAM[N_PARAMS]    = {"T atencao", "T critico",
                                              "H atencao", "H critico"};
const char* const UNIDADES_PARAM[N_PARAMS] = {"C", "C", "%", "%"};

// ------------------------------ Estado --------------------------------------
enum Estado { NORMAL, ATENCAO, ALERTA, ERRO_SENSOR };
const char* const NOMES_ESTADO[] = {"NORMAL", "ATENCAO", "ALERTA", "ERRO"};

Estado estado = NORMAL;
float  temperatura = NAN;
float  humidade    = NAN;
bool   tAcimaAten = false, hAcimaAten = false;   // para a mensagem de aviso

bool    modoEdicao  = false;
uint8_t paramAtual  = 0;
unsigned long tUltimaTecla = 0;

unsigned long tLeitura = 0;
unsigned long tPisca   = 0;
bool piscaLigado = true;

// ------------------------------ Botões --------------------------------------
// Anti-ressalto não bloqueante: só aceita a mudança depois de estável
// durante DEBOUNCE_MS. Devolve true apenas no instante em que é premido.
struct Botao {
  uint8_t pino;
  bool estavel;               // último estado aceite (HIGH = solto)
  bool leitura;               // última leitura em bruto
  unsigned long tMudanca;
};
Botao btnMenu  = {PIN_BTN_MENU,  HIGH, HIGH, 0};
Botao btnMais  = {PIN_BTN_MAIS,  HIGH, HIGH, 0};
Botao btnMenos = {PIN_BTN_MENOS, HIGH, HIGH, 0};

bool foiPremido(Botao &b) {
  bool l = digitalRead(b.pino);
  if (l != b.leitura) {
    b.leitura = l;
    b.tMudanca = millis();
  }
  if (millis() - b.tMudanca >= DEBOUNCE_MS && l != b.estavel) {
    b.estavel = l;
    return b.estavel == LOW;   // INPUT_PULLUP: premido = LOW
  }
  return false;
}

// ============================================================================
//  Limiares: acesso, validação e EEPROM
// ============================================================================
int16_t* valorParam(uint8_t i) {
  switch (i) {
    case 0:  return &lim.tAten;
    case 1:  return &lim.tCrit;
    case 2:  return &lim.hAten;
    default: return &lim.hCrit;
  }
}

// Intervalo permitido para cada limiar (garante atenção < crítico)
void limitesParam(uint8_t i, int16_t &mn, int16_t &mx) {
  switch (i) {
    case 0:  mn = T_MIN;          mx = lim.tCrit - 1; break;
    case 1:  mn = lim.tAten + 1;  mx = T_MAX;         break;
    case 2:  mn = H_MIN;          mx = lim.hCrit - 1; break;
    default: mn = lim.hAten + 1;  mx = H_MAX;         break;
  }
}

bool limiaresValidos(const Limiares &l) {
  return l.tAten >= T_MIN && l.tCrit <= T_MAX && l.tAten < l.tCrit &&
         l.hAten >= H_MIN && l.hCrit <= H_MAX && l.hAten < l.hCrit;
}

void carregarLimiares() {
  if (EEPROM.read(0) == EEPROM_MARCA) {
    EEPROM.get(EEPROM_END_LIM, lim);
    if (limiaresValidos(lim)) return;
  }
  lim = LIM_DEFEITO;           // primeira utilização ou dados inválidos
}

void guardarLimiares() {
  EEPROM.put(EEPROM_END_LIM, lim);   // put só escreve os bytes que mudaram
  EEPROM.update(0, EEPROM_MARCA);
}

void imprimirLimiares() {
  Serial.println(F("Limiares definidos:"));
  Serial.print(F("  Temperatura: atencao > ")); Serial.print(lim.tAten);
  Serial.print(F(" C | critico > "));            Serial.print(lim.tCrit);
  Serial.println(F(" C"));
  Serial.print(F("  Humidade:    atencao > ")); Serial.print(lim.hAten);
  Serial.print(F(" % | critico > "));            Serial.print(lim.hCrit);
  Serial.println(F(" %"));
}

// ============================================================================
//  Avaliação do estado
// ============================================================================
Estado avaliar(float t, float h) {
  tAcimaAten = t > lim.tAten;
  hAcimaAten = h > lim.hAten;
  bool tAcimaCrit = t > lim.tCrit;
  bool hAcimaCrit = h > lim.hCrit;

  if (tAcimaCrit && hAcimaCrit) return ALERTA;    // ambas críticas
  if (tAcimaAten || hAcimaAten) return ATENCAO;   // pelo menos uma em atenção
  return NORMAL;
}

// Mensagem de aviso (16 caracteres, cabe na 1.ª linha do LCD)
const char* mensagemAtencao() {
  if (tAcimaAten && hAcimaAten) return "ATEN:TEMP+HUMID.";
  if (hAcimaAten)               return "ATEN:PISO HUMIDO";
  return                               "ATEN:TEMP. ALTA";
}

// ============================================================================
//  Saídas: LCD e buzzer
// ============================================================================
// Escreve uma linha completa do LCD, preenchendo o resto com espaços
void escreverLinha(uint8_t linha, const char* texto) {
  lcd.setCursor(0, linha);
  uint8_t n = 0;
  while (texto[n] != '\0' && n < 16) {
    lcd.print(texto[n]);
    n++;
  }
  while (n < 16) {
    lcd.print(' ');
    n++;
  }
}

void mostrarValores() {
  char tTxt[7];
  char linha[17];
  dtostrf(temperatura, 4, 1, tTxt);             // ex.: "21.5"
  snprintf(linha, sizeof(linha), "T:%sC  H:%d%%", tTxt, (int)(humidade + 0.5));
  escreverLinha(1, linha);
}

void mostrarEdicao() {
  char linha[17];
  snprintf(linha, sizeof(linha), "Editar %s", NOMES_PARAM[paramAtual]);
  escreverLinha(0, linha);
  snprintf(linha, sizeof(linha), "Valor: %d %s +/-",
           *valorParam(paramAtual), UNIDADES_PARAM[paramAtual]);
  escreverLinha(1, linha);
}

// Atualiza o LCD e o buzzer conforme o estado (chamada de 500 em 500 ms)
void atualizarSaidas() {
  if (modoEdicao) {
    noTone(PIN_BUZZER);
    mostrarEdicao();
    return;
  }

  switch (estado) {
    case NORMAL:
      noTone(PIN_BUZZER);
      escreverLinha(0, "ESTADO: NORMAL");
      mostrarValores();
      break;

    case ATENCAO:
      noTone(PIN_BUZZER);
      escreverLinha(0, mensagemAtencao());
      mostrarValores();
      break;

    case ALERTA:
      // Mensagem e buzzer intermitentes, em sincronia
      if (piscaLigado) {
        escreverLinha(0, "ALERTA: CRITICO!");
        tone(PIN_BUZZER, FREQ_BUZZER_HZ);
      } else {
        escreverLinha(0, "");
        noTone(PIN_BUZZER);
      }
      mostrarValores();
      break;

    case ERRO_SENSOR:
      noTone(PIN_BUZZER);
      escreverLinha(0, "ERRO SENSOR DHT");
      escreverLinha(1, "Verificar ligac.");
      break;
  }
}

// ============================================================================
//  Leitura do sensor e envio para a série / dashboard
// ============================================================================
void enviarSerie() {
  // Linha legível
  Serial.print(F("T: "));        Serial.print(temperatura, 1);
  Serial.print(F(" C | H: "));   Serial.print(humidade, 0);
  Serial.print(F(" % | Estado: "));
  Serial.println(NOMES_ESTADO[estado]);

  // Linha para o dashboard IoT (formato fixo, separado por ';')
  Serial.print(F("DADOS;T="));   Serial.print(temperatura, 1);
  Serial.print(F(";H="));        Serial.print(humidade, 1);
  Serial.print(F(";ESTADO="));   Serial.print(NOMES_ESTADO[estado]);
  Serial.print(F(";TA="));       Serial.print(lim.tAten);
  Serial.print(F(";TC="));       Serial.print(lim.tCrit);
  Serial.print(F(";HA="));       Serial.print(lim.hAten);
  Serial.print(F(";HC="));       Serial.println(lim.hCrit);
}

void lerSensor() {
  float h = dht.readHumidity();
  float t = dht.readTemperature();

  if (isnan(h) || isnan(t)) {
    estado = ERRO_SENSOR;
    Serial.println(F("ERRO: falha na leitura do DHT"));
    Serial.println(F("DADOS;ESTADO=ERRO"));
    return;
  }

  temperatura = t;
  humidade = h;
  estado = avaliar(t, h);
  enviarSerie();
}

// ============================================================================
//  Edição dos limiares com os botões
// ============================================================================
void sairEdicao() {
  modoEdicao = false;
  guardarLimiares();
  Serial.println(F(">> Limiares atualizados e guardados na EEPROM"));
  imprimirLimiares();
  if (!isnan(temperatura)) {
    estado = avaliar(temperatura, humidade);   // reavalia com os novos valores
  }
}

void alterarParam(int8_t delta) {
  int16_t mn, mx;
  limitesParam(paramAtual, mn, mx);
  int16_t* v = valorParam(paramAtual);
  *v = constrain(*v + delta, mn, mx);
}

void tratarBotoes() {
  bool menu  = foiPremido(btnMenu);
  bool mais  = foiPremido(btnMais);
  bool menos = foiPremido(btnMenos);

  if (menu) {
    tUltimaTecla = millis();
    if (!modoEdicao) {
      modoEdicao = true;
      paramAtual = 0;
      Serial.println(F(">> Modo de edicao dos limiares"));
    } else if (++paramAtual >= N_PARAMS) {
      sairEdicao();
    }
    atualizarSaidas();
    return;
  }

  if (!modoEdicao) return;

  if (mais || menos) {
    tUltimaTecla = millis();
    alterarParam(mais ? +1 : -1);
    atualizarSaidas();
  }

  if (millis() - tUltimaTecla >= TIMEOUT_EDICAO_MS) {
    sairEdicao();
    atualizarSaidas();
  }
}

// ============================================================================
//  setup / loop
// ============================================================================
void setup() {
  Serial.begin(9600);

  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_BTN_MENU, INPUT_PULLUP);
  pinMode(PIN_BTN_MAIS, INPUT_PULLUP);
  pinMode(PIN_BTN_MENOS, INPUT_PULLUP);

  lcd.begin(16, 2);
  dht.begin();
  carregarLimiares();

  escreverLinha(0, "Sistema B");
  escreverLinha(1, "A iniciar...");

  Serial.println(F("=== Sistema B - Monitorizacao das condicoes de circulacao ==="));
  imprimirLimiares();

  delay(2000);          // o DHT precisa de ~1-2 s para estabilizar
  lerSensor();
  atualizarSaidas();
  tLeitura = tPisca = millis();
}

void loop() {
  tratarBotoes();

  unsigned long agora = millis();

  if (agora - tLeitura >= PERIODO_LEITURA_MS) {
    tLeitura = agora;
    if (!modoEdicao) lerSensor();
  }

  if (agora - tPisca >= PERIODO_PISCA_MS) {
    tPisca = agora;
    piscaLigado = !piscaLigado;
    atualizarSaidas();
  }
}