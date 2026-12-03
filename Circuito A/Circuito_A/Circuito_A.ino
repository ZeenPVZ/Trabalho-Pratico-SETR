/*
 * ============================================================================
 *  SETR — Trabalho Prático "Smart Mobility"
 *  Sistema A — Iluminação pública inteligente
 *  Requisito adicional: MULTITASKING (escalonador cooperativo com millis())
 * ============================================================================
 *
 *  Funcionamento:
 *   - Modo AUTOMÁTICO: o LDR define o nível de iluminação
 *       dia        -> nível 0 (0%)
 *       crepúsculo -> nível 1 (30%)
 *       noite      -> nível 2 (60%)
 *     À noite, se o PIR detetar presença, a iluminação sobe para 100%
 *     e mantém-se assim durante TEMPO_PRESENCA_MS após o último movimento.
 *   - Modo MANUAL: o nível é escolhido no comando IR (0%, 30%, 60%, 100%).
 *   - A tecla de modo do comando alterna entre AUTO e MANUAL
 *     (comando real: CH ou PLAY/PAUSE; simulador: POWER ou FUNC/STOP).
 *
 *  Multitasking — duas tarefas periódicas concorrentes:
 *   - Tarefa 1 "Atuação"  (20 ms):  lê o comando IR e atualiza o PWM dos LEDs.
 *   - Tarefa 2 "Sensores" (100 ms): lê o LDR e o PIR e calcula o nível
 *                                    automático; de 1 em 1 s escreve o estado
 *                                    no monitor série.
 *   Escalonamento cíclico, cooperativo (não-preemptivo), com períodos fixos.
 *   As tarefas estão ordenadas por período (a mais curta primeiro), o que
 *   lhe dá prioridade quando ambas ficam prontas no mesmo instante.
 *   Nenhuma tarefa usa delay(), por isso nenhuma bloqueia a outra.
 *
 *  Ligações (Arduino Uno):
 *   - LDR (divisor de tensão com resistência de 10 kΩ), uma de duas formas:
 *       LDR_LIGADO_AO_5V = 0:  5V -> 10 kΩ -> A0 -> LDR -> GND
 *                              (mais luz = tensão MAIS BAIXA em A0)
 *       LDR_LIGADO_AO_5V = 1:  5V -> LDR -> A0 -> 10 kΩ -> GND
 *                              (mais luz = tensão MAIS ALTA em A0)
 *   - PIR: OUT -> pino 2
 *   - Recetor IR: OUT -> pino 7
 *   - LEDs: pinos 5, 6 e 9 -> resistência 220 Ω -> LED -> GND
 *     (os pinos 3 e 11 não podem ser usados: o IRremote ocupa o Timer2,
 *      que gera o PWM desses pinos)
 * ============================================================================
 */

#include <IRremote.h>

// ============================ CONFIGURAÇÃO ==================================
// 1 = comando físico "Car MP3" (Arduino real), 0 = simulador (Tinkercad/Wokwi)
#define COMANDO_REAL 1

// Posição do LDR no divisor de tensão (ver "Ligações" acima)
#define LDR_LIGADO_AO_5V 0
// ============================================================================

// ----------------------------- Pinos ----------------------------------------
const uint8_t PIN_LDR = A0;
const uint8_t PIN_PIR = 2;
const uint8_t PIN_IR  = 7;
const uint8_t PINS_LED[] = {5, 6, 9};            // PWM no Timer0/Timer1
const uint8_t N_LEDS = sizeof(PINS_LED) / sizeof(PINS_LED[0]);

// ------------------------ Níveis de iluminação ------------------------------
// Índice do nível -> percentagem de brilho
//   0 = 0%, 1 = 30%, 2 = 60%, 3 = 100%
const uint8_t PERCENTAGEM[] = {0, 30, 60, 100};
const uint8_t NIVEL_MAX = 3;

// --------------------- Limiares do LDR (em volts) ---------------------------
// Ajustar depois de ver os valores no monitor série.
#if LDR_LIGADO_AO_5V
  // Mais luz = tensão mais alta
  const float V_DIA   = 3.5;   // acima disto: dia   -> nível 0
  const float V_NOITE = 1.5;   // abaixo disto: noite -> nível 2
#else
  // Mais luz = tensão mais baixa
  const float V_DIA   = 1.5;   // abaixo disto: dia  -> nível 0
  const float V_NOITE = 3.5;   // acima disto: noite -> nível 2
#endif
// Entre os dois limiares: crepúsculo -> nível 1

// Tempo em que a luz fica a 100% depois do último movimento detetado
const unsigned long TEMPO_PRESENCA_MS = 5000;

// ------------------- Códigos do comando IR (protocolo NEC) ------------------
// Valores do campo decodedIRData.command. Se algum botão não funcionar,
// carreguem nele: o código aparece no monitor série e pode ser posto aqui.
#if COMANDO_REAL
  // Comando "Car MP3" de 21 teclas
  const uint8_t IR_MODO[] = {0x46, 0x43};        // CH, PLAY/PAUSE
  const uint8_t IR_0[]    = {0x16};
  const uint8_t IR_1[]    = {0x0C};
  const uint8_t IR_2[]    = {0x18};
  const uint8_t IR_3[]    = {0x5E};
  #define NOME_TECLA_MODO "CH"
#else
  //                         Tinkercad   Wokwi
  const uint8_t IR_MODO[] = {0x00, 0x02, 0xA2};  // POWER, FUNC/STOP | POWER
  const uint8_t IR_0[]    = {0x0C,       0x68};
  const uint8_t IR_1[]    = {0x10,       0x30};
  const uint8_t IR_2[]    = {0x11,       0x18};
  const uint8_t IR_3[]    = {0x12,       0x7A};
  #define NOME_TECLA_MODO "POWER"
#endif

// Devolve true se o código cmd estiver na lista
bool codigoEm(uint8_t cmd, const uint8_t lista[], uint8_t n) {
  for (uint8_t i = 0; i < n; i++) {
    if (lista[i] == cmd) return true;
  }
  return false;
}
#define EM(cmd, lista) codigoEm(cmd, lista, sizeof(lista))

// ------------------------------ Estado --------------------------------------
enum Modo { AUTOMATICO, MANUAL };

Modo    modo        = AUTOMATICO;
uint8_t nivelAuto   = 0;      // nível calculado pela tarefa de sensores
uint8_t nivelManual = 0;      // nível escolhido no comando
uint8_t nivelAtual  = 0;      // nível efetivamente aplicado aos LEDs
float   tensaoLDR   = 0.0;    // tensão lida no LDR (V)
bool    movimento   = false;  // presença ativa (inclui tempo de retenção)
unsigned long ultimoMovimento = 0;
uint8_t contadorLog = 0;      // conta execuções da tarefa de sensores

// --------------------------- Escalonador ------------------------------------
// Cada tarefa tem um período, o instante da última execução e a função.
struct Tarefa {
  unsigned long periodo;       // ms
  unsigned long ultimaExec;    // ms
  void (*funcao)();
};

void tarefaAtuacao();
void tarefaSensores();

// Ordem = prioridade: a tarefa de período mais curto vem primeiro
Tarefa tarefas[] = {
  {20,  0, tarefaAtuacao},
  {100, 0, tarefaSensores},
};
const uint8_t N_TAREFAS = sizeof(tarefas) / sizeof(tarefas[0]);

// ============================================================================
//  Funções auxiliares
// ============================================================================

const char* nomeModo() {
  return (modo == AUTOMATICO) ? "AUTO  " : "MANUAL";
}

// Escreve uma linha com o estado completo do sistema
void imprimirEstado() {
  Serial.print(F("Modo: "));        Serial.print(nomeModo());
  Serial.print(F(" | Nivel: "));    Serial.print(nivelAtual);
  Serial.print(F(" | LDR: "));      Serial.print(tensaoLDR, 2);
  Serial.print(F(" V | Movimento: "));
  Serial.print(movimento ? F("SIM") : F("NAO"));
  Serial.print(F(" | Brilho: "));   Serial.print(PERCENTAGEM[nivelAtual]);
  Serial.println(F(" %"));
}

// Trata um botão do comando IR
void tratarComando(uint8_t cmd) {
  if (EM(cmd, IR_MODO)) {
    // Alterna o modo. Ao passar para manual, parte do nível atual
    // para os LEDs não mudarem de repente.
    if (modo == AUTOMATICO) {
      modo = MANUAL;
      nivelManual = nivelAuto;
    } else {
      modo = AUTOMATICO;
    }
    Serial.print(F(">> Modo alterado para "));
    Serial.println(nomeModo());
    return;
  }

  // Converte o botão num nível (0..3); 255 = botão sem nível associado
  uint8_t nivel = 255;
  if      (EM(cmd, IR_0)) nivel = 0;
  else if (EM(cmd, IR_1)) nivel = 1;
  else if (EM(cmd, IR_2)) nivel = 2;
  else if (EM(cmd, IR_3)) nivel = 3;

  if (nivel == 255) {
    Serial.print(F(">> Botao IR sem funcao, codigo 0x"));
    Serial.println(cmd, HEX);
    return;
  }

  if (modo == MANUAL) {
    nivelManual = nivel;
    Serial.print(F(">> Nivel manual: "));
    Serial.print(PERCENTAGEM[nivel]);
    Serial.println(F(" %"));
  } else {
    Serial.println(F(">> Em modo AUTO; carregue em " NOME_TECLA_MODO
                     " para passar a MANUAL"));
  }
}

// ============================================================================
//  Tarefa 1 — Atuação (período 20 ms)
//  Lê o comando IR e aplica o nível escolhido aos LEDs por PWM.
// ============================================================================
void tarefaAtuacao() {
  if (IrReceiver.decode()) {
    bool repeticao = false;
#ifdef IRDATA_FLAGS_IS_REPEAT
    // Com a tecla carregada, o comando real repete o código; ignora as
    // repetições para não alternar o modo várias vezes seguidas.
    repeticao = IrReceiver.decodedIRData.flags & IRDATA_FLAGS_IS_REPEAT;
#endif
    if (!repeticao) {
      tratarComando(IrReceiver.decodedIRData.command);
    }
    IrReceiver.resume();               // prepara a receção do próximo código
  }

  nivelAtual = (modo == AUTOMATICO) ? nivelAuto : nivelManual;

  // Percentagem -> duty cycle de 0 a 255
  uint8_t duty = (uint16_t)PERCENTAGEM[nivelAtual] * 255 / 100;
  for (uint8_t i = 0; i < N_LEDS; i++) {
    analogWrite(PINS_LED[i], duty);
  }
}

// ============================================================================
//  Tarefa 2 — Sensores (período 100 ms)
//  Lê o LDR e o PIR e calcula o nível do modo automático.
// ============================================================================
void tarefaSensores() {
  // --- LDR: leitura de 0..1023 convertida para volts ---
  tensaoLDR = analogRead(PIN_LDR) * 5.0 / 1023.0;

  uint8_t nivelLuz;
#if LDR_LIGADO_AO_5V
  if      (tensaoLDR > V_DIA)   nivelLuz = 0;   // dia (tensão alta)
  else if (tensaoLDR > V_NOITE) nivelLuz = 1;   // crepúsculo
  else                          nivelLuz = 2;   // noite (tensão baixa)
#else
  if      (tensaoLDR < V_DIA)   nivelLuz = 0;   // dia (tensão baixa)
  else if (tensaoLDR < V_NOITE) nivelLuz = 1;   // crepúsculo
  else                          nivelLuz = 2;   // noite (tensão alta)
#endif
  bool noite = (nivelLuz == 2);

  // --- PIR: presença com tempo de retenção ---
  if (digitalRead(PIN_PIR) == HIGH) {
    movimento = true;
    ultimoMovimento = millis();
  } else if (movimento && millis() - ultimoMovimento >= TEMPO_PRESENCA_MS) {
    movimento = false;
  }

  // À noite, com presença, a iluminação sobe para 100%
  nivelAuto = (noite && movimento) ? NIVEL_MAX : nivelLuz;

  // De 10 em 10 execuções (1 s) escreve o estado no monitor série
  if (++contadorLog >= 10) {
    contadorLog = 0;
    imprimirEstado();
  }
}

// ============================================================================
//  setup / loop
// ============================================================================
void setup() {
  Serial.begin(9600);

  pinMode(PIN_PIR, INPUT);
  for (uint8_t i = 0; i < N_LEDS; i++) {
    pinMode(PINS_LED[i], OUTPUT);
  }

  IrReceiver.begin(PIN_IR);

  Serial.println(F("=== Sistema A - Iluminacao publica inteligente ==="));
  Serial.println(F(NOME_TECLA_MODO ": alterna AUTO/MANUAL | 0-3: nivel manual"));
}

void loop() {
  // Escalonador cíclico: corre cada tarefa quando o seu período expira.
  unsigned long agora = millis();
  for (uint8_t i = 0; i < N_TAREFAS; i++) {
    if (agora - tarefas[i].ultimaExec >= tarefas[i].periodo) {
      // Soma o período (em vez de "= agora") para manter a cadência fixa
      tarefas[i].ultimaExec += tarefas[i].periodo;
      tarefas[i].funcao();
    }
  }
}
