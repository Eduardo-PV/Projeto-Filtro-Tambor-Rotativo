#include "SevSeg.h"
#include <EEPROM.h>
#include <Wire.h>
#include <LiquidCrystal_PCF8574.h>

#define TEMPO_SALVAR_MEMORIA_MIN 7
#define ALTURA_BOIA_MIN 2
#define ALTURA_BOIA_MAX 4.5
#define RaioCilindro 7.3

SevSeg sevseg;

LiquidCrystal_PCF8574 lcd1(0x21); // LCD de cima
LiquidCrystal_PCF8574 lcd2(0x27); // LCD de baixo

const byte pino_Botao_LCD1 = 37;
const byte pino_Interruptor_LCD1 = 38;
const byte pino_Botao_LCD2 = 36;
const byte pino_Interruptor_LCD2 = 39;

byte tela_LCD1 = 1;
byte telaExibida_LCD1 = 0;
bool estadoInterruptorAnterior_LCD1 = HIGH;

byte tela_LCD2 = 1;
byte telaExibida_LCD2 = 0;
bool estadoBotaoAnterior_LCD2 = HIGH;

unsigned long tempoDebounce_LCD2 = 0;
const unsigned long DEBOUNCE_MS_LCD2 = 50;

unsigned long tempoAtualizacaoLCD = 0;
const unsigned long INTERVALO_LCD = 500;

struct DadosParametros {
  float volumeOperacao;
  unsigned long tempoOperacao;
  int ciclos;
  float anguloImersao;
  float tempoCiclo;
  float tempoFiltracao;
  float tempoSecagem;
  float velocidadeAngular;
  float areaDeFiltracao;
  float rpmMedioOperacao;
};

DadosParametros parametros;

const byte pinoSensor = 18;
volatile unsigned long pulso;

unsigned long tempoAnterior = 0;
unsigned long tempoSalvarEEPROM = 0;
unsigned long tempoInicioArduino = 0;
unsigned long tempoHistoricoAtual = 0;
unsigned long ultimoTempoHistorico = 0;

float fatorC = 403.50;
float vazao = 0.0;

struct DadosMemoria {
  float volumeTotal_Historico;
  unsigned long tempoOperacao_Historico;
  float rpmMedio;
  int ciclo_Historico;
};

DadosMemoria memoria;

const byte Pino_PWM_Motor = 9;
const byte Pot_ControleMotor = A3;
const byte Sensor_Infravermelho = A0;

int Saida_PWM_Motor = 0;
int sinalPOT = 0;
const int limite = 500;

bool estadoAnterior = false;
bool cronometroRodando = false;

unsigned long tempoInicio = 0;
unsigned long ultimaLeitura = 0;

int RPM = 0;

const int pinoR_LED_Manual = 22, pinoG_LED_Manual = 2;
const int pinoR_LED_Automatico = 23, pinoG_LED_Automatico = 3;
const int pinoR_LED_B1 = 24, pinoG_LED_B1 = 4, pinoB_LED_B1 = 5;
const int pinoR_LED_B2 = 25, pinoG_LED_B2 = 6, pinoB_LED_B2 = 7;

const int boiaMin = 10;
const int boiaMax = 11;

int estadoAnteriorMin = -1;
int estadoAnteriorMax = -1;
int estadoAnteriorModo = -1;

int Saida_PWM_Bomba;
int Pino_PWM_Bomba = 8;

int Pot_ControleNivel = A1;

bool estadoBomba = false;
bool modoManualAtivo = false;
int referenciaPotManual = 0;
const int delta = 20;

int RPMAnterior = -1;
int nivelMinAnterior = -1;
int nivelMaxAnterior = -1;

void setup() {
  Wire.begin();

  pinMode(pino_Botao_LCD1, INPUT_PULLUP);
  pinMode(pino_Interruptor_LCD1, INPUT_PULLUP);
  pinMode(pino_Botao_LCD2, INPUT_PULLUP);
  pinMode(pino_Interruptor_LCD2, INPUT_PULLUP);

  parametros.volumeOperacao = 0;
  parametros.tempoOperacao = 0;
  parametros.ciclos = 0;
  parametros.anguloImersao = 0;
  parametros.tempoCiclo = 0;
  parametros.tempoFiltracao = 0;
  parametros.tempoSecagem = 0;
  parametros.velocidadeAngular = 0;
  parametros.areaDeFiltracao = 0;
  parametros.rpmMedioOperacao = 0;

  tempoInicioArduino = millis();
  ultimoTempoHistorico = 0;

  lcd1.begin(20, 4);
  lcd1.setBacklight(255);
  lcd1.clear();

  lcd2.begin(20, 4);
  lcd2.setBacklight(255);
  lcd2.clear();

  mostrarTela1_LCD1();
  telaExibida_LCD1 = 1;

  mostrarTela1_LCD2();
  telaExibida_LCD2 = 1;

  byte numDigits = 2;
  byte digitPins[] = {34, 35};
  byte segmentPins[] = {26, 27, 28, 29, 30, 31, 32, 33};
  bool resistorsOnSegments = false;

  sevseg.begin(COMMON_CATHODE, numDigits, digitPins, segmentPins, resistorsOnSegments);
  sevseg.setNumber(0);
  sevseg.setBrightness(90);

  pinMode(Pino_PWM_Motor, OUTPUT);

  pinMode(boiaMin, INPUT_PULLUP); 
  pinMode(boiaMax, INPUT_PULLUP);

  pinMode(Pino_PWM_Bomba, OUTPUT);

  for (int pino = 22; pino <= 25; pino++) {
    pinMode(pino, OUTPUT);
  }

  for (int pino = 2; pino <= 7; pino++) {
    pinMode(pino, OUTPUT);
  }

  carregarMemoria();

  tempoSalvarEEPROM = millis();

  pinMode(pinoSensor, INPUT_PULLUP);

  attachInterrupt(
    digitalPinToInterrupt(pinoSensor),
    contarPulso,
    RISING
  );

  referenciaPotManual = analogRead(Pot_ControleNivel);

  Serial.begin(9600);
}

void controleNivel(bool nivelMin, bool nivelMax) { // Sinal 1 -> Boia Subiu. Sinal 0 -> Boia para baixo
  if (nivelMax == true) {
    estadoBomba = true;
  }

  if (nivelMin == false) {
    estadoBomba = false;
  }

  if (estadoBomba == true) {
    analogWrite(Pino_PWM_Bomba, 255);
  } else {
    analogWrite(Pino_PWM_Bomba, 0);
  }
}

void acenderLed2(int LED_R, int LED_G, bool vermelho, int verde) {
  digitalWrite(LED_R, vermelho);
  analogWrite(LED_G, verde);
}

void acenderLed3(int LED_R, int LED_G, int LED_B, bool vermelho, int verde, int azul) {
  digitalWrite(LED_R, vermelho);
  analogWrite(LED_G, verde);
  analogWrite(LED_B, azul);
}

void contarPulso() {
  pulso++;
}

void carregarMemoria() {
  EEPROM.get(0, memoria);

  if (isnan(memoria.volumeTotal_Historico) ||
      memoria.volumeTotal_Historico < 0 ||
      isnan(memoria.rpmMedio) ||
      memoria.rpmMedio < 0) {
    memoria = {};
  }
}

void salvarMemoria() {
  EEPROM.put(0, memoria);
}

void limparMemoria() {
  memoria = {};
  salvarMemoria();
}

void calculosParametros(bool boiaMIN, bool boiaMAX, int RPM) {
  if (RPM <= 0) { // Situacao "impossivel"
    parametros.anguloImersao = 0;
    parametros.velocidadeAngular = 0.0;
    parametros.tempoFiltracao = 0.0;
    parametros.tempoCiclo = 0.0;
    parametros.tempoSecagem = 0.0;
    return;
  }

  float h = 0.0;

  if (boiaMIN == true && boiaMAX == false) {
    h = (ALTURA_BOIA_MIN + ALTURA_BOIA_MAX) / 2.0;
  }
  else if (boiaMIN == true && boiaMAX == true) {
    h = ALTURA_BOIA_MAX;
  }
  else {
    h = 0.0;
  }

  float anguloRAD = 2.0 * acos(1.0 - h / RaioCilindro);

  parametros.anguloImersao = (anguloRAD * 180.0 / PI);
  parametros.velocidadeAngular = (PI * RPM) / 30.0;
  parametros.tempoCiclo = 60.0 / RPM;
  parametros.tempoFiltracao = anguloRAD / parametros.velocidadeAngular;
  parametros.tempoSecagem = parametros.tempoCiclo - parametros.tempoFiltracao;

  if (parametros.tempoSecagem < 0) {
    parametros.tempoSecagem = 0;
  }
}

void loop() {
  sevseg.refreshDisplay();

  sinalPOT = 1023 - analogRead(Pot_ControleMotor);
  Saida_PWM_Motor = map(sinalPOT, 0, 1023, 0, 255);
  analogWrite(Pino_PWM_Motor, Saida_PWM_Motor);

  int ValorSensorInfravermelho = analogRead(Sensor_Infravermelho);
  bool estadoAtual = (ValorSensorInfravermelho < limite);

  if (estadoAtual == true && estadoAnterior == false) {
    unsigned long tempoAtual = millis();

    if (!cronometroRodando) {
      tempoInicio = tempoAtual;
      cronometroRodando = true;
    }
    else {
      unsigned long duracao = tempoAtual - tempoInicio;
      float tempoSegundos = duracao / 1000.0;

      if (tempoSegundos > 0.01) {
        RPM = (int)(60.0 / tempoSegundos);
        sevseg.setNumber(RPM);
        parametros.ciclos++;
        memoria.ciclo_Historico++;
        memoria.rpmMedio = ((memoria.rpmMedio * (memoria.ciclo_Historico - 1)) + RPM) / memoria.ciclo_Historico;
        parametros.rpmMedioOperacao = ((parametros.rpmMedioOperacao * (parametros.ciclos - 1)) + RPM) / parametros.ciclos;
        tempoInicio = tempoAtual;
      }
    }

    ultimaLeitura = tempoAtual;
  }

  if (cronometroRodando && (millis() - ultimaLeitura > 12000)) {
    RPM = 0;
    cronometroRodando = false;
    sevseg.setNumber(0);
  }

  estadoAnterior = estadoAtual;

  int Sinal_Pot_ControleNivel = 1023 - analogRead(Pot_ControleNivel);
  Saida_PWM_Bomba = map(Sinal_Pot_ControleNivel, 0, 1023, 0, 255);

  bool nivelMin = digitalRead(boiaMin);
  bool nivelMax = digitalRead(boiaMax);

  bool mudouPot = abs(Sinal_Pot_ControleNivel - referenciaPotManual) > delta;

  if (!nivelMin && nivelMax) {
    analogWrite(Pino_PWM_Bomba, 0);
    estadoBomba = false;
    acenderLed3(pinoR_LED_B1, pinoG_LED_B1, pinoB_LED_B1, true, 0, 0);
    acenderLed3(pinoR_LED_B2, pinoG_LED_B2, pinoB_LED_B2, true, 0, 0);
  }

  if (mudouPot && nivelMin == 1 && nivelMax == 0) {
    modoManualAtivo = true;
  }

  if (nivelMin == 0 || nivelMax == 1) {
    modoManualAtivo = false;
    referenciaPotManual = Sinal_Pot_ControleNivel;
  }

  if (modoManualAtivo != estadoAnteriorModo) {
    if (modoManualAtivo) {
      acenderLed2(pinoR_LED_Manual, pinoG_LED_Manual, false, 10);
      acenderLed2(pinoR_LED_Automatico, pinoG_LED_Automatico, true, 0);
    } else {
      acenderLed2(pinoR_LED_Manual, pinoG_LED_Manual, true, 0);
      acenderLed2(pinoR_LED_Automatico, pinoG_LED_Automatico, false, 10);
    }

    estadoAnteriorModo = modoManualAtivo;
  }

  if (modoManualAtivo) {
    analogWrite(Pino_PWM_Bomba, Saida_PWM_Bomba);
  }
  else {
    controleNivel(nivelMin, nivelMax);
  }

  if (nivelMin != estadoAnteriorMin) {
    if (nivelMin == 0) {
      acenderLed3(pinoR_LED_B1, pinoG_LED_B1, pinoB_LED_B1, true, 17, 0);
    } else {
      acenderLed3(pinoR_LED_B1, pinoG_LED_B1, pinoB_LED_B1, false, 2, 8);
    }

    estadoAnteriorMin = nivelMin;
  }

  if (nivelMax != estadoAnteriorMax) {
    if (nivelMax == 0) {
      acenderLed3(pinoR_LED_B2, pinoG_LED_B2, pinoB_LED_B2, true, 17, 0);
    } else {
      acenderLed3(pinoR_LED_B2, pinoG_LED_B2, pinoB_LED_B2, false, 2, 8);
    }

    estadoAnteriorMax = nivelMax;
  }

  unsigned long tempoAtual = millis();

  if (tempoAtual - tempoAnterior >= 1000) {
    detachInterrupt(digitalPinToInterrupt(pinoSensor));

    vazao = (float)pulso / fatorC;
    memoria.volumeTotal_Historico += vazao;
    parametros.volumeOperacao += vazao;

    pulso = 0;
    tempoAnterior = tempoAtual;

    attachInterrupt(
      digitalPinToInterrupt(pinoSensor),
      contarPulso,
      RISING
    );
  }

  if (tempoAtual - tempoSalvarEEPROM >= (unsigned long)TEMPO_SALVAR_MEMORIA_MIN * 60000UL) {
    salvarMemoria();
    tempoSalvarEEPROM += (unsigned long)TEMPO_SALVAR_MEMORIA_MIN * 60000UL;
  }

  if (RPM != RPMAnterior ||
    nivelMin != nivelMinAnterior ||
    nivelMax != nivelMaxAnterior) {

    calculosParametros(nivelMin, nivelMax, RPM);

    RPMAnterior = RPM;
    nivelMinAnterior = nivelMin;
    nivelMaxAnterior = nivelMax;
  }

  parametros.tempoOperacao = (millis() - tempoInicioArduino) / 1000;

  tempoHistoricoAtual = parametros.tempoOperacao;

  if (tempoHistoricoAtual > ultimoTempoHistorico) {
    unsigned long diferenca = tempoHistoricoAtual - ultimoTempoHistorico;
    memoria.tempoOperacao_Historico += diferenca;
    ultimoTempoHistorico = tempoHistoricoAtual;
  }

  controlarLCD1();
  controlarLCD2();

  if (millis() - tempoAtualizacaoLCD >= INTERVALO_LCD) {
    tempoAtualizacaoLCD = millis();
    if (tela_LCD1 == 1) {
      mostrarTela1_LCD1();
    }
    else {
      mostrarTela2_LCD1();
    }
    if (digitalRead(pino_Interruptor_LCD2) == LOW) {
      mostrarTela3_LCD2();
    }
    else if (tela_LCD2 == 1) {
      mostrarTela1_LCD2();
    }
    else {
      mostrarTela2_LCD2();
    }
  }
}

void controlarLCD1() {
  bool estadoInterruptor = digitalRead(pino_Interruptor_LCD1);

  if (estadoInterruptor != estadoInterruptorAnterior_LCD1) {
    estadoInterruptor = digitalRead(pino_Interruptor_LCD1);

    if (estadoInterruptor != estadoInterruptorAnterior_LCD1) {
      estadoInterruptorAnterior_LCD1 = estadoInterruptor;

      if (estadoInterruptor == LOW) {
        tela_LCD1 = 2;
      } else {
        tela_LCD1 = 1;
      }

      telaExibida_LCD1 = 0;
    }
  }

  if (telaExibida_LCD1 != tela_LCD1) {
    if (tela_LCD1 == 1) {
      mostrarTela1_LCD1();
    }
    else if (tela_LCD1 == 2) {
      mostrarTela2_LCD1();
    }

    telaExibida_LCD1 = tela_LCD1;
  }
}

void controlarLCD2() {
  bool interruptorLigado_LCD2 =
    (digitalRead(pino_Interruptor_LCD2) == LOW);

  if (interruptorLigado_LCD2) {
    if (telaExibida_LCD2 != 3) {
      mostrarTela3_LCD2();
      telaExibida_LCD2 = 3;
    }
  }
  else {
    lerBotao_LCD2();

    if (telaExibida_LCD2 != tela_LCD2) {
      if (tela_LCD2 == 1) {
        mostrarTela1_LCD2();
      }
      else if (tela_LCD2 == 2) {
        mostrarTela2_LCD2();
      }

      telaExibida_LCD2 = tela_LCD2;
    }
  }
}

void lerBotao_LCD2() {
  bool estadoBotao = digitalRead(pino_Botao_LCD2);

  if (estadoBotao == LOW && estadoBotaoAnterior_LCD2 == HIGH) {
    if (millis() - tempoDebounce_LCD2 >= DEBOUNCE_MS_LCD2) {
      if (tela_LCD2 == 1) {
        tela_LCD2 = 2;
      } else {
        tela_LCD2 = 1;
      }

      telaExibida_LCD2 = 0;
      tempoDebounce_LCD2 = millis();
    }
  }

  estadoBotaoAnterior_LCD2 = estadoBotao;
}

void mostrarTela1_LCD1() {
  lcd1.setCursor(0, 0);
  lcd1.print("Tempo de operacao: ");
  lcd1.print(parametros.tempoOperacao);
  lcd1.print("   ");

  lcd1.setCursor(0, 1);
  lcd1.print("Volume coletado: ");
  lcd1.print(parametros.volumeOperacao, 2);
  lcd1.print("   ");

  lcd1.setCursor(0, 2);
  lcd1.print("Vazao: ");
  lcd1.print(vazao, 2);
  lcd1.print(" L/s     ");

  lcd1.setCursor(0, 3);
  lcd1.print("RPM: ");
  lcd1.print(RPM);
  lcd1.print("             ");
}

void mostrarTela2_LCD1() {
  lcd1.setCursor(0, 0);
  lcd1.print("Tempo operacao: ");
  lcd1.print(memoria.tempoOperacao_Historico);
  lcd1.print("   ");

  lcd1.setCursor(0, 1);
  lcd1.print("Volume historico: ");
  lcd1.print(memoria.volumeTotal_Historico, 2);
  lcd1.print("   ");

  lcd1.setCursor(0, 2);
  lcd1.print("Ciclos historico: ");
  lcd1.print(memoria.ciclo_Historico);
  lcd1.print("   ");

  lcd1.setCursor(0, 3);
  lcd1.print("RPM Medio: ");
  lcd1.print(memoria.rpmMedio, 1);
  lcd1.print("        ");
}

void mostrarTela1_LCD2() {
  lcd2.setCursor(0, 0);
  lcd2.print("Tempo de ciclo: ");
  lcd2.print(parametros.tempoCiclo, 2);
  lcd2.print("   ");

  lcd2.setCursor(0, 1);
  lcd2.print("Tempo filtracao: ");
  lcd2.print(parametros.tempoFiltracao, 2);
  lcd2.print("   ");

  lcd2.setCursor(0, 2);
  lcd2.print("Tempo secagem: ");
  lcd2.print(parametros.tempoSecagem, 2);
  lcd2.print("   ");

  lcd2.setCursor(0, 3);
  lcd2.print("Veloc. angular: ");
  lcd2.print(parametros.velocidadeAngular, 2);
  lcd2.print("   ");
}

void mostrarTela2_LCD2() {
  lcd2.setCursor(0, 0);
  lcd2.print("Area filtracao: ");
  lcd2.print(parametros.areaDeFiltracao, 2);
  lcd2.print("   ");

  lcd2.setCursor(0, 1);
  lcd2.print("Angulo imersao: ");
  lcd2.print(parametros.anguloImersao, 2);
  lcd2.print("   ");

  lcd2.setCursor(0, 2);
  lcd2.print("Ciclos operacao: ");
  lcd2.print(parametros.ciclos);
  lcd2.print("   ");

  lcd2.setCursor(0, 3);
  lcd2.print("RPM medio: ");
  lcd2.print(parametros.rpmMedioOperacao);
  lcd2.print("             ");
}

void mostrarTela3_LCD2() {
  lcd2.setCursor(0, 0);
  lcd2.print("Ciclos historico: ");
  lcd2.print(memoria.ciclo_Historico);
  lcd2.print("   ");

  lcd2.setCursor(0, 1);
  lcd2.print("RPM Medio: ");
  lcd2.print(memoria.rpmMedio, 1);
  lcd2.print("        ");

  lcd2.setCursor(0, 2);
  lcd2.print("Volume historico: ");
  lcd2.print(memoria.volumeTotal_Historico, 2);
  lcd2.print("   ");

  lcd2.setCursor(0, 3);
  lcd2.print("Tempo historico: ");
  lcd2.print(memoria.tempoOperacao_Historico);
  lcd2.print("   ");
}