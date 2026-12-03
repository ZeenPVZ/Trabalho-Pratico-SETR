# Smart Mobility - SETR

Projeto prático da unidade curricular **Sistemas Embebidos em Tempo Real (SETR)**, da licenciatura em Engenharia de Sistemas Informáticos. O objetivo é desenvolver quatro sistemas embebidos para mobilidade urbana inteligente, usando Arduino e simulação em Wokwi ou Tinkercad.

## Estado atual

- **Pasta Circuito A:** contém atualmente um sketch igual ao da pasta Circuito B. Usa DHT11, LCD 16x2, potenciómetro, botões e buzzer. Este código ainda não implementa a iluminação pública do Sistema A.
- **Sistema B - Condições de circulação:** existe código Arduino para Arduino Uno. Usa DHT11, LCD 16x2, potenciómetro de contraste, três botões e buzzer. Os limiares são ajustáveis e guardados na EEPROM. O estado é NORMAL, ATENCAO, ALERTA ou ERRO; quando temperatura e humidade ultrapassam os limiares críticos, o LCD e o buzzer piscam. O programa envia leituras e limiares pela porta série em linhas `DADOS;...` para integração com um dashboard, mas o dashboard externo ainda não está incluído.
- **Sistema C - Segurança nas passadeiras:** por iniciar; ligações a definir com a implementação.
- **Sistema D - Estacionamento inteligente:** por iniciar; ligações a definir com a implementação.

## Organização

```text
Circuito A/
  Circuito_A/
    Circuito_A.ino               # atualmente igual ao sketch do Sistema B
Circuito B/
  Circuito_B/
    Circuito_B.ino               # código Arduino do Sistema B
```

## Ligações

### Circuito A - sketch atual

O ficheiro atual da pasta A é igual ao sketch do Sistema B. Por isso, as ligações abaixo descrevem o hardware desse código, não a iluminação pública prevista para o Sistema A.

| Componente | Ligação |
|---|---|
| LCD 16x2 | VSS -> GND, VDD -> 5V, RS -> 12, RW -> GND, E -> 11, D4 -> 5, D5 -> 4, D6 -> 3, D7 -> 2, A -> resistência 220 Ω -> 5V, K -> GND |
| Potenciómetro 10 kΩ | Pernas das pontas -> 5V e GND; perna do meio -> V0 do LCD |
| DHT11 (módulo de 3 pinos) | DATA -> pino 7, VCC -> 5V, GND -> GND |
| Buzzer | Positivo -> pino 8, negativo -> GND |
| Botão MENU | Uma perna -> pino 9; outra -> GND |
| Botão + | Uma perna -> pino 10; outra -> GND |
| Botão - | Uma perna -> pino 6; outra -> GND |

### Circuito B - Monitorização das condições de circulação

| Componente | Ligação |
|---|---|
| LCD 16x2 | VSS -> GND, VDD -> 5V, RS -> 12, RW -> GND, E -> 11, D4 -> 5, D5 -> 4, D6 -> 3, D7 -> 2, A -> resistência 220 Ω -> 5V, K -> GND |
| Potenciómetro 10 kΩ | Pernas das pontas -> 5V e GND; perna do meio -> V0 do LCD |
| DHT11 (módulo de 3 pinos) | DATA -> pino 7, VCC -> 5V, GND -> GND |
| Buzzer | Positivo -> pino 8, negativo -> GND |
| Botão MENU | Uma perna -> pino 9; outra -> GND |
| Botão + | Uma perna -> pino 10; outra -> GND |
| Botão - | Uma perna -> pino 6; outra -> GND |

Os botões usam `INPUT_PULLUP`, por isso ficam normalmente em HIGH e são lidos como premidos quando ligados a GND. As ligações também estão descritas nos comentários dos respetivos ficheiros `.ino`.

## Como executar

### Sketch na pasta Circuito A

Abra `Circuito A/Circuito_A/Circuito_A.ino` na Arduino IDE e selecione Arduino Uno. Como o ficheiro é atualmente igual ao do Sistema B, precisa das bibliotecas **DHT sensor library** e **Adafruit Unified Sensor**; LiquidCrystal e EEPROM já vêm com o ambiente Arduino. O Monitor Série funciona a **9600 baud**. Este sketch não corresponde ao Sistema A de iluminação pública.

### Sistema B - Arduino Uno

Abra `Circuito B/Circuito_B/Circuito_B.ino` na Arduino IDE e selecione Arduino Uno. Além das bibliotecas LiquidCrystal e EEPROM, incluídas no ambiente Arduino, instale **DHT sensor library** e **Adafruit Unified Sensor**. O Monitor Série funciona a **9600 baud**. O sketch está configurado para DHT11; altere `TIPO_DHT` no código se usar um DHT22.

## Requisitos do trabalho

O enunciado pede os quatro sistemas seguintes:

- **A - Iluminação pública inteligente:** LDR, deteção de presença, controlo automático e manual por IR e indicação do estado no Monitor Série.
- **B - Monitorização das condições de circulação:** temperatura e humidade, estados normal/atenção/alerta, LCD, buzzer, ajuste dos limiares e valores no Monitor Série.
- **C - Segurança nas passadeiras:** LEDs de sinalização, deteção de veículos e peões, botão de prevenção e aviso sonoro.
- **D - Estacionamento inteligente:** teclado 4x4 e PIN guardado na EEPROM, barreira com servo, sensor ultrassónico e contagem de lugares de 0 a 8.

## Distribuição dos requisitos adicionais

- **Sistema A - Multitasking:** uma tarefa lê os sensores e outra trata do comando IR e atualiza o PWM dos LEDs.
- **Sistema B - Dashboard IoT:** temperatura e humidade são enviadas para visualização remota. O sketch envia dados série no formato `DADOS;...`; o dashboard externo ainda não está incluído.
- **Sistema C - Interrupções:** o botão do peão pode ser tratado por uma ISR para ativar o aviso da passadeira.
- **Sistema D - Análise de desempenho:** comparar duas versões não bloqueantes da verificação do teclado e do PIN.

Esta é a distribuição proposta para os quatro sistemas. A pasta A ainda contém uma cópia do sketch B, pelo que a implementação de multitasking para a iluminação pública continua pendente.

## Relatório e entrega

O relatório Smart Mobility deve incluir capa, índice, introdução, análise e arquitetura HW/SW, implementação, testes e resultados, conclusão e referências. Deve também incluir ligações para os vídeos dos quatro sistemas. O enunciado indica entrega em PDF no Moodle até **30 de dezembro de 2026**, com o nome `TP_SETR_NNNN_NNNN.pdf` (substituir `NNNN` pelos números de aluno).

## Grupo

- **Elementos:** [nomes e números de aluno]
- **Curso:** Engenharia de Sistemas Informáticos
- **Unidade curricular:** Sistemas Embebidos em Tempo Real
- **Ano letivo:** [indicar]
