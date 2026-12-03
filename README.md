# Smart Mobility - SETR

Projeto prático da unidade curricular **Sistemas Embebidos em Tempo Real (SETR)**, da licenciatura em Engenharia de Sistemas Informáticos. O objetivo é desenvolver quatro sistemas embebidos para mobilidade urbana inteligente, usando Arduino e simulação em Wokwi ou Tinkercad.

## Estado atual

- **Sistema A - Iluminação pública:** existe um diagrama Wokwi com LDR, PIR, recetor IR, comando remoto e três LEDs. A tabela de ligações está abaixo. **Atenção:** o ficheiro `Circuito A/Circuito_A/sketch/sketch.ino` contém atualmente código do Sistema B (DHT, LCD e botões), que não corresponde a este diagrama.
- **Sistema B - Condições de circulação:** existe código Arduino para Arduino Uno. Usa DHT11, LCD 16x2, potenciómetro de contraste, três botões e buzzer. Os limiares são ajustáveis e guardados na EEPROM. O estado é NORMAL, ATENCAO, ALERTA ou ERRO; quando temperatura e humidade ultrapassam os limiares críticos, o LCD e o buzzer piscam. O programa envia leituras e limiares pela porta série em linhas `DADOS;...` para integração com um dashboard, mas o dashboard externo ainda não está incluído.
- **Sistema C - Segurança nas passadeiras:** por iniciar; ligações a definir com a implementação.
- **Sistema D - Estacionamento inteligente:** por iniciar; ligações a definir com a implementação.

## Organização

```text
Circuito A/
  Circuito_A/
    diagram.json                 # montagem Wokwi do Sistema A
    libraries.txt                # bibliotecas Wokwi
    wokwi-project.txt            # ligação para o projeto Wokwi
    sketch/sketch.ino            # atualmente contém código do Sistema B
Circuito B/
  Circuito_B/
    Circuito_B.ino               # código Arduino do Sistema B
```

## Ligações

### Circuito A - Iluminação pública (diagrama Wokwi)

| Componente | Ligação |
|---|---|
| Módulo LDR | VCC -> 5V, GND -> GND, AO -> A0 (DO não utilizado) |
| Sensor PIR | VCC -> 5V, GND -> GND, OUT -> pino 2 |
| Recetor IR | VCC -> 5V, GND -> GND, DAT -> pino 7 |
| LED 1 | Pino 5 -> resistência 220 Ω -> ânodo; cátodo -> GND |
| LED 2 | Pino 6 -> resistência 220 Ω -> ânodo; cátodo -> GND |
| LED 3 | Pino 9 -> resistência 220 Ω -> ânodo; cátodo -> GND |
| Comando IR Wokwi | Componente virtual, comunica com o recetor IR; sem ligação elétrica |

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

### Sistema A - Wokwi

Abra `Circuito A/Circuito_A/wokwi-project.txt` para aceder à simulação. Para abrir os ficheiros locais no Wokwi, importe a pasta `Circuito A/Circuito_A`. A biblioteca IRremote é necessária. Antes de executar, corrija a divergência entre o diagrama A e o `sketch.ino` indicado acima.

### Sistema B - Arduino Uno

Abra `Circuito B/Circuito_B/Circuito_B.ino` na Arduino IDE e selecione Arduino Uno. Além das bibliotecas LiquidCrystal e EEPROM, incluídas no ambiente Arduino, instale **DHT sensor library** e **Adafruit Unified Sensor**. O Monitor Série funciona a **9600 baud**. O sketch está configurado para DHT11; altere `TIPO_DHT` no código se usar um DHT22.

## Requisitos do trabalho

O enunciado pede os quatro sistemas seguintes:

- **A - Iluminação pública inteligente:** LDR, deteção de presença, controlo automático e manual por IR e indicação do estado no Monitor Série.
- **B - Monitorização das condições de circulação:** temperatura e humidade, estados normal/atenção/alerta, LCD, buzzer, ajuste dos limiares e valores no Monitor Série.
- **C - Segurança nas passadeiras:** LEDs de sinalização, deteção de veículos e peões, botão de prevenção e aviso sonoro.
- **D - Estacionamento inteligente:** teclado 4x4 e PIN guardado na EEPROM, barreira com servo, sensor ultrassónico e contagem de lugares de 0 a 8.

Cada sistema deve incluir um requisito adicional: interrupções, IoT Dashboard, multitasking ou análise de desempenho. O Sistema B fornece dados série para integração com um IoT Dashboard. Os requisitos adicionais dos restantes sistemas devem ser definidos e documentados com a implementação.

## Relatório e entrega

O relatório Smart Mobility deve incluir capa, índice, introdução, análise e arquitetura HW/SW, implementação, testes e resultados, conclusão e referências. Deve também incluir ligações para os vídeos dos quatro sistemas. O enunciado indica entrega em PDF no Moodle até **30 de dezembro de 2026**, com o nome `TP_SETR_NNNN_NNNN.pdf` (substituir `NNNN` pelos números de aluno).

## Grupo

- **Elementos:** [nomes e números de aluno]
- **Curso:** Engenharia de Sistemas Informáticos
- **Unidade curricular:** Sistemas Embebidos em Tempo Real
- **Ano letivo:** [indicar]
