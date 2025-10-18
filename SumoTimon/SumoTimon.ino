#include <IRremote.hpp>
#include <Servo.h>

//Pines
#define pin_led_aviso 12
#define pin_led_activo 13
#define pin_servo 3

#define pin_rec 2

#define pin_sizq A0
#define pin_smedizq A1
#define pin_smedder A3
#define pin_sder A2

#define pin_motorizq_EN 8
#define pin_motorder_EN 7
#define pin_motorizq_R 5
#define pin_motorizq_L 6
#define pin_motorder_R 9
#define pin_motorder_L 10

const char CODIGO_OK = 13; //OK
const int MAX_CODIGOS = 10;
unsigned long codigosGuardados[MAX_CODIGOS];
int indice = 0;
bool aprendiendo = true;

Servo servoMotor;
int pos1 = 0;
int pos2 = 90;
int pos3 = 180;

bool giro = 1;

void setup() {
  Serial.begin(9600);
  pinMode(pin_led_aviso, OUTPUT);
  pinMode(pin_led_activo, OUTPUT);
  

  pinMode(pin_sizq, INPUT);
  pinMode(pin_smedizq, INPUT);
  pinMode(pin_smedder, INPUT);
  pinMode(pin_sder, INPUT);

  pinMode(pin_motorizq_EN, OUTPUT);
  pinMode(pin_motorder_EN, OUTPUT);
  pinMode(pin_motorizq_R, OUTPUT);
  pinMode(pin_motorizq_L, OUTPUT);
  pinMode(pin_motorder_R, OUTPUT);
  pinMode(pin_motorder_L, OUTPUT);

  IrReceiver.begin(pin_rec, ENABLE_LED_FEEDBACK);
  servoMotor.attach(3);
  //Acciones preparatorias:
  ledAvisoFuncionamiento(100);
  
  while (aprendiendo){
    crearRutina();
  }
  digitalWrite(pin_led_aviso, HIGH);
  delay(5000);
  for(int i = 0; i < indice; i++){
    unsigned long comando = codigosGuardados[i];

    if (comando == 1){
            Serial.println("MOVIMIENTO 1");
            servoMotor.write(0);
            movIzquierda(300, 255);
            movParar();
          }
          else if (comando == 2){
            Serial.println("MOVIMIENTO 2");
            movAdelante(300, 255);
            movParar();
          }
          else if (comando == 3){
            Serial.println("MOVIMIENTO 3");
            servoMotor.write(180);
            movDerecha(300, 255);
            movParar();
          }
          else if (comando == 4){
            Serial.println("MOVIMIENTO 4");
            servoMotor.write(0);
            movIzquierda(550, 255);
            movParar();
          }
          else if (comando == 6){
            Serial.println("MOVIMIENTO 6");
            servoMotor.write(180);
            movDerecha(550, 255);
            movParar();
          }
          else if (comando == 7){
            Serial.println("MOVIMIENTO 7");
            servoMotor.write(0);
            movIzquierda(800, 255);
            movParar();
          }
          else if (comando == 9){
            Serial.println("MOVIMIENTO 9");
            servoMotor.write(180);
            movDerecha(800, 255);
            movParar();
          }
  }
}

void loop() {
  /*if(!digitalRead(pin_smedizq)){
    Serial.println("MEDIO IZQUIERDA");
    movAdelante(300, 255);
  }else*/ if(!digitalRead(pin_smedder)){
    Serial.println("MEDIO DERECHA");
    movAdelante2(255);
  }else if(!digitalRead(pin_sizq)){
    Serial.println("IZQUIERDA");
    servoMotor.write(0);
    movIzquierda(400, 255);
    giro = 0;
  } else if(!digitalRead(pin_sder)){
    Serial.println("DERECHA");
    servoMotor.write(180);
    movDerecha(400, 255);
    giro = 1;
  } else{
     Serial.println("NADA");
     movGiro(giro);
  }
}

unsigned long crearRutina(){
  if (aprendiendo) {
    unsigned long comando = leerIR();
    
    if (comando != 0) {
      ledAviso(1, 100);
      Serial.println(comando);
      if (comando == CODIGO_OK) {
        aprendiendo = false;
        Serial.println(F("\nProceso de aprendizaje finalizado."));
        Serial.print(F("Se guardaron "));
        Serial.print(indice);
        Serial.println(F(" codigos."));
        
        Serial.println(F("Codigos guardados:"));
        for (int i = 0; i < indice; i++) {
          Serial.print(F("Codigo ["));
          Serial.print(i);
          Serial.print(F("]: "));
          Serial.println(codigosGuardados[i], HEX);
        }
        
      } else {
        if (comando == 17){
          servoMotor.write(0);
        }
        else if (comando == 11){
          servoMotor.write(90);
        }
        else if (comando == 16){
          servoMotor.write(180);
        }
        else if (comando == 83){
        comando = 0;
        Serial.println("Prueba de mov");
        while (comando != 83){
          comando = leerIR();
          Serial.println(comando);
          if (comando == 1){
            Serial.println("MOVIMIENTO 1");
            movIzquierda(300, 255);
            movParar();
          }
          else if (comando == 2){
            Serial.println("MOVIMIENTO 2");
            movAdelante(400, 255);
            movParar();
          }
          else if (comando == 3){
            Serial.println("MOVIMIENTO 3");
            movDerecha(300, 255);
            movParar();
          }
          else if (comando == 4){
            Serial.println("MOVIMIENTO 4");
            movIzquierda(550, 255);
            movParar();
          }
          else if (comando == 6){
            Serial.println("MOVIMIENTO 6");
            movDerecha(550, 255);
            movParar();
          }
          else if (comando == 7){
            Serial.println("MOVIMIENTO 7");
            movIzquierda(800, 255);
            movParar();
          }
          else if (comando == 9){
            Serial.println("MOVIMIENTO 9");
            movDerecha(800, 255);
            movParar();
          }
        }
        }
        else if (indice < MAX_CODIGOS) {
          ledAviso(2, 200);
          codigosGuardados[indice] = comando;
          Serial.print(F("Codigo guardado en posicion "));
          Serial.print(indice);
          Serial.print(F(": "));
          Serial.println(comando, HEX);
          indice++;
        } else {
          ledAviso(1, 500);
          Serial.println(F("Advertencia: El array esta lleno. Presiona OK para terminar."));
        }
      }
    }
  }
}

void ledAviso(int pul, int t){
  for (int i = 0; i < pul; i++){
    digitalWrite(pin_led_aviso, HIGH);
    delay(t);
    digitalWrite(pin_led_aviso, LOW);
    delay(t);
  }
}

void ledAvisoFuncionamiento(int tiempo){
  for (int i = 0; i < 3;i++){
    digitalWrite(pin_led_activo , HIGH);   // poner el Pin en HIGH
    delay(tiempo);
    digitalWrite(pin_led_activo , LOW);   // poner el Pin en HIGH
    delay(tiempo); 
    digitalWrite(pin_led_aviso , HIGH);   // poner el Pin en HIGH
    delay(tiempo);
    digitalWrite(pin_led_aviso , LOW);   // poner el Pin en HIGH
    delay(tiempo); 
  }
}

unsigned long leerIR(){
  unsigned long comando = 0; // Inicializar con un valor por defecto
  
  if (IrReceiver.decode()) {
    // Evitar procesar señales repetidas y desconocidas
    if (IrReceiver.decodedIRData.protocol != UNKNOWN && !(IrReceiver.decodedIRData.flags & IRDATA_FLAGS_IS_REPEAT)) {
      comando = IrReceiver.decodedIRData.command;
    }
    
    // Habilitar la recepción de la siguiente señal
    IrReceiver.resume();
  }
  return comando;
}

void movParar(){
  digitalWrite(pin_motorizq_EN, LOW);
  digitalWrite(pin_motorder_EN, LOW);
}
void movIzquierda(int tiempo,int vel){
  digitalWrite(pin_motorizq_EN, HIGH);
  digitalWrite(pin_motorder_EN, HIGH);
  analogWrite(pin_motorizq_R, 0); // Set speed (0-255)
  analogWrite(pin_motorizq_L, vel);
  analogWrite(pin_motorder_R, vel); // Set speed (0-255)
  analogWrite(pin_motorder_L, 0);
  delay(tiempo);
}
void movDerecha(int tiempo,int vel){
  digitalWrite(pin_motorizq_EN, HIGH);
  digitalWrite(pin_motorder_EN, HIGH);
  analogWrite(pin_motorizq_R, vel); // Set speed (0-255)
  analogWrite(pin_motorizq_L, 0);
  analogWrite(pin_motorder_R, 0); // Set speed (0-255)
  analogWrite(pin_motorder_L, vel);
  delay(tiempo);
}

void movGiro(bool giro){
  digitalWrite(pin_motorizq_EN, HIGH);
  digitalWrite(pin_motorder_EN, HIGH);
  if (giro == 1){
    analogWrite(pin_motorizq_R, 250); // Set speed (0-255)
    analogWrite(pin_motorizq_L, 0);
    analogWrite(pin_motorder_R, 0); // Set speed (0-255)
    analogWrite(pin_motorder_L, 250);
  }else{
    analogWrite(pin_motorizq_R, 0); // Set speed (0-255)
    analogWrite(pin_motorizq_L, 250);
    analogWrite(pin_motorder_R, 250); // Set speed (0-255)
    analogWrite(pin_motorder_L, 0);
  }
}

void movAdelante(int tiempo,int vel){
  digitalWrite(pin_motorizq_EN, HIGH);
  digitalWrite(pin_motorder_EN, HIGH);
  analogWrite(pin_motorizq_R, vel); // Set speed (0-255)
  analogWrite(pin_motorizq_L, 0);
  analogWrite(pin_motorder_R, vel); // Set speed (0-255)
  analogWrite(pin_motorder_L, 0);
  delay(tiempo);
}
void movAdelante2(int vel){
  digitalWrite(pin_motorizq_EN, HIGH);
  digitalWrite(pin_motorder_EN, HIGH);
  analogWrite(pin_motorizq_R, vel); // Set speed (0-255)
  analogWrite(pin_motorizq_L, 0);
  analogWrite(pin_motorder_R, vel); // Set speed (0-255)
  analogWrite(pin_motorder_L, 0);
}
