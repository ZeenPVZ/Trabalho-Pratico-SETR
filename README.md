# Smart Mobility - SETR

Projeto prático da unidade curricular **Sistemas Embebidos em Tempo Real (SETR)**, da licenciatura em Engenharia de Sistemas Informáticos. O objetivo é desenvolver um projeto-piloto de mobilidade urbana inteligente com sistemas embebidos implementados em Arduino e demonstrados em plataforma física e/ou nos simuladores Tinkercad ou Wokwi.

## Sistemas do projeto

O trabalho prevê a implementação dos quatro sistemas seguintes:

### A — Iluminação pública inteligente

- Ajusta a iluminação com um sensor LDR, usando os níveis 0%, 30% e 60%.
- Deteta presença com um sensor PIR ou ultrassónico e, durante a noite, aumenta a iluminação para 100%.
- Permite alternar entre modo automático e manual através de recetor IR e comando remoto. No modo manual, estão disponíveis os níveis 0%, 30%, 60% e 100%.
- Apresenta no Monitor Série o modo, o nível e brilho da iluminação, a leitura do LDR e a deteção de movimento.

### B — Monitorização das condições de circulação

- Mede temperatura e humidade da via com um sensor DHT11 ou DHT22.
- Apresenta no LCD o estado da via e os valores medidos, distinguindo condições normais, de atenção e críticas segundo limiares configuráveis.
- Em condições críticas, apresenta um aviso intermitente e aciona um buzzer.
- Permite ajustar os limiares com botões e controlar o brilho do LCD com um potenciómetro.
- Apresenta no Monitor Série os valores medidos e os limiares definidos no arranque.

### C — Segurança inteligente para passadeiras

- Usa sensores para detetar veículos a aproximarem-se e peões na passadeira.
- Mantém uma faixa de LEDs com efeito de perseguição lenta; acende-a de forma contínua quando se aproxima um veículo e de forma intermitente, com aviso sonoro, quando há risco para peões.
- Inclui um botão para o peão ativar o aviso intermitente antes de atravessar.
- Apresenta no Monitor Série a presença de veículos e peões e o modo de sinalização ativo.

### D — Estacionamento inteligente

- Controla o acesso com um teclado matricial 4x4 e um PIN. O enunciado define o PIN inicial como `0000` e indica que deve ser substituído por `1234` no primeiro acesso, guardando-o na EEPROM.
- Mostra os dígitos do PIN como asteriscos num LCD. Autoriza a entrada com servo motor quando o PIN está correto e há lugares disponíveis; caso contrário, apresenta uma mensagem de acesso negado e emite um aviso sonoro.
- Usa um sensor ultrassónico para acompanhar a passagem e o fecho da barreira. A barreira fecha após 5 segundos quando a zona de passagem está livre.
- Indica num display de 7 segmentos os lugares disponíveis, começando com 8. A entrada reduz a contagem e a saída, simulada por botão, aumenta-a, sempre entre 0 e 8.

## Requisito adicional

O enunciado pede ainda um requisito adicional em cada sistema: **interrupções**, **IoT Dashboard**, **multitasking** com temporizador ou FreeRTOS, ou **análise de desempenho** entre duas versões não bloqueantes. A escolha e a distribuição pelos sistemas serão documentadas após serem definidas pelo grupo.

## Tecnologias e demonstração

- Plataforma: Arduino.
- Simulação: Tinkercad ou Wokwi.
- A demonstração deve cobrir os quatro sistemas; um deles deve ser apresentado em plataforma física com maquete. Os restantes podem ser demonstrados no simulador, com vídeos disponíveis caso sejam pedidos.

## Relatório e entrega

O relatório deve documentar a conceção, implementação e testes dos sistemas, seguindo a estrutura indicada no enunciado:

1. Capa com elementos do grupo, curso, disciplina e ano letivo.
2. Índice.
3. Introdução, enquadramento e objetivos.
4. Análise e especificação dos requisitos e da arquitetura HW/SW.
5. Implementação de hardware, software e requisito adicional.
6. Testes, resultados e ligações para os vídeos dos quatro sistemas.
7. Conclusão, limitações e melhorias possíveis.
8. Referências bibliográficas.

O enunciado indica a submissão do relatório em PDF no Moodle, com o nome `TP_SETR_NNNN_NNNN.pdf`, até **30 de dezembro de 2026**. Substitua `NNNN` pelos números de aluno pedidos.

## Grupo

Preencher quando a composição do grupo estiver definida:

- **Elementos:** [nomes e números de aluno]
- **Curso:** Engenharia de Sistemas Informáticos
- **Unidade curricular:** Sistemas Embebidos em Tempo Real
- **Ano letivo:** [indicar]

## Estado do projeto

Este README resume os requisitos do enunciado. Atualize-o à medida que a implementação avance, incluindo a organização dos ficheiros, componentes escolhidos, instruções para executar cada sistema e ligações para as simulações e demonstrações.
