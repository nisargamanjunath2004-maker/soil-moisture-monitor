#include <SoftwareSerial.h>

SoftwareSerial espSerial(10,11); // RX, TX

const int moisturePin = A0;
const int redLED = 6;
const int greenLED = 7;

String apiKey = "MDGDJWAMYPAEKHW3";
String ssid = "manjulaR";
String password = "12345678";

void sendATCommand(String cmd, int timeout = 2000) {
  Serial.println("Sending: " + cmd);
  espSerial.println(cmd);

  long t = millis();
  while (millis() - t < timeout) {
    while (espSerial.available()) {
      char c = espSerial.read();
      Serial.write(c);
    }
  }
  Serial.println();
}

void setup() {
  Serial.begin(115200);
  espSerial.begin(115200);

  pinMode(redLED, OUTPUT);
  pinMode(greenLED, OUTPUT);

  Serial.println("Starting ESP...");

  sendATCommand("AT", 2000);
  sendATCommand("AT+RST", 3000);
  sendATCommand("AT+CWMODE=1", 2000);

  String cmd = "AT+CWJAP=\"" + ssid + "\",\"" + password + "\"";
  sendATCommand(cmd, 15000);   // WiFi connect

  Serial.println("Setup Done");
}

void loop() {

  int raw = analogRead(moisturePin);
  int moisture = map(raw, 1023, 300, 0, 100);
  moisture = constrain(moisture, 0, 100);

  Serial.print("Moisture: ");
  Serial.println(moisture);

  if (moisture < 30) {
    digitalWrite(redLED, HIGH);
    digitalWrite(greenLED, LOW);
    Serial.println("Soil Dry");
  } else {
    digitalWrite(redLED, LOW);
    digitalWrite(greenLED, HIGH);
    Serial.println("Soil Wet");
  }

  // Connect to ThingSpeak
  sendATCommand("AT+CIPSTART=\"TCP\",\"api.thingspeak.com\",80",3000);

  String httpReq =
    "GET /update?api_key=" + apiKey + "&field1=" + String(moisture) + " HTTP/1.1\r\n" +
    "Host: api.thingspeak.com\r\n" +
    "Connection: close\r\n\r\n";

  sendATCommand("AT+CIPSEND=" + String(httpReq.length()),2000);

  Serial.println("Sending data...");
  espSerial.print(httpReq);

  delay(3000);

  sendATCommand("AT+CIPCLOSE",2000);

  delay(20000);
}
