#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>

ESP8266WebServer server(80);

int brilho = 0;   // 0–1023
int freq = 0;     // 0–10 Hz
bool ledState = false;

unsigned long lastTime = 0;

// função de correção de brilho (gamma)
int corrigirBrilho(int valor) {
  float normal = valor / 1023.0;
  float gamma = 2.2;  // ajuste perceptual
  int corrigido = pow(normal, gamma) * 1023;
  return corrigido;
}

String pagina() {
  return R"====(
<!DOCTYPE html>
<html>
<head>
<meta name="viewport" content="width=device-width, initial-scale=1">
<style>
  body {
    background: #0f172a;
    color: white;
    font-family: Arial;
    text-align: center;
  }

  .box {
    background: #1e293b;
    padding: 20px;
    border-radius: 15px;
    width: 320px;
    margin: auto;
    margin-top: 40px;
    box-shadow: 0px 0px 20px rgba(0,0,0,0.5);
  }

  .slider {
    width: 90%;
  }

  .blue::-webkit-slider-thumb {
    background: #3b82f6;
  }

  .red::-webkit-slider-thumb {
    background: #ef4444;
  }
</style>
</head>

<body>

<div class="box">
  <h1>Controle ESP8266</h1>

  <p id="btxt">Brilho: 0</p>
  <input type="range" min="0" max="1023" value="0"
         class="slider blue" id="brilho">

  <p id="ftxt">Frequência: 0 Hz</p>
  <input type="range" min="0" max="10" value="0"
         class="slider red" id="freq">
</div>

<script>
let brilho = document.getElementById("brilho");
let freq = document.getElementById("freq");

let btxt = document.getElementById("btxt");
let ftxt = document.getElementById("ftxt");

brilho.oninput = function() {
  btxt.innerHTML = "Brilho: " + this.value;
  fetch("/setB?b=" + this.value);
}

freq.oninput = function() {
  ftxt.innerHTML = "Frequência: " + this.value + " Hz";
  fetch("/setF?f=" + this.value);
}
</script>

</body>
</html>
)====";
}

void handleRoot() {
  server.send(200, "text/html", pagina());
}

void setBrilho() {
  if (server.hasArg("b")) {
    brilho = server.arg("b").toInt();
  }
  server.send(200, "text/plain", "OK");
}

void setFreq() {
  if (server.hasArg("f")) {
    freq = server.arg("f").toInt();
  }
  server.send(200, "text/plain", "OK");
}

void aplicarLED(int valor) {
  int corrigido = corrigirBrilho(valor);
  analogWrite(2, 1023 - corrigido);
}

void setup() {
  pinMode(2, OUTPUT);

  WiFi.softAP("ESP_CONTROL");

  server.on("/", handleRoot);
  server.on("/setB", setBrilho);
  server.on("/setF", setFreq);

  server.begin();
}

void loop() {
  server.handleClient();

  if (freq == 0) {
    aplicarLED(brilho);
    return;
  }

  unsigned long interval = 1000 / (freq * 2);

  if (millis() - lastTime >= interval) {
    lastTime = millis();
    ledState = !ledState;

    if (ledState) {
      aplicarLED(brilho);
    } else {
      analogWrite(2, 1023);
    }
  }
}