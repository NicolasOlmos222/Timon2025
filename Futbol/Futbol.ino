#include <WiFi.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>

// --- Definición de Pines de Control de Motor (Puente H) ---
// Motor Izquierdo (M1)
const int IN1 = 13;
const int IN2 = 12;
const int ENA = 25; // Pin PWM para velocidad izquierda

// Motor Derecho (M2)
const int IN3 = 14;
const int IN4 = 27;
const int ENB = 26; // Pin PWM para velocidad derecha

// Configuración PWM (para control de velocidad)
const int freq = 5000;      // Frecuencia PWM (5 kHz)
const int resolution = 8;   // Resolución de 8 bits (valores de 0 a 255)
const int motorL_channel = 0; // Canal PWM para motor izquierdo
const int motorR_channel = 1; // Canal PWM para motor derecho

// --- Configuración del Punto de Acceso (AP) ---
const char* ssid = "RobotFutbol_PROA2";
const char* password = "contraseña123";


const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
    <title>Control Futbol Robot</title>
    <meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=0">
    
    <meta name="screen-orientation" content="landscape"> 
    
    <style>
        body {
            font-family: Arial, sans-serif;
            margin: 0;
            display: flex;
            flex-direction: column;
            align-items: center;
            /* Usar 100% de la altura visible, crucial para el modo paisaje */
            justify-content: space-around;
            height: 100vh; 
            width: 100vw;
            background-color: #222;
            color: white;
            touch-action: none; /* Evita el scroll y zoom en la interfaz táctil */
            box-sizing: border-box;
        }
        
        /* Regla CSS para sugerir orientación (a menudo más efectiva que la meta tag) */
        @media (orientation: portrait) {
            .orientation-msg { display: block !important; }
            .container, h1, .status { display: none !important; }
        }
        @media (orientation: landscape) {
            .orientation-msg { display: none !important; }
            .container, h1, .status { display: flex; } /* Vuelve a mostrar */
        }

        h1 {
            color: #4CAF50;
            margin: 10px;
            font-size: 1.5em; /* Ajuste para pantalla horizontal */
        }
        .container {
            /* En modo horizontal, queremos que los joysticks se separen */
            flex-direction: row; 
            justify-content: space-evenly;
            align-items: center;
            width: 100%;
            /* Usar un porcentaje para dejar espacio al encabezado/estado */
            height: 70%; 
            max-width: 950px; 
            padding: 0 10px;
        }
        .joystick-area {
            position: relative;
            /* Se hace más pequeño para caber en la altura de la pantalla horizontal */
            width: 150px; 
            height: 150px;
            border: 2px solid #555;
            border-radius: 50%;
            background: #333;
            box-shadow: 0 0 10px rgba(0, 0, 0, 0.5);
            margin: 5px; /* Margen reducido */
        }
        .joystick-handle {
            position: absolute;
            width: 50px; 
            height: 50px;
            background: #4CAF50;
            border-radius: 50%;
            transform: translate(-50%, -50%);
            top: 50%;
            left: 50%;
            box-shadow: 0 0 5px rgba(0, 0, 0, 0.8);
        }
        .label {
            text-align: center;
            margin-top: 5px;
            font-size: 1em;
        }
        .status {
            margin-top: 10px;
            font-size: 0.8em;
            color: #aaa;
            /* Se asegura de que se muestre en línea */
            display: flex;
            flex-direction: row;
            gap: 15px;
        }
        .orientation-msg {
            /* Estilo para el mensaje de error de orientación */
            position: fixed;
            top: 0;
            left: 0;
            width: 100vw;
            height: 100vh;
            background-color: #f00;
            color: white;
            display: none; /* Se oculta por defecto y se muestra en portrait */
            align-items: center;
            justify-content: center;
            font-size: 1.5em;
            text-align: center;
            padding: 20px;
            z-index: 1000;
        }
    </style>
</head>
<body>
    
    <div class="orientation-msg">
        GIRA EL TELÉFONO<br>
        Esta interfaz está diseñada para modo horizontal.
    </div>

    <h1>Control PROA TEC</h1>
    <div class="container">
        <div>
            <div id="joystickL" class="joystick-area">
                <div id="handleL" class="joystick-handle"></div>
            </div>
            <div class="label">Rueda Izquierda</div>
        </div>

        <div>
            <div id="joystickR" class="joystick-area">
                <div id="handleR" class="joystick-handle"></div>
            </div>
            <div class="label">Rueda Derecha</div>
        </div>
    </div>
    
    <div class="status">
        Comando: <span id="lastCommand">L=0, R=0</span> | Estado: <span id="statusText">Listo</span>
    </div>

    <script>
        // ... (Tu código JavaScript aquí, sin cambios) ...
        // El JS del joystick funciona igual, solo se mueve dentro del nuevo bloque HTML
        
        // === Configuración de Parámetros ===
        const MAX_SPEED = 255; 
        const UPDATE_INTERVAL = 100;
        
        // === Variables Globales ===
        let speedL = 0; 
        let speedR = 0; 
        let isTouchingL = false;
        let isTouchingR = false;
        
        const clamp = (num, min, max) => Math.max(min, Math.min(num, max));

        function setupJoystick(areaId, handleId, isLeft) {
            const area = document.getElementById(areaId);
            const handle = document.getElementById(handleId);
            const rect = area.getBoundingClientRect();
            const centerX = rect.width / 2;
            const centerY = rect.height / 2;
            const maxRadius = rect.width / 2;
            
            handle.style.left = centerX + 'px';
            handle.style.top = centerY + 'px';


            const updateHandle = (x, y) => {
                const distance = Math.sqrt(x * x + y * y);
                const angle = Math.atan2(y, x);
                const clampedDistance = clamp(distance, 0, maxRadius);
                
                const finalX = Math.cos(angle) * clampedDistance;
                const finalY = Math.sin(angle) * clampedDistance;
                
                // Mover el handle (el -30px es la mitad del ancho/alto del handle, 60px)
                handle.style.transform = `translate(${finalX - 30}px, ${finalY - 30}px)`;

                let newSpeed = -Math.round((finalY / maxRadius) * MAX_SPEED);
                
                if (clampedDistance < maxRadius * 0.1) {
                    newSpeed = 0;
                }

                if (isLeft) {
                    speedL = newSpeed;
                } else {
                    speedR = newSpeed;
                }
            };

            const onMove = (event) => {
                event.preventDefault(); 
                const touch = Array.from(event.touches).find(t => t.target.closest('.joystick-area') === area);
                if (!touch) return; 
                
                const x = touch.clientX - rect.left - centerX;
                const y = touch.clientY - rect.top - centerY;
                updateHandle(x, y);
            };

            const onEnd = () => {
                if (isLeft) {
                    isTouchingL = false;
                    speedL = 0;
                } else {
                    isTouchingR = false;
                    speedR = 0;
                }
                handle.style.transform = 'translate(-50%, -50%)'; 
                document.removeEventListener('touchmove', onMove);
                document.removeEventListener('touchend', onEnd);
                document.removeEventListener('touchcancel', onEnd);
            };
            
            const onStart = (event) => {
                event.preventDefault(); 
                if (isLeft) {
                    isTouchingL = true;
                } else {
                    isTouchingR = true;
                }
                const touch = event.touches[0];
                const x = touch.clientX - rect.left - centerX;
                const y = touch.clientY - rect.top - centerY;
                updateHandle(x, y);

                document.addEventListener('touchmove', onMove, {passive: false});
                document.addEventListener('touchend', onEnd);
                document.addEventListener('touchcancel', onEnd);
            };

            area.addEventListener('touchstart', onStart, {passive: false});
        }

        setupJoystick('joystickL', 'handleL', true);
        setupJoystick('joystickR', 'handleR', false);


        function sendCommand() {
            const url = `/control?L=${speedL}&R=${speedR}`;
            
            fetch(url, {method: 'GET', keepalive: true})
                .then(response => {
                    document.getElementById('lastCommand').innerText = `L=${speedL}, R=${speedR}`;
                    document.getElementById('statusText').innerText = 'OK';
                })
                .catch(error => {
                    document.getElementById('statusText').innerText = 'ERROR de Conexión';
                    console.error('Error al enviar comando:', error);
                });
        }

        setInterval(sendCommand, UPDATE_INTERVAL);
    </script>
</body>
</html>
)rawliteral";


AsyncWebServer server(80); // Ahora el servidor se inicializa correctamente

// ... (El resto de las funciones C++ y setup/loop permanecen sin cambios) ...

/**
 * @brief Controla la dirección y velocidad de un motor.
 * ...
 */
void controlMotor(int speed, int direction, int IN1_pin, int IN2_pin, int channel) {
    // Asegura que la velocidad esté dentro del rango 0-255
    speed = abs(speed);
    if (speed > 255) speed = 255;

    // Configura la dirección
    if (direction == 1) { // Adelante (Se asume que HIGH, LOW es adelante. Verifica si es al revés)
        // Nota: Si avanza hacia atrás, intercambia HIGH y LOW aquí.
        digitalWrite(IN1_pin, LOW); 
        digitalWrite(IN2_pin, HIGH);
    } else if (direction == -1) { // Atrás
        digitalWrite(IN1_pin, HIGH);
        digitalWrite(IN2_pin, LOW);
    } else { // Detener
        digitalWrite(IN1_pin, LOW);
        digitalWrite(IN2_pin, LOW);
    }

    // Aplica la velocidad (PWM)
    ledcWrite(channel, speed);
}

// ... (El resto del código moverRobot, setup y loop es igual) ...

void moverRobot(int speedL, int speedR) {
    int dirL = 0;
    int dirR = 0;
    int absSpeedL = abs(speedL);
    int absSpeedR = abs(speedR);

    // Motor Izquierdo 
    if (speedL > 0) dirL = 1;      
    else if (speedL < 0) dirL = -1; 
    
    controlMotor(absSpeedL, dirL, IN1, IN2, motorL_channel);

    // Motor Derecho
    if (speedR > 0) dirR = 1;      
    else if (speedR < 0) dirR = -1; 
    
    controlMotor(absSpeedR, dirR, IN3, IN4, motorR_channel);
}


void setup() {
    Serial.begin(115200);

    // 1. Configuración de Pines como Salidas
    pinMode(IN1, OUTPUT);
    pinMode(IN2, OUTPUT);
    pinMode(IN3, OUTPUT);
    pinMode(IN4, OUTPUT);
    pinMode(ENA, OUTPUT); // Pin PWM
    pinMode(ENB, OUTPUT); // Pin PWM
    
    // Inicializar motores detenidos (pines de dirección)
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, LOW);
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, LOW);

    // 2. Configuración de PWM (Específico de ESP32)
    ledcSetup(motorL_channel, freq, resolution);
    ledcAttachPin(ENA, motorL_channel); 
    ledcWrite(motorL_channel, 0); 
    
    ledcSetup(motorR_channel, freq, resolution);
    ledcAttachPin(ENB, motorR_channel); 
    ledcWrite(motorR_channel, 0); 

    // 3. Iniciar Punto de Acceso (AP)
    Serial.print("Configurando AP...");
    WiFi.softAP(ssid, password);
    Serial.println("OK");
    Serial.print("IP del AP: ");
    Serial.println(WiFi.softAPIP()); 

    // 4. Configurar Web Server Handlers
    server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
        request->send_P(200, "text/html", index_html);
    });

    server.on("/control", HTTP_GET, [](AsyncWebServerRequest *request){
        int speedL = 0;
        int speedR = 0;

        if (request->hasParam("L")) {
            speedL = request->getParam("L")->value().toInt();
        }

        if (request->hasParam("R")) {
            speedR = request->getParam("R")->value().toInt();
        }

        moverRobot(speedL, speedR);

        request->send(200, "text/plain", "OK");
    });

    server.begin();
    Serial.println("Servidor web iniciado.");
}

void loop() {
    // El servidor asíncrono hace el trabajo
}