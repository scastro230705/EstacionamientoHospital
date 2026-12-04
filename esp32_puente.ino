#include <WiFi.h>
#include <WebServer.h>

const char* ssid = "TU_WIFI";
const char* password = "TU_PASSWORD";

// Pines UART hacia la FPGA (ajusta según tu cableado)
#define RXD2 16
#define TXD2 17
#define BAUD_FPGA 9600

WebServer server(80);
String ultimoEstadoFPGA = "0000"; // Ejemplo: 4 cajones (0=libre, 1=ocupado/reservado)

void enviarComandoFPGA(const String& cmd) {
  Serial2.println(cmd); // Envía por UART 8N1 terminado en \n
  Serial.println("A FPGA -> " + cmd);
}

void handleReservar() {
  if (!server.hasArg("plain")) {
    server.send(400, "application/json", "{\"ok\":false,\"error\":\"Sin body\"}");
    return;
  }

  String body = server.arg("plain");
  // Extracción simple de "cajon" y "minutos" sin librerías extra
  int idxCajon = body.indexOf("\"cajon\":");
  int idxMin   = body.indexOf("\"minutos\":");

  if (idxCajon == -1 || idxMin == -1) {
    server.send(400, "application/json", "{\"ok\":false,\"error\":\"JSON incompleto\"}");
    return;
  }

  int cajon   = body.substring(idxCajon + 8).toInt();
  int minutos = body.substring(idxMin + 10).toInt();

  // Formato de comando claro para la FPGA: R<cajon>:<minutos>
  String cmd = "R" + String(cajon) + ":" + String(minutos);
  enviarComandoFPGA(cmd);

  server.send(200, "application/json", "{\"ok\":true,\"enviado\":\"" + cmd + "\"}");
}

void handleEstado() {
  enviarComandoFPGA("S?");
  String json = "{\"estado\":\"" + ultimoEstadoFPGA + "\"}";
  server.send(200, "application/json", json);
}

void setup() {
  Serial.begin(115200);
  Serial2.begin(BAUD_FPGA, SERIAL_8N1, RXD2, TXD2);

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nIP ESP32: " + WiFi.localIP().toString());

  server.on("/reservar", HTTP_POST, handleReservar);
  server.on("/estado", HTTP_GET, handleEstado);
  server.begin();
}

void loop() {
  server.handleClient();

  // Leer datos que envíe la FPGA por UART
  while (Serial2.available()) {
    String linea = Serial2.readStringUntil('\n');
    linea.trim();
    if (linea.startsWith("EST:")) {
      ultimoEstadoFPGA = linea.substring(4);
    }
  }
}