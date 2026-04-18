#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ArduinoJson.h>

// --- Configuration ---
const char* AP_SSID = "Bot_Network";
const char* AP_PASS = "12345678"; // Must be at least 8 characters

// --- Motor Pins ---
#define ENA 5  // D1
#define IN1 4  // D2
#define IN2 0  // D3
#define IN3 2  // D4
#define IN4 14 // D5
#define ENB 12 // D6

#define SPEED 255 // 0-255 PWM

ESP8266WebServer server(80);

// ==========================================
// Embedded HTML/CSS/JS (Advanced UI)
// ==========================================
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no">
    <title>Telemetry Dashboard</title>
    <style>
        :root {
            --bg: #09090b;
            --surface: #18181b;
            --primary: #0ea5e9; /* Neon Cyan */
            --danger: #ef4444;  /* Neon Red */
            --text: #f4f4f5;
            --glow: 0 0 15px rgba(14, 165, 233, 0.4);
        }
        body {
            background: var(--bg);
            color: var(--text);
            font-family: system-ui, -apple-system, sans-serif;
            display: flex;
            flex-direction: column;
            align-items: center;
            justify-content: center;
            height: 100vh;
            margin: 0;
            user-select: none;
            -webkit-user-select: none;
            overflow: hidden;
        }

        /* --- Header & Status --- */
        .header { text-align: center; margin-bottom: 2rem; }
        .header h1 { 
            font-size: 1.5rem; letter-spacing: 4px; margin: 0; 
            text-transform: uppercase; color: #fff; 
            text-shadow: var(--glow); 
        }
        .status { 
            display: inline-flex; align-items: center; gap: 8px; 
            margin-top: 8px; padding: 6px 14px; 
            background: rgba(255,255,255,0.05); 
            border-radius: 20px; border: 1px solid rgba(255,255,255,0.1); 
            font-size: 0.75rem; letter-spacing: 1px; color: #10b981; 
            text-transform: uppercase; font-weight: 600;
        }
        .dot { 
            width: 8px; height: 8px; background: #10b981; 
            border-radius: 50%; box-shadow: 0 0 8px #10b981; 
            animation: blink 2s infinite; 
        }
        .dot.error { background: var(--danger); box-shadow: 0 0 8px var(--danger); animation: none; }
        @keyframes blink { 0%, 100% { opacity: 1; } 50% { opacity: 0.3; } }

        /* --- Gamepad --- */
        .gamepad {
            display: grid;
            grid-template-columns: repeat(3, 75px);
            grid-template-rows: repeat(3, 75px);
            gap: 12px;
            background: var(--surface);
            padding: 24px;
            border-radius: 50%;
            box-shadow: inset 0 4px 10px rgba(255,255,255,0.05), 0 20px 40px rgba(0,0,0,0.6);
            border: 1px solid rgba(255,255,255,0.05);
        }
        .btn {
            background: #27272a;
            border: none;
            border-radius: 16px;
            color: #71717a;
            display: flex;
            align-items: center;
            justify-content: center;
            cursor: pointer;
            transition: all 0.1s cubic-bezier(0.4, 0, 0.2, 1);
            box-shadow: 0 6px 0 #121214, 0 8px 15px rgba(0,0,0,0.4);
            touch-action: manipulation;
        }
        .btn svg { width: 32px; height: 32px; fill: none; stroke: currentColor; stroke-width: 2.5; stroke-linecap: round; stroke-linejoin: round; }
        
        /* 3D Push Effect & Glowing */
        .btn:active, .btn.active {
            transform: translateY(6px);
            box-shadow: 0 0 0 #121214, 0 0 20px var(--primary);
            color: var(--primary);
            background: #27272a;
        }
        .btn.stop { border-radius: 50%; }
        .btn.stop svg { width: 24px; height: 24px; fill: currentColor; stroke: none; }
        .btn.stop:active, .btn.stop.active {
            box-shadow: 0 0 0 #121214, 0 0 25px var(--danger);
            color: var(--danger);
        }

        /* Directional Shapes */
        .up { grid-column: 2; grid-row: 1; border-radius: 24px 24px 8px 8px; }
        .down { grid-column: 2; grid-row: 3; border-radius: 8px 8px 24px 24px; }
        .left { grid-column: 1; grid-row: 2; border-radius: 24px 8px 8px 24px; }
        .right { grid-column: 3; grid-row: 2; border-radius: 8px 24px 24px 8px; }
        .stop { grid-column: 2; grid-row: 2; }

        /* --- Terminal Console --- */
        .terminal {
            margin-top: 2.5rem; width: 280px;
            background: #000; border-radius: 8px;
            border: 1px solid #333; padding: 12px;
            font-family: ui-monospace, SFMono-Regular, Menlo, Monaco, Consolas, monospace;
            font-size: 0.75rem; color: #10b981;
            display: flex; flex-direction: column; gap: 6px;
            box-shadow: inset 0 0 10px rgba(0,0,0,0.8);
        }
        .log-line { display: flex; justify-content: space-between; border-bottom: 1px dashed #222; padding-bottom: 4px; }
        .log-line:last-child { border-bottom: none; padding-bottom: 0; }
        .timestamp { color: #52525b; }
        .cmd-text { color: var(--text); }
        .text-err { color: var(--danger); }
    </style>
</head>
<body>

    <div class="header">
        <h1>Telemetry</h1>
        <div class="status" id="status-badge">
            <div class="dot" id="status-dot"></div>
            <span id="status-text">LINK ACTIVE</span>
        </div>
    </div>

    <div class="gamepad">
        <button class="btn up" data-cmd="forward">
            <svg viewBox="0 0 24 24"><path d="M18 15l-6-6-6 6"/></svg>
        </button>
        <button class="btn left" data-cmd="left">
            <svg viewBox="0 0 24 24"><path d="M15 19l-7-7 7-7"/></svg>
        </button>
        <button class="btn stop" data-cmd="stop">
            <svg viewBox="0 0 24 24"><rect x="6" y="6" width="12" height="12" rx="2"/></svg>
        </button>
        <button class="btn right" data-cmd="right">
            <svg viewBox="0 0 24 24"><path d="M9 5l7 7-7 7"/></svg>
        </button>
        <button class="btn down" data-cmd="backward">
            <svg viewBox="0 0 24 24"><path d="M6 9l6 6 6-6"/></svg>
        </button>
    </div>

    <div class="terminal" id="terminal">
        <div class="log-line">
            <span class="timestamp">SYS</span>
            <span class="cmd-text">INIT_SEQUENCE_COMPLETE</span>
        </div>
        <div class="log-line">
            <span class="timestamp">API</span>
            <span class="cmd-text" id="last-cmd">AWAITING_INPUT</span>
        </div>
    </div>

    <script>
        const lastCmdEl = document.getElementById('last-cmd');
        const statusText = document.getElementById('status-text');
        const statusDot = document.getElementById('status-dot');
        let currentCommand = null;

        function updateLog(msg, isError = false) {
            lastCmdEl.innerText = msg;
            if (isError) {
                lastCmdEl.className = 'cmd-text text-err';
                statusText.innerText = 'LINK OFFLINE';
                statusText.style.color = '#ef4444';
                statusDot.classList.add('error');
            } else {
                lastCmdEl.className = 'cmd-text';
                statusText.innerText = 'LINK ACTIVE';
                statusText.style.color = '#10b981';
                statusDot.classList.remove('error');
            }
        }

        async function sendCommand(cmd, btnElement) {
            if (cmd === currentCommand) return;
            currentCommand = cmd;
            
            // Visual feedback toggle
            document.querySelectorAll('.btn').forEach(b => b.classList.remove('active'));
            if (cmd !== 'stop' && btnElement) btnElement.classList.add('active');

            try {
                const response = await fetch('/api/control', {
                    method: 'POST',
                    headers: { 'Content-Type': 'application/json' },
                    body: JSON.stringify({ command: cmd })
                });
                
                const data = await response.json();
                updateLog(`EXEC: [${data.action.toUpperCase()}]`);
            } catch (err) {
                updateLog(`ERR: CONNECTION_LOST`, true);
                currentCommand = null;
            }
        }

        document.querySelectorAll('.btn').forEach(btn => {
            const cmd = btn.getAttribute('data-cmd');
            
            // Mouse
            btn.addEventListener('mousedown', () => sendCommand(cmd, btn));
            btn.addEventListener('mouseup', () => sendCommand('stop', null));
            btn.addEventListener('mouseleave', () => sendCommand('stop', null));
            
            // Touch
            btn.addEventListener('touchstart', (e) => { e.preventDefault(); sendCommand(cmd, btn); });
            btn.addEventListener('touchend', (e) => { e.preventDefault(); sendCommand('stop', null); });
        });
    </script>
</body>
</html>
)rawliteral";


// ==========================================
// Motor Control Logic
// ==========================================
void stopMotors() {
    digitalWrite(IN1, LOW); digitalWrite(IN2, LOW);
    digitalWrite(IN3, LOW); digitalWrite(IN4, LOW);
    analogWrite(ENA, 0); analogWrite(ENB, 0);
}

void moveForward() {
    digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
    digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
    analogWrite(ENA, SPEED); analogWrite(ENB, SPEED);
}

void moveBackward() {
    digitalWrite(IN1, LOW); digitalWrite(IN2, HIGH);
    digitalWrite(IN3, LOW); digitalWrite(IN4, HIGH);
    analogWrite(ENA, SPEED); analogWrite(ENB, SPEED);
}

void turnLeft() {
    digitalWrite(IN1, LOW); digitalWrite(IN2, HIGH); // Left backward
    digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW); // Right forward
    analogWrite(ENA, SPEED); analogWrite(ENB, SPEED);
}

void turnRight() {
    digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW); // Left forward
    digitalWrite(IN3, LOW); digitalWrite(IN4, HIGH); // Right backward
    analogWrite(ENA, SPEED); analogWrite(ENB, SPEED);
}


// ==========================================
// Web Server Route Handlers
// ==========================================
void handleRoot() {
    server.send(200, "text/html", index_html);
}

// The Structured JSON API Endpoint
void handleControl() {
    if (server.method() != HTTP_POST) {
        server.send(405, "text/plain", "Method Not Allowed");
        return;
    }

    String body = server.arg("plain");
    StaticJsonDocument<200> doc;
    DeserializationError error = deserializeJson(doc, body);

    if (error) {
        server.send(400, "application/json", "{\"status\":\"error\", \"message\":\"Invalid JSON\"}");
        return;
    }

    const char* command = doc["command"];
    String responseMsg = "ok";

    if (strcmp(command, "forward") == 0) {
        moveForward();
    } else if (strcmp(command, "backward") == 0) {
        moveBackward();
    } else if (strcmp(command, "left") == 0) {
        turnLeft();
    } else if (strcmp(command, "right") == 0) {
        turnRight();
    } else if (strcmp(command, "stop") == 0) {
        stopMotors();
    } else {
        stopMotors();
        responseMsg = "unknown_command";
    }

    // Send JSON response back
    String jsonResponse;
    StaticJsonDocument<200> responseDoc;
    responseDoc["status"] = responseMsg;
    responseDoc["action"] = command;
    serializeJson(responseDoc, jsonResponse);
    
    server.send(200, "application/json", jsonResponse);
}

// ==========================================
// Setup and Loop
// ==========================================
void setup() {
    Serial.begin(115200);

    // Initialize Motor Pins
    pinMode(ENA, OUTPUT); pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
    pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT); pinMode(ENB, OUTPUT);
    stopMotors();

    // Setup Soft AP
    Serial.println("\nSetting up Access Point...");
    WiFi.mode(WIFI_AP);
    WiFi.softAP(AP_SSID, AP_PASS);
    
    Serial.print("AP IP address: ");
    Serial.println(WiFi.softAPIP()); // Usually 192.168.4.1

    // Setup Routes
    server.on("/", HTTP_GET, handleRoot);
    server.on("/api/control", HTTP_POST, handleControl);

    // Start Server
    server.begin();
    Serial.println("HTTP server started");
}

void loop() {
    server.handleClient();
}
