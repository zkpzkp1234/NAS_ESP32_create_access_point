//install the library "ESP Async WebServer by ESP32Async" v3.8.0
//install the library "Async TCP by ESP32Async" v3.4.7

#include <WiFi.h>
#include <SPI.h>
// #include <SD.h>
#include <ESPAsyncWebServer.h>
#include "SD_MMC.h"
int clk = 14;
int cmd = 15;
int d0 = 2;
int d1 = 4;
int d2 = 12;
int d3 = 13;  //

// Define SD Card pins
// #define SD_CS 5
// #define SD_SCK 18
// #define SD_MOSI 23
// #define SD_MISO 19

// Wi-Fi Access Point credentials
const char *ap_ssid = "ESP32_NAS";
const char *ap_password = "zkpzkp1234";

// Web server on port 80
AsyncWebServer server(80);

// Handle File Upload
File uploadFile;

void handleUpload(AsyncWebServerRequest *request, String filename, size_t index, uint8_t *data, size_t len, bool final) {
  if (index == 0) {
    uploadFile = SD_MMC.open("/" + filename, FILE_WRITE);
  }
  if (uploadFile) {
    uploadFile.write(data, len);
  }
  if (final) {
    uploadFile.close();
    request->send(200, "text/plain", "Upload Complete");
  }
}

void setup() {
  Serial.begin(115200);

  // Static IP Address for ESP32 in AP mode
  IPAddress local_IP(192, 168, 4, 1);
  IPAddress gateway(192, 168, 4, 1);
  IPAddress subnet(255, 255, 255, 0);

  // Set up ESP32 as an Access Point (AP)
  WiFi.softAP(ap_ssid, ap_password);
  Serial.println("\nWiFi AP Started!");
  Serial.print("AP IP Address: ");
  Serial.println(WiFi.softAPIP());

  // if (!SD.begin(SD_CS)) {
  //   Serial.println("SD Card Mount Failed");
  //   return;
  // }
  if(! SD_MMC.setPins(clk, cmd, d0, d1, d2, d3)){
       Serial.println("Pin change failed!");
       return;
    }

  if (!SD_MMC.begin()) {
    Serial.println("SD Card Mount Failed");
    return;
  }

  uint8_t cardType = SD_MMC.cardType();

  if (cardType == CARD_NONE) {
    Serial.println("No SD_MMC card attached");
    return;
  }

  // Serve index.html if it exists
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
    if (SD_MMC.exists("/index.html")) {
      request->send(SD_MMC, "/index.html", "text/html");
    } else {
      request->send(404, "text/plain", "index.html not found");
    }
  });

  // Serve files
  server.on("/files", HTTP_GET, [](AsyncWebServerRequest *request) {
    String fileList = "<h2>File List</h2><ul>";
    File root = SD_MMC.open("/");
    File file = root.openNextFile();
    while (file) {
      fileList += "<li><a href='/download?file=" + String(file.name()) + "'>" + String(file.name()) + "</a> <button onclick='deleteFile(\"" + String(file.name()) + "\")'>Delete</button></li>";
      file = root.openNextFile();
    }
    fileList += "</ul>";
    request->send(200, "text/html", fileList);
  });

  // Download files
  server.on("/download", HTTP_GET, [](AsyncWebServerRequest *request) {
    if (request->hasParam("file")) {
      String filename = "/" + request->getParam("file")->value();
      if (SD_MMC.exists(filename)) {
        AsyncWebServerResponse *response = request->beginResponse(SD_MMC, filename, "application/octet-stream");
        response->addHeader("Content-Disposition", "attachment; filename=\"" + request->getParam("file")->value() + "\"");
        request->send(response);
      } else {
        request->send(404, "text/plain", "File not found");
      }
    } else {
      request->send(400, "text/plain", "Missing file parameter");
    }
  });


  // Delete files
  server.on("/delete", HTTP_GET, [](AsyncWebServerRequest *request) {
    if (request->hasParam("file")) {
      String filename = "/" + request->getParam("file")->value();
      if (SD_MMC.exists(filename)) {
        SD_MMC.remove(filename);
        request->send(200, "text/plain", "File Deleted");
      } else {
        request->send(404, "text/plain", "File not found");
      }
    }
  });

  // Handle file uploads
  server.on(
    "/upload", HTTP_POST, [](AsyncWebServerRequest *request) {
      request->send(200, "text/plain", "Upload Complete");
    },
    handleUpload);

  server.begin();
}

void loop() {}
