# STM32 — Cronômetro, voltímetro e alarme de tensão

Projeto final da disciplina **ESTI013-17 — Sistemas Microprocessados**, da Universidade Federal do ABC (UFABC), referente ao quadrimestre 2026.Q3.

O projeto consiste no desenvolvimento de um sistema embarcado em uma placa Blue Pill (STM32F103C8T6), utilizando um shield multifuncional para monitorar uma tensão analógica, exibir um cronômetro e sinalizar situações de sobretensão por meio de LEDs, display e buzzer. A comunicação USART1 em loopback é responsável por transportar as mensagens de ativação e desativação do alarme.

## Funcionalidades previstas

| Modo | Condição | Display | LEDs | Buzzer |
| --- | --- | --- | --- | --- |
| Padrão | Nenhum botão acionado e sem alarme | `8.8.8.8.` piscando | D1 → D2 → D3 → D4 | Desligado |
| Cronômetro | A1 pressionado | `M.SS.d` (minutos, segundos e décimos) | D1 piscando | Desligado |
| Voltímetro | A2 pressionado | `V.ddd` (volts com três casas decimais) | D2 piscando | Desligado |
| Alarme | Recebimento de `Erro` pela UART | `Erro` | D1 a D4 piscando simultaneamente | Intermitente |

- O cronômetro e a aquisição analógica iniciam automaticamente após o reset e continuam funcionando em todos os modos.
- O botão A3 zera o cronômetro por interrupção externa.
- Ao soltar A1 ou A2, o sistema retorna ao modo padrão, salvo quando o alarme está ativo.
- O alarme tem prioridade sobre os demais modos e, ao receber `-00-`, o sistema volta ao comportamento normal correspondente aos botões.

## Requisitos de temporização

| Operação | Intervalo |
| --- | --- |
| Cronômetro | 100 ms |
| Amostragem ADC | 250 ms (4 Hz) |
| LEDs | 150 ms ligados / 150 ms desligados |
| Display no modo padrão | 500 ms ligado / 500 ms desligado |
| Buzzer no modo alarme | 300 ms ligado / 300 ms desligado |

## Hardware e ferramentas

- Blue Pill com microcontrolador STM32F103C8T6 (ARM Cortex-M3).
- Shield multifuncional com display de quatro dígitos de sete segmentos, LEDs D1–D4, botões A1–A3, potenciômetro e buzzer.
- Programador ST-Link e conexões SWD.
- Jumpers para interligação dos componentes e loopback da UART.
- STM32CubeIDE, STM32CubeMX, compilador ARM GCC e biblioteca STM32 HAL (STM32Cube FW_F1 V1.8.7 na configuração fornecida).

## Pinagem

| Pino | Função |
| --- | --- |
| PA0 | ADC1_IN0 — entrada analógica |
| PA1 | Botão A1 — cronômetro |
| PA2 | Botão A2 — voltímetro |
| PA3 | Botão A3 — reset via EXTI3 (borda de descida) |
| PA9 | USART1_TX |
| PA10 | USART1_RX |
| PA13 | SWDIO |
| PA14 | SWCLK |
| PB6 | Display — RCLK (latch) |
| PB9 | Display — SCLK (clock) |
| PB10 | Display — SDATA (dados) |
| PB5, PB12–PB15 | Saídas digitais disponíveis para LEDs e buzzer |

**Atenção:** a associação individual dos LEDs e do buzzer aos pinos PB5 e PB12–PB15 deve ser confirmada no shield utilizado. Conecte os GNDs em comum e mantenha a entrada PA0 entre 0 V e a tensão de referência do ADC (nominalmente 3,3 V). Faça a montagem com a alimentação desligada e verifique a compatibilidade elétrica do shield.

## Arquitetura do firmware

O firmware é organizado em um superloop não bloqueante, complementado por interrupções e callbacks da HAL. A máquina de estados controla a interface visual e sonora, enquanto o SysTick mantém a referência temporal do cronômetro e dispara as conversões do ADC.

```mermaid
flowchart TD
    P[Potenciômetro - PA0] --> A[ADC1 - 4 Hz]
    A --> V[Conversão para milivolts]
    V --> C{Tensão acima de 2500 mV?}
    C -->|Sim| E[Enviar Erro]
    C -->|Não| N[Enviar -00-]
    E --> TX[USART1 TX - PA9]
    N --> TX
    TX -->|Loopback físico| RX[USART1 RX - PA10]
    RX --> F[Máquina de estados]
    S[SysTick - cronômetro] --> F
    B[Botões A1 e A2] --> F
    R[Botão A3 - EXTI] --> S
    F --> D[Display multiplexado]
    F --> L[LEDs]
    F --> Z[Buzzer]
```

### Monitoramento de tensão

O ADC de 12 bits fornece valores entre 0 e 4095. A conversão nominal utilizada no código-base é:

```c
int mVolt = val_adc * 3300 / 4095;
```

O valor convertido é armazenado nos dígitos de `ValAdc[]`. Quando a medição supera 2500 mV, o firmware deve transmitir `Erro`. Quando a condição de sobretensão termina, deve transmitir `-00-`. Para exatamente 2500 mV, a decisão proposta é considerar ausência de sobretensão, pois o enunciado exige que o limite seja ultrapassado.

### Comunicação serial (USART1)

- Baud rate: 115200.
- Formato: 8N1 (8 bits de dados, sem paridade, 1 stop bit).
- Mensagens: quatro bytes ASCII, sem terminador nulo.
- Loopback: conectar fisicamente PA9 (TX) a PA10 (RX).
- `BufOUT[]`: buffer de transmissão.
- `BufIN[]`: buffer de recepção.
- `STR_BUFF()`: macro que copia a mensagem para o buffer de saída.

| Mensagem | Significado |
| --- | --- |
| `Erro` | Ativar alarme |
| `-00-` | Desativar alarme |

O alarme deve ser alterado **após o recebimento da mensagem UART**, e não diretamente pela leitura do ADC. A recepção por interrupção deve ser rearmada após cada mensagem completa. O buffer de transmissão não deve ser sobrescrito enquanto uma transmissão estiver em andamento.

### Display e interrupções

O driver fornecido utiliza registradores de deslocamento 74HC595 e multiplexação dos quatro dígitos. `DspHex[]` contém os valores a serem exibidos e `ptoDec` define os pontos decimais ativos. A função `mostrar_no_display()` deve ser chamada periodicamente, aproximadamente a cada 7 ms, independentemente do modo atual.

As interrupções EXTI3, ADC1 e USART1 tratam, respectivamente, o acionamento de A3, a conclusão da conversão analógica e a comunicação serial. A rotina SysTick mantém a contagem de tempo. O código principal deve consumir a flag de reset do cronômetro de forma segura.

## Estrutura do material fornecido

```text
.
├── final_26.ioc                 # Configuração STM32CubeMX
├── Inc/
│   ├── main.h                   # Macros, constantes e interfaces
│   └── funcoes_SPI_display.h    # Interface do driver de display
├── Src/
│   ├── main.c                   # Firmware, inicialização e callbacks
│   ├── stm32f1xx_it.c            # Rotinas de interrupção
│   └── funcoes_SPI_display.c    # Driver e multiplexação do display
└── Trabalho_SuP_2026_Q3.pdf       # Enunciado oficial
```

## Como executar

### Compilar o firmware

Depois de executar `./setup.sh` pela primeira vez, basta rodar este comando na pasta que contém o `Makefile`, tanto no Fedora quanto no terminal Ubuntu do WSL 2:

```bash
make
```

O Wokwi carrega o firmware de `build/ProjetoFinalFinal.elf`. Após editar o código, salve, rode `make` novamente e reinicie a simulação. A mensagem `Nothing to be done for 'all'` indica que o firmware já está atualizado.

### Bancada virtual no Fedora e no Windows

Este checkout já inclui o firmware em `Core/`, as bibliotecas em `Drivers/`, o Makefile e o circuito em `diagram.json`. Para simular, abra a raiz que contém `wokwi.toml`. O primeiro build baixa a toolchain e gera `build/ProjetoFinalFinal.elf`.

**Fedora.** Instale as dependências e execute o setup na raiz do projeto:

```bash
sudo dnf install make curl tar xz coreutils
./setup.sh
```

**Windows 10 ou 11 com WSL 2.** Instale o VS Code no Windows com a extensão **WSL**. Se precisar habilitar o WSL, execute `wsl --install -d Ubuntu` no PowerShell como administrador, reinicie e conclua a configuração do Ubuntu. No terminal Ubuntu, execute os comandos abaixo. Clonar dentro do WSL preserva as permissões de execução dos arquivos. [Instalação do WSL](https://learn.microsoft.com/windows/wsl/install)

```bash
sudo apt update
sudo apt install git make curl tar xz-utils coreutils
git clone https://github.com/TheMissenoOne/ProjetoFinalSistemasMicroprocessados.git
cd ProjetoFinalSistemasMicroprocessados
./setup.sh
```

Se já tiver uma cópia com os arquivos da bancada, abra essa pasta e execute `bash setup.sh`.

**Iniciar a simulação.** Execute `code .` na raiz do projeto. No Windows, confirme que a janela do VS Code indica **WSL: Ubuntu**. Instale a extensão **Wokwi for VS Code** na janela do projeto e ative sua licença com **Wokwi: Request a new License**. Execute **Wokwi: Start Simulator** na paleta de comandos. Com o firmware atual, o primeiro teste é observar os quatro dígitos e pontos alternarem entre acesos e apagados a cada 500 ms. [Guia do Wokwi](https://docs.wokwi.com/vscode/getting-started)

**Depurar.** Na paleta, execute **Wokwi: Start Simulator and Wait for Debugger**. Em um terminal Fedora ou Ubuntu/WSL, na mesma pasta, execute:

```bash
.tools/arm-gnu-toolchain-14.3.rel1-$(uname -m)-arm-none-eabi/bin/arm-none-eabi-gdb build/ProjetoFinalFinal.elf
```

```gdb
target remote localhost:3333
break main
continue
```

**Analisar sinais.** Ao parar a simulação, abra `signals.vcd` com `gtkwave signals.vcd`. Para instalar o visualizador, use `sudo dnf install gtkwave` no Fedora ou `sudo apt install gtkwave` no Ubuntu com suporte gráfico WSLg. Os canais D0–D7 registram, na ordem, TX, RX, latch, clock e dados do display, LED D1, buzzer e botão A3. TX e RX compartilham o mesmo sinal pelo jumper de loopback. [Captura VCD no Wokwi](https://docs.wokwi.com/vscode/project-config)

Na bancada, D1–D4 usam PB12–PB15 e o buzzer usa PB5, todos ativos em nível baixo. Essa associação ainda precisa ser confirmada no shield físico. O piezo virtual pode emitir apenas um clique com nível constante. A conversão do ADC por interrupção precisa de validação no simulador.

### Placa física com STM32CubeIDE

1. Instale o STM32CubeIDE e o pacote STM32CubeF1. Abra `final_26.ioc` no configurador e gere o projeto para STM32CubeIDE (caso necessário, importe o `.ioc` em um novo projeto STM32).
2. Confirme o dispositivo STM32F103C8Tx, ADC1 em PA0, USART1 em PA9/PA10, GPIOs e interrupções ADC1_2, EXTI3 e USART1. A configuração fornecida prevê clock de 72 MHz com HSE; confirme o oscilador da placa.
3. Integre cuidadosamente os arquivos fornecidos em `Core/Src/` e `Core/Inc/`, preservando as inicializações geradas e as seções `USER CODE`. O ZIP não contém um projeto CubeIDE completo nem todos os arquivos HAL e de startup.
4. Implemente as funcionalidades pendentes descritas abaixo e compile o projeto com **Project → Build Project**.
5. Com o circuito desligado, conecte o shield e o jumper PA9–PA10. Conecte o ST-Link aos sinais SWDIO, SWCLK, GND e referência de tensão conforme o programador utilizado.
6. Alimente a placa de forma adequada e utilize **Run** ou **Debug** para gravar o firmware. Execute os testes de aceitação.

## Estado da implementação

O material inicial fornecido pelo professor contém inicialização dos periféricos, contagem do cronômetro via SysTick, disparo periódico do ADC, conversão para milivolts, driver de display, buffers UART e tratamento inicial da interrupção de A3. Ainda há trechos incompletos que precisam ser implementados e testados.

- [ ] Implementar máquina de estados e tratamento dos botões A1/A2.
- [ ] Consumir a flag de A3 e zerar o cronômetro.
- [ ] Implementar sequências temporizadas de LEDs, display e buzzer.
- [ ] Implementar comparação da tensão e transmissão UART sem sobrescrever o buffer ocupado.
- [ ] Completar o callback de recepção e o controle de alarme.
- [x] A varredura em `Core/Src/main.c` testa o intervalo decorrido e atualiza o timestamp após cada chamada ao display.
- [ ] Verificar pinagem física, compilar e validar todos os modos na placa.

## Testes de aceitação

| Teste | Resultado esperado |
| --- | --- |
| Reset da placa | Display e LEDs iniciam o modo padrão |
| Manter A1 pressionado | Cronômetro crescente e D1 piscando |
| Manter A2 pressionado | Tensão atualizada a 4 Hz e D2 piscando |
| Soltar A1/A2 | Retorno ao modo padrão sem alarme |
| Pressionar A3 | Cronômetro zerado, inclusive em outros modos |
| Elevar a tensão acima de 2,5 V | Recebimento de `Erro`, LEDs simultâneos e buzzer intermitente |
| Reduzir a tensão abaixo de 2,5 V | Recebimento de `-00-` e recuperação da operação normal |
| Remover o jumper UART antes do teste de alarme | Sem recepção de `Erro`, o alarme não deve ser ativado diretamente pelo ADC |
| Alternar modos durante a contagem | Cronômetro e aquisição analógica continuam funcionando |

## Entrega acadêmica

O trabalho deverá ser demonstrado presencialmente em laboratório. A pasta `Src` do projeto deverá ser compactada e enviada por e-mail, conforme o enunciado. A avaliação considera funcionamento, clareza do código, participação e presença nas atividades de laboratório.

**Disciplina:** ESTI013-17 — Sistemas Microprocessados (UFABC, 2026.Q3).  
**Docentes:** João Ranhel e Germán Santos.  
**Referência:** `Trabalho_SuP_2026_Q3.pdf` e código-base disponibilizado na disciplina.
