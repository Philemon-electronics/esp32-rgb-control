#include <WiFi.h>
#include <WebServer.h>
#include <Adafruit_NeoPixel.h>

// --- Configuration ---
#define RGB_PIN 48
#define NUMPIXELS 1

const char* ssid = "Philemon electronics";
const char* password = "00000001";

Adafruit_NeoPixel pixels(NUMPIXELS, RGB_PIN, NEO_GRB + NEO_KHZ800);
WebServer server(80);

const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>ESP32-S3 RGB Control</title>
  <style>
    body { font-family: Arial, sans-serif; text-align: center; margin-top: 40px; background-color: #222; color: #fff; }
    h1 { margin-bottom: 5px; }
    p { margin-top: 0; color: #aaa; font-size: 14px; }
    .container { padding: 20px; border-radius: 10px; background-color: #333; display: inline-block; box-shadow: 0px 0px 15px rgba(0,0,0,0.5); }
    canvas { cursor: pointer; border-radius: 50%; box-shadow: 0 0 15px rgba(0,0,0,0.8); margin-top: 10px; }
    #colorPreview { width: 40px; height: 40px; border-radius: 50%; margin: 20px auto 10px; border: 2px solid #fff; background-color: #000; }
    .slider-container { margin-top: 20px; }
    input[type=range] { width: 200px; cursor: pointer; accent-color: #888; }
    .slider-label { display: flex; justify-content: space-between; width: 200px; margin: 0 auto; font-size: 12px; color: #aaa; }
  </style>
</head>
<body>
  <div class="container">
    <h1>Color Wheel</h1>
    <p>Design by Philemon Electronics</p>
    
    <canvas id="colorWheel" width="250" height="250"></canvas>
    
    <div id="colorPreview"></div>

    <div class="slider-container">
      <label for="brightnessSlider"><strong>Brightness</strong></label><br>
      <input type="range" id="brightnessSlider" min="0" max="255" value="50" onchange="updateBrightness()" oninput="updateBrightness()">
      <div class="slider-label">
        <span>0%</span>
        <span>100%</span>
      </div>
    </div>
  </div>

  <script>
    const canvas = document.getElementById('colorWheel');
    const ctx = canvas.getContext('2d', { willReadFrequently: true });
    const radius = canvas.width / 2;

    for(let angle = 0; angle < 360; angle++) {
      ctx.beginPath();
      ctx.moveTo(radius, radius);
      ctx.arc(radius, radius, radius, (angle - 1) * Math.PI / 180, (angle + 1) * Math.PI / 180);
      ctx.fillStyle = `hsl(${angle}, 100%, 50%)`;
      ctx.fill();
    }

    const gradient = ctx.createRadialGradient(radius, radius, 0, radius, radius, radius);
    gradient.addColorStop(0, 'rgba(255, 255, 255, 1)'); 
    gradient.addColorStop(1, 'rgba(255, 255, 255, 0)'); 
    
    ctx.fillStyle = gradient;
    ctx.beginPath();
    ctx.arc(radius, radius, radius, 0, 2 * Math.PI);
    ctx.fill();

    canvas.addEventListener('click', function(e) {
      const rect = canvas.getBoundingClientRect();
      const x = e.clientX - rect.left;
      const y = e.clientY - rect.top;
      
      const dist = Math.sqrt(Math.pow(x - radius, 2) + Math.pow(y - radius, 2));
      if(dist > radius) return; 

      const imageData = ctx.getImageData(x, y, 1, 1).data;
      const r = imageData[0];
      const g = imageData[1];
      const b = imageData[2];
      
      document.getElementById('colorPreview').style.backgroundColor = `rgb(${r},${g},${b})`;
      
      fetch(`/set_color?r=${r}&g=${g}&b=${b}`)
        .then(response => console.log("Color sent: R" + r + " G" + g + " B" + b))
        .catch(error => console.error("Error:", error));
    });

    function updateBrightness() {
      const brightnessValue = document.getElementById('brightnessSlider').value;
      fetch(`/set_brightness?v=${brightnessValue}`)
        .then(response => console.log("Brightness updated to " + brightnessValue))
        .catch(error => console.error("Error:", error));
    }
  </script>
</body>
</html>
)rawliteral";


void setup() {
  Serial.begin(115200);
  
  pixels.begin();
  pixels.setBrightness(50);
  pixels.setPixelColor(0, pixels.Color(0, 0, 0));
  pixels.show();

  Serial.println("Setting up Access Point...");
  WiFi.softAP(ssid, password);
  
  IPAddress IP = WiFi.softAPIP();
  Serial.print("AP IP address: ");
  Serial.println(IP);

  server.on("/", HTTP_GET, []() {
    server.send(200, "text/html", index_html);
  });

  server.on("/set_color", HTTP_GET, []() {
    if (server.hasArg("r") && server.hasArg("g") && server.hasArg("b")) {
      int r = server.arg("r").toInt();
      int g = server.arg("g").toInt();
      int b = server.arg("b").toInt();

      pixels.setPixelColor(0, pixels.Color(r, g, b));
      pixels.show();

      Serial.printf("LED changed to R:%d G:%d B:%d\n", r, g, b);
      server.send(200, "text/plain", "Color updated");
    } else {
      server.send(400, "text/plain", "Missing RGB values");
    }
  });

  server.on("/set_brightness", HTTP_GET, []() {
    if (server.hasArg("v")) {
      int v = server.arg("v").toInt();
      
      pixels.setBrightness(v);
      pixels.show();

      Serial.printf("Brightness changed to: %d\n", v);
      server.send(200, "text/plain", "Brightness updated");
    } else {
      server.send(400, "text/plain", "Missing brightness value");
    }
  });

  server.begin();
  Serial.println("HTTP server started");
}

void loop() {
  server.handleClient();
}
