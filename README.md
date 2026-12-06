<table>
  <tr>
    <td width="50%">
      <img src="https://github.com/user-attachments/assets/d77b7640-9f8e-4672-8ec5-c5aa73cc6e17" width="100%" />
    </td>
    <td width="50%">
      <img src="https://github.com/user-attachments/assets/dd2f98f8-9399-4448-8a21-a3c891fb2409" width="100%" />
    </td>
  </tr>
</table>


# Filtro de Tambor Rotativo Automatizado

## 1. Sobre o projeto

Este repositório reúne o desenvolvimento e a implementação do sistema mecânico, eletrônico e de automação de um **protótipo funcional de filtro de tambor rotativo**, desenvolvido no âmbito de uma Iniciação Científica na Universidade Federal de Minas Gerais (UFMG).

Link para vídeo de apresentação do trabalho, considerado como um dos projetos de Relevâncias Acadêmicas 2026 da UFMG:
    https://www.youtube.com/watch?v=wZS_R0WxBXA

O equipamento foi concebido para promover a separação sólido-líquido de carvão magnético após sua aplicação na adsorção de petróleo disperso em água. O projeto integra a construção de uma estrutura mecânica própria à implementação de um sistema embarcado baseado em Arduino, responsável pelo controle operacional, monitoramento de variáveis e disponibilização de informações em tempo real.

A automação foi desenvolvida para permitir maior controle sobre as condições de operação do equipamento, reunindo funcionalidades de acionamento, instrumentação, monitoramento e registro de dados operacionais.

## 2. Objetivos do desenvolvimento

- Construir um protótipo funcional de filtro de tambor rotativo para separação sólido-líquido.
- Implementar o controle eletrônico dos principais componentes de acionamento.
- Desenvolver mecanismos de monitoramento da rotação do tambor e da vazão de saída.
- Automatizar o controle do nível de líquido por meio de sensores de nível e acionamento de bomba.
- Calcular e disponibilizar parâmetros operacionais relevantes ao funcionamento do equipamento.
- Desenvolver uma interface local para visualização dos dados de operação e do histórico acumulado.

## 3. Arquitetura do sistema

O protótipo foi desenvolvido a partir da integração de três subsistemas principais.

### 3.1. Estrutura mecânica

Construção de uma estrutura própria para o filtro de tambor rotativo, concebida para viabilizar a operação do equipamento e a separação do material adsorvente da fase líquida.

A estrutura constitui a base física para a integração dos componentes de acionamento, sensoriamento e controle eletrônico.

### 3.2. Sistema eletrônico e de acionamento

Integração dos componentes eletrônicos responsáveis pela operação do protótipo, incluindo:

- **Arduino Mega:** unidade central de processamento e controle.
- **Motor elétrico:** acionamento do tambor, com ajuste de velocidade por sinal PWM.
- **Bomba:** controle do bombeamento de líquido.
- **Sensor infravermelho:** detecção da passagem de referência para estimativa da rotação do tambor.
- **Sensor de vazão:** contabilização de pulsos para estimativa do volume de líquido escoado.
- **Chaves boia:** monitoramento dos níveis mínimo e máximo de líquido.
- **Potenciômetros:** ajuste manual da velocidade do motor e do acionamento da bomba.
- **LEDs indicadores:** sinalização dos modos de operação e das condições de nível.
- **Displays:** apresentação dos dados operacionais e históricos.

### 3.3. Sistema de controle e monitoramento

O firmware foi desenvolvido em C++ para Arduino, integrando a leitura dos sensores, o controle dos atuadores, os cálculos operacionais e a atualização das interfaces de visualização.

A lógica de controle foi organizada para acompanhar continuamente as condições de funcionamento do equipamento e atualizar os parâmetros monitorados conforme as leituras dos sensores.

## 4. Funcionalidades implementadas

### 4.1. Controle de velocidade do tambor

O acionamento do motor é realizado por meio de sinal PWM, com ajuste a partir de um potenciômetro. A rotação é monitorada por sensor infravermelho, permitindo estimar a velocidade em rotações por minuto (RPM) a partir do intervalo entre detecções sucessivas.

O sistema também contabiliza os ciclos de operação e calcula a rotação média durante a operação atual e ao longo do histórico registrado.

### 4.2. Controle de nível e bombeamento

O controle da bomba utiliza duas chaves boia, responsáveis pela identificação das condições de nível mínimo e máximo.

No modo automático, a lógica de acionamento mantém o bombeamento associado aos limites definidos pelos sensores, ligando a bomba quando o nível máximo é atingido e interrompendo seu funcionamento quando o nível mínimo é alcançado.

Também foi implementado um modo manual, no qual o acionamento da bomba pode ser ajustado por potenciômetro, respeitando as condições de nível previstas na lógica de controle.

A transição entre os modos manual e automático é acompanhada por indicadores luminosos.

### 4.3. Monitoramento da vazão e do volume

A leitura do sensor de vazão é realizada por interrupção, permitindo contabilizar os pulsos gerados durante a operação.

A partir do fator de calibração configurado no firmware, o sistema estima a vazão e acumula o volume processado. Os valores são disponibilizados para acompanhamento durante a operação e para consulta posterior no histórico do equipamento.

### 4.4. Cálculo dos parâmetros operacionais

O firmware calcula parâmetros relacionados ao movimento do tambor e às condições de filtração, incluindo:

- Rotação instantânea e rotação média (RPM).
- Velocidade angular.
- Tempo de ciclo.
- Tempo estimado de filtração.
- Tempo estimado de secagem.
- Ângulo de imersão.
- Número de ciclos de operação.
- Tempo total de operação.
- Vazão e volume acumulado.

Os cálculos de tempo de filtração, tempo de secagem e ângulo de imersão consideram a rotação monitorada e as condições de nível identificadas pelas chaves boia.

### 4.5. Interface de monitoramento

Foram integrados dois displays LCD de 20 × 4 caracteres, com comunicação I²C, e um display de sete segmentos para a indicação numérica da rotação.

As telas LCD apresentam diferentes conjuntos de informações, organizados para facilitar o acompanhamento da operação:

- **Monitoramento operacional:** tempo de operação, volume coletado, vazão e RPM.
- **Parâmetros do processo:** tempo de ciclo, tempo de filtração, tempo de secagem e velocidade angular.
- **Parâmetros complementares:** área de filtração, ângulo de imersão, ciclos e RPM médio.
- **Histórico:** tempo acumulado de operação, volume acumulado, ciclos e rotação média histórica.

A navegação entre as telas é realizada por botões e interruptores físicos, com atualização periódica das informações.

### 4.6. Armazenamento de dados

Foi implementado o armazenamento de informações históricas na memória EEPROM do microcontrolador, permitindo preservar os registros acumulados entre reinicializações do equipamento.

Os dados históricos são salvos periodicamente, em intervalos configurados de sete minutos, e incluem volume acumulado, tempo de operação, número de ciclos e rotação média.

## 5. Tecnologias e bibliotecas

| Tecnologia                  | Aplicação                                           |
| --------------------------- | --------------------------------------------------- |
| C++ para Arduino            | Desenvolvimento do firmware e da lógica de controle |
| Arduino Mega                | Processamento e integração dos subsistemas          |
| PWM                         | Controle do acionamento do motor e da bomba         |
| Interrupções                | Contagem dos pulsos do sensor de vazão              |
| Sensoriamento infravermelho | Estimativa da rotação do tambor                     |
| Chaves boia                 | Monitoramento dos níveis de líquido                 |
| Comunicação I²C             | Comunicação com os displays LCD                     |
| EEPROM                      | Persistência dos dados históricos                   |

Bibliotecas utilizadas no firmware:

- `SevSeg.h`: controle do display de sete segmentos.
- `EEPROM.h`: leitura e gravação de dados na memória EEPROM.
- `Wire.h`: comunicação I²C.
- `LiquidCrystal_PCF8574.h`: controle dos displays LCD com interface PCF8574.

## 6. Configuração do hardware

O firmware utiliza o seguinte mapeamento de pinos no Arduino Mega:

| Componente                            | Pino(s) |
| ------------------------------------- | ------- |
| Sensor de vazão                       | 18      |
| Sensor infravermelho                  | A0      |
| Potenciômetro do motor                | A3      |
| Potenciômetro da bomba                | A1      |
| PWM do motor                          | 9       |
| PWM da bomba                          | 8       |
| Chave boia de nível mínimo            | 10      |
| Chave boia de nível máximo            | 11      |
| LCD superior — endereço I²C           | 0x21    |
| LCD inferior — endereço I²C           | 0x27    |
| Display de sete segmentos — dígitos   | 34 e 35 |
| Display de sete segmentos — segmentos | 26 a 33 |

Os LEDs indicadores e os controles físicos dos displays utilizam pinos digitais adicionais, conforme definido no firmware.

**Observação:** o mapeamento corresponde à configuração implementada no código. A montagem física deve ser conferida com o esquema elétrico efetivamente utilizado no protótipo.

## 7. Resultados e perspectivas

O desenvolvimento resultou em um protótipo funcional de filtro de tambor rotativo automatizado, com integração entre estrutura mecânica, acionamento, sensoriamento e interface de monitoramento.

Os testes realizados demonstraram a viabilidade operacional do equipamento para a separação do carvão magnético da solução após o processo de adsorção. A implementação do sistema embarcado permitiu acompanhar variáveis operacionais, controlar o bombeamento e disponibilizar informações durante o funcionamento.

Como perspectivas de continuidade, destacam-se:

- Avaliação quantitativa da eficiência de separação sólido-líquido.
- Otimização das condições de operação e dos parâmetros de controle.
- Calibração e validação metrológica dos sensores.
- Aprimoramento da aquisição e do registro de dados.
- Avaliação do desempenho do equipamento em diferentes condições de alimentação e operação.

## 8. Contexto acadêmico

Projeto desenvolvido no âmbito de Iniciação Científica no Departamento de Engenharia Química da UFMG (DEQ - UFMG), integrando experimentação, desenvolvimento de hardware e programação de sistemas embarcados em uma aplicação de engenharia química e ambiental.

O trabalho relaciona a valorização de resíduos sólidos urbanos à produção de materiais adsorventes e ao desenvolvimento de uma alternativa tecnológica para o tratamento de água contaminada por petróleo.

---

**Escopo deste repositório:** documentação e implementação referentes à construção, integração eletrônica e automação do protótipo de filtro de tambor rotativo.
