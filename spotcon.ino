#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

const char* ssid = "SSID";
const char* password = "PASS";
int playPauseBtnPin = 23;
int backBtnPin = 22;
int forBtnPin = 21;
int shuffleBtnPin = 19;
int loopBtnPin = 18;
int rotPinCLK = 16;
int rotPinDT = 17;
bool playPauseBtnState = LOW;
bool backBtnState = LOW;
bool forBtnState = LOW;
bool shuffleBtnState = LOW;
bool loopBtnState = LOW;
int lastRotA;
int volume = 100;
WebServer server(5000);
Preferences prefs;

String accessToken = "";
String refreshToken = "";

void handleRoot() {

  String page = "<!DOCTYPE html><html><head>";
  page += "<title>ESP32 Spotify Login</title>";
  page += "</head><body>";

  page += "<button onclick=\"window.location='http://WEBSERVEIP:3000/login'\">";
  page += "Login with Spotify</button>";

  page += "</body></html>";

  server.send(200, "text/html", page);
}

void handleStore() {

  if (server.hasArg("access") && server.hasArg("refresh")) {

    accessToken = server.arg("access");
    refreshToken = server.arg("refresh");

    prefs.begin("spotify", false);
    prefs.putString("access", accessToken);
    prefs.putString("refresh", refreshToken);
    prefs.end();

    Serial.println("Tokens Stored");

    server.send(200, "text/plain", "stored");
  }
}

void setup() {

  Serial.begin(115200);

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  pinMode(playPauseBtnPin, INPUT);
  pinMode(backBtnPin, INPUT);
  pinMode(forBtnPin, INPUT);
  pinMode(shuffleBtnPin, INPUT);
  pinMode(loopBtnPin, INPUT);
  pinMode(rotPinCLK, INPUT_PULLUP);
  pinMode(rotPinDT, INPUT_PULLUP);

  lastRotA = digitalRead(rotPinCLK);
  Serial.println();
  Serial.println("Connected!");

  Serial.print("IP: ");
  Serial.println(WiFi.localIP());

  server.on("/", handleRoot);
  server.on("/store", handleStore);
  server.begin();
}

void pausePlay() {
  HTTPClient http;

  http.begin("https://api.spotify.com/v1/me/player");
  http.addHeader("Authorization", "Bearer " + accessToken);

  int code = http.GET();

  if (code > 0) {

    String payload = http.getString();
    DynamicJsonDocument doc(4096);

    DeserializationError error = deserializeJson(doc, payload);

    if (error) {
      Serial.println("JSON parse failed");
      return;
    }

    bool isPlaying = doc["is_playing"];
    if (isPlaying == 1) {

     http.begin("https://api.spotify.com/v1/me/player/pause");
     http.addHeader("Authorization", "Bearer " + accessToken);
     http.addHeader("Content-Length", "0");
     int code = http.PUT("");

     Serial.print("Pause response: ");
     Serial.println(code);

    } else {

     http.begin("https://api.spotify.com/v1/me/player/play");
     http.addHeader("Authorization", "Bearer " + accessToken);
     http.addHeader("Content-Length", "0");
     int code = http.PUT("");

     Serial.print("Play response: ");
     Serial.println(code);

    }

    http.end();
  } else {
    Serial.println("HTTP request failed");
    Serial.println(code);
  }

  http.end();
}

void shuffleToggle() {

  HTTPClient http;

  http.begin("https://api.spotify.com/v1/me/player");
  http.addHeader("Authorization", "Bearer " + accessToken);

  int code = http.GET();

  if (code > 0) {

    String payload = http.getString();
    DynamicJsonDocument doc(4096);

    DeserializationError error = deserializeJson(doc, payload);

    if (error) {
      Serial.println("JSON parse failed");
      return;
    }

    bool shuffle_state = doc["shuffle_state"];

    http.end();

    if (shuffle_state) {

      http.begin("https://api.spotify.com/v1/me/player/shuffle?state=false");
      http.addHeader("Authorization", "Bearer " + accessToken);
      http.addHeader("Content-Length", "0");
      int code = http.PUT("");

      Serial.print("Shuffle Off response: ");
      Serial.println(code);

    } else {

      http.begin("https://api.spotify.com/v1/me/player/shuffle?state=true");
      http.addHeader("Authorization", "Bearer " + accessToken);
      http.addHeader("Content-Length", "0");
      int code = http.PUT("");

      Serial.print("Shuffle On response: ");
      Serial.println(code);
    }

    http.end();

  } else {

    Serial.println("HTTP request failed");
    Serial.println(code);
    http.end();

  }
}

void skipBack() {
  HTTPClient http;
  Serial.println("Skip back button pressed");
  http.begin("https://api.spotify.com/v1/me/player/previous");
  http.addHeader("Authorization", "Bearer " + accessToken);
  http.addHeader("Content-Length", "0");
  int code = http.POST("");

  if (code > 0) {
   Serial.println("prev success");
   Serial.println(code);
  } else {
    Serial.println("HTTP request failed");
    Serial.println(code);
  }

  http.end();
}

void skipForward() {
  HTTPClient http;
  Serial.println("Skip for button pressed");
  http.begin("https://api.spotify.com/v1/me/player/next");
  http.addHeader("Authorization", "Bearer " + accessToken);
  http.addHeader("Content-Length", "0");
  int code = http.POST("");

  if (code > 0) {
   Serial.println("for success");
   Serial.println(code);
  } else {
    Serial.println("HTTP request failed");
    Serial.println(code);
  }

  http.end();
}
unsigned long tokenExpireTime = millis() + 3500000;

void refreshAccessToken() {

  HTTPClient http;

  http.begin("https://accounts.spotify.com/api/token");

  http.addHeader("Content-Type", "application/x-www-form-urlencoded");

  String body =
      "grant_type=refresh_token"
      "&refresh_token=" + refreshToken +
      "&client_id=SPOTCLIID"
      "&client_secret=SPOTCLISEC";

  int code = http.POST(body);

  Serial.print("HTTP code: ");
  Serial.println(code);

  String payload = http.getString();
  Serial.println(payload);

  if (code == 200) {

    DynamicJsonDocument doc(2048);
    deserializeJson(doc, payload);

    accessToken = doc["access_token"].as<String>();

    prefs.begin("spotify", false);
    prefs.putString("access", accessToken);
    prefs.end();

    Serial.println("Token refreshed!");

    tokenExpireTime = millis() + 3500000;
  }

  http.end();
}

void loopToggle() {

  HTTPClient http;

  http.begin("https://api.spotify.com/v1/me/player");
  http.addHeader("Authorization", "Bearer " + accessToken);

  int code = http.GET();

  if (code > 0) {

    String payload = http.getString();
    DynamicJsonDocument doc(4096);

    DeserializationError error = deserializeJson(doc, payload);

    if (error) {
      Serial.println("JSON parse failed");
      return;
    }

    String repeat_state = doc["repeat_state"];

    http.end();

    if (repeat_state == "off") {

      http.begin("https://api.spotify.com/v1/me/player/repeat?state=track");
      http.addHeader("Authorization", "Bearer " + accessToken);
      http.addHeader("Content-Length", "0");
      int code = http.PUT("");

      Serial.print("Loop Track response: ");
      Serial.println(code);

    } else if(repeat_state == "track"){

      http.begin("https://api.spotify.com/v1/me/player/repeat?state=context");
      http.addHeader("Authorization", "Bearer " + accessToken);
      http.addHeader("Content-Length", "0");
      int code = http.PUT("");

      Serial.print("Loop Track response: ");
      Serial.println(code);
    }else{
      http.begin("https://api.spotify.com/v1/me/player/repeat?state=off");
      http.addHeader("Authorization", "Bearer " + accessToken);
      http.addHeader("Content-Length", "0");
      int code = http.PUT("");

      Serial.print("Loop Track response: ");
      Serial.println(code);
    }

    http.end();

  } else {

    Serial.println("HTTP request failed");
    Serial.println(code);
    http.end();

  }
}

void turnVolumeUp() {
  HTTPClient http;
  if(volume != 100){ 
    int newVolume = volume + 5;
    if (newVolume > 100) newVolume = 100;
     volume = newVolume;
     String url = "https://api.spotify.com/v1/me/player/volume?volume_percent=" + String(newVolume);
     http.begin(url);
     http.addHeader("Authorization", "Bearer " + accessToken);
     http.addHeader("Content-Length", "0");
     int code = http.PUT("");

     Serial.print("volume up response: ");
     Serial.println(code);

     http.end();
    }
}

void turnVolumeDown() {
  HTTPClient http;
  if(volume != 0){ 
    int newVolume = volume - 5;
    if (newVolume < 0) newVolume = 0;
     volume = newVolume;
     String url = "https://api.spotify.com/v1/me/player/volume?volume_percent=" + String(newVolume);
     http.begin(url);
     http.addHeader("Authorization", "Bearer " + accessToken);
     http.addHeader("Content-Length", "0");
     int code = http.PUT("");

     Serial.print("volume up response: ");
     Serial.println(code);

     http.end();
    }
}

void loop() {
  server.handleClient();
  bool currentPSBState = digitalRead(playPauseBtnPin);
  bool currentbackBState = digitalRead(backBtnPin);
  bool currentForBState = digitalRead(forBtnPin);
  bool currentShuffleBState = digitalRead(shuffleBtnPin);
  bool currentloopBtnState = digitalRead(loopBtnPin);
  if (currentPSBState == HIGH && playPauseBtnState == LOW) {
    pausePlay();
  }
  if (currentbackBState == HIGH && backBtnState == LOW) {
    skipBack();
  }
  
  if (currentForBState == HIGH && forBtnState == LOW) {
    skipForward();
  }
  if (currentShuffleBState == HIGH && shuffleBtnState == LOW) {
    shuffleToggle();
  }
  if (currentloopBtnState == HIGH && loopBtnState == LOW) {
    loopToggle();
  }
  if (millis() > tokenExpireTime) {
    refreshAccessToken();
  }
  int currentrotA = digitalRead(rotPinCLK);

  if (currentrotA != lastRotA) {

    if (digitalRead(rotPinDT) != currentrotA) {
      turnVolumeUp();
    } else {
      turnVolumeDown();
    }

  }

  lastRotA = currentrotA;
  playPauseBtnState = currentPSBState;
  backBtnState = currentbackBState;
  forBtnState = currentForBState;
  shuffleBtnState = currentShuffleBState;
  loopBtnState = currentShuffleBState;
}
