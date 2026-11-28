/* ============================================================================
 * RILEVATORE DI FUMO / NEBBIA A OSCURAMENTO — ARDUINO UNO R3 (FASE 4)
 * Laser KP-0008 / KY-008 + LDR (cammino ottico 15 cm) + Doppio Bip Semplificato
 * ============================================================================ */

/* Imposta a 1 per Monitor Seriale diagnostico, a 0 per Plotter Seriale */
#define TEST_MODE       1

/* --- Mappatura Pin --- */
const uint8_t PIN_LASER = 7;    // Pin S modulo laser
const uint8_t PIN_LDR   = A0;   // Nodo centrale partitore LDR + 10 kOhm
const uint8_t PIN_BUZZ  = 8;    // Buzzer
const uint8_t PIN_LED   = 13;   // LED rosso con resistenza 220 Ohm

/* --- Parametri di Calibrazione e Soglia --- */
const float SOGLIA_FATTORE = 0.80f;  // Allarme sotto l'80% del riferimento
const uint8_t CAMPIONI_CAL = 50;     // Letture calibrazione in aria pulita
const uint8_t CAMPIONI_RUN = 10;     // Media durante il funzionamento

int rif_pulito   = 0;
int rif_ambiente = 0;

/* Lettura mediata su N campioni */
int mediaADC(uint8_t n_campioni) {
  long somma = 0;
  for (uint8_t i = 0; i < n_campioni; i++) {
    somma += analogRead(PIN_LDR);
    delay(2);
  }
  return (int)(somma / n_campioni);
}

/* ============================================================================
 * FUNZIONE ALLARME ACUSTICO SEMPLIFICATA (Non bloccante)
 * Ciclo totale = 1050 ms:
 *   0..50 ms   -> Bip 1 (800 Hz)
 *  50..85 ms   -> Pausa breve (35 ms)
 *  85..145 ms  -> Bip 2 (1000 Hz)
 * 145..1050 ms -> Silenzio prima di ripetere
 * ============================================================================ */
void gestisciAllarmeAcustico(bool attivo) {
  static unsigned long t_inizio = 0;

  if (!attivo) {
    noTone(PIN_BUZZ);
    t_inizio = 0;
    return;
  }

  if (t_inizio == 0) t_inizio = millis();
  unsigned long t = (millis() - t_inizio) % 1050;

  if (t < 50) {
    tone(PIN_BUZZ, 800);       // Primo bip grave e morbido
  } else if (t < 85) {
    noTone(PIN_BUZZ);          // Pausa breve (35 ms)
  } else if (t < 145) {
    tone(PIN_BUZZ, 1000);      // Secondo bip standard
  } else {
    noTone(PIN_BUZZ);          // Pausa tra i doppi bip
  }
}

void setup() {
  pinMode(PIN_LASER, OUTPUT);
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_BUZZ, OUTPUT);

  digitalWrite(PIN_LASER, LOW);
  digitalWrite(PIN_LED, LOW);
  noTone(PIN_BUZZ);

  Serial.begin(9600);
  while (!Serial) { ; }

  /* 1. Lettura luce ambiente a laser spento */
  delay(200);
  rif_ambiente = mediaADC(20);

  /* 2. Accensione laser e calibrazione in aria pulita */
  digitalWrite(PIN_LASER, HIGH);
  delay(300);
  rif_pulito = mediaADC(CAMPIONI_CAL);

  /* Bip breve di conferma calibrazione */
  tone(PIN_BUZZ, 1000, 50);

#if TEST_MODE
  Serial.println(F("=== RILEVATORE OTTICO A OSCURAMENTO (ARDUINO UNO) ==="));
  Serial.print(F("Lettura Laser SPENTO (ambiente): "));
  Serial.println(rif_ambiente);
  Serial.print(F("Riferimento Aria PULITA (100%):  "));
  Serial.println(rif_pulito);
  Serial.print(F("Fattore Soglia impostato:        "));
  Serial.println(SOGLIA_FATTORE, 2);
  Serial.println(F("Invia 'r' su seriale per ricalibrare.\n"));
#endif
}

void loop() {
  /* Ricalibrazione rapida da Monitor Seriale */
  if (Serial.available() > 0) {
    char cmd = Serial.read();
    if (cmd == 'r' || cmd == 'R') {
      rif_pulito = mediaADC(CAMPIONI_CAL);
      tone(PIN_BUZZ, 1000, 50);
#if TEST_MODE
      Serial.print(F("[CAL] Nuovo riferimento aria pulita: "));
      Serial.println(rif_pulito);
#endif
    }
  }

  /* 1. Acquisizione e calcolo soglia */
  int luce = mediaADC(CAMPIONI_RUN);
  int soglia = (int)(rif_pulito * SOGLIA_FATTORE);
  float percentuale = (rif_pulito > 0) ? ((float)luce / (float)rif_pulito) * 100.0f : 0.0f;

  /* 2. Gestione allarme */
  bool fumo = (luce < soglia);
  digitalWrite(PIN_LED, fumo ? HIGH : LOW);
  gestisciAllarmeAcustico(fumo);

  /* 3. Stampa seriale */
#if TEST_MODE
  Serial.print(F("A0: "));
  Serial.print(luce);
  Serial.print(F(" | Rif: "));
  Serial.print(rif_pulito);
  Serial.print(F(" | Soglia: "));
  Serial.print(soglia);
  Serial.print(F(" | % Rif: "));
  Serial.print(percentuale, 1);
  Serial.print(F("% | Allarme: "));
  Serial.println(fumo ? F("SI") : F("NO"));
#else
  Serial.print(F("luce:"));
  Serial.print(luce);
  Serial.print(F(",soglia:"));
  Serial.println(soglia);
#endif

  delay(30);
}