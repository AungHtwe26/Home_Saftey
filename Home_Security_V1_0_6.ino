//blynk 
// #define BLYNK_TEMPLATE_ID "TMPL6yVu57ixp"
// #define BLYNK_TEMPLATE_NAME "Home Safety "
// #define BLYNK_AUTH_TOKEN "Q_jJSwsiTehZqKEdvOMxUEGMIUno9Z1r"


#define SIM900A_SERIAL_RX 16
#define SIM900A_SERIAL_TX 17

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>
#include <HardwareSerial.h> 
#include <WiFi.h>
#include <WiFiManager.h>
#include <WiFiClient.h>
#include <Preferences.h>
#include <HTTPClient.h>
// #include <BlynkSimpleEsp32.h>
WiFiManager wm;
// BlynkTimer timer;
Preferences preferences;
HardwareSerial sim900a(2); // Use UART2
// Phone number to receive alerts (with country code)
String PHONE_NUMBER = "+959671214809";//951066372
// ThingSpeak settings
const char* thingSpeakServer = "http://api.thingspeak.com/update";
String apiKey = "CRRKVHLWLFHWX6YR"; // Replace with your API key
// Your WiFi credentials
// char ssid[] = "HOME_SAFETY";
// char password[] = "88888888";
char save_ssid[] = "";
char save_pass[] = "";
String get_ssid,get_pass;
// Blynk auth token
// char auth[] = BLYNK_AUTH_TOKEN;
// OLED Display Setup (128x64)
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

//Button pins
#define up_button 35
#define down_button 18
#define enter_button 32
#define alarmOn_Off 2
//Buzzer pin
#define Buzzer_pin 27//
// DHT11 Setup
#define DHTPIN 4      // GPIO4
#define DHTTYPE DHT11 // DHT11 Sensor
DHT dht(DHTPIN, DHTTYPE);
// Flame Sensor (Digital)
#define FLAME_PIN 5   // GPIO5 (returns LOW when flame detected)

// MQ-2 Gas Sensor (Analog)
#define GAS_PIN 34    // GPIO34 (Analog Input)

// timer variables 
uint32_t select_tmr, enter_tmr;
// flags
bool setting_flag,wifi_config_flag,alarm_config_flag,enter_check_flag,temp_set_flag,
humi_set_flag,gas_set_flag,over_under_save_flag,over_under_exit_flag,over_under_value_flag,
short_press_flag,short_press_display_flag,temp_sms_flag,humi_sms_flag,flame_sms_flag,gas_sms_flag;
float temperature,humidity;
int gasValue,flame_value;
bool WiFi_connect_flag;
bool flameDetected;
bool blynk_noti_flag;
bool fgalert_message;
bool wifiStatus;
// counters
char setting_cnt,wifi_setting_cnt,alarm_setting_cnt;
// over/under variables
uint32_t temp_over,temp_under,temperature_over,temperature_under,humi_over,humi_under,gas_over,gas_under,temp_value,over_under_cnt;

void setup() {
  Serial.begin(115200);
  sim900a.begin(9600, SERIAL_8N1, SIM900A_SERIAL_RX, SIM900A_SERIAL_TX);
  preferences.begin("wifi-config", false);
  loadCredentials();
  WiFi.mode(WIFI_STA); // Explicitly set to station mode
  WiFi.reconnect();    //reconnect WiFi
  if(connectToWiFi()){
    // Blynk.config(auth);
    // Blynk.config(auth, "blynk.cloud", 8080);
    // if(Blynk.connect(3000)){
    //   Serial.println("Blynk connected");
    //   sendSMS("Blynk connected");
    // }else{
    //   Serial.println("Blynk not connected");
    //   sendSMS("Blynk not connected");
    // }
    Serial.println("wifi connected ok");
    sendSMS("WIFI connected!");
    wifiStatus = 1;
    WiFi_connect_flag = 1;
  }else{
    Serial.println("wifi not connected ok");
    sendSMS("WIFI not connected!");
    wifiStatus = 0;
    WiFi_connect_flag = 0;
  }
  // Initialize OLED
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("SSD1306 allocation failed"));
    while(1);
  }
  // display.display();
  delay(2000);
  display.clearDisplay();
  
  // Initialize DHT11
  dht.begin();
  
  // Set Flame Sensor as INPUT
  pinMode(FLAME_PIN, INPUT);
  pinMode(Buzzer_pin, OUTPUT);
  pinMode(up_button, INPUT);
  pinMode(enter_button, INPUT);
  pinMode(down_button, INPUT);
  pinMode(alarmOn_Off, INPUT);
  // Send data every 2 seconds
  // timer.setInterval(2000L, sendSensorData);
}

void loop() {
  // ____________Read Sensors________________________
  temperature = dht.readTemperature();   // °C
  humidity = dht.readHumidity();  // %
  flameDetected = !(digitalRead(FLAME_PIN)); // LOW = flame detected
  if(flameDetected){
    flame_value = 5;
  }else{
    flame_value = 0;
  }
  // int temp_gas_value = analogRead(GAS_PIN);   // 0-4095 (higher = more gas)
  gasValue = gas_level_cal(analogRead(GAS_PIN));
  // int gasValue = analogRead(GAS_PIN);
  //_____________checking button for entering setting mode______________
  enter_tmr = millis() + 4000; // adding long press wati time
  while(digitalRead(enter_button)){
    if(enter_tmr < millis()){
      drawTable();
      setting_flag = 0;
      over_under_value_flag = 1;
    }else if((enter_tmr - 2000) < millis()){
      display.clearDisplay();
      display.setTextSize(1);
      display.setTextColor(SSD1306_WHITE);
      // Display setting mode
      display.setCursor(0, 0);
      display.println("   Setting Mode");display.println("");
      display.print("=>1:"); display.println("Wifi Config");display.println("");
      display.print("  2:"); display.println("ALarm Ranges");display.println("");
      display.print("  3:"); display.println("Exit");
      display.display();
      setting_flag = 1;
    }
  }

  if(setting_flag){  // entring setting mode
    digitalWrite(Buzzer_pin, LOW); // buzzer off for setting mode
    // noTone(Buzzer_pin);
    setting_mode();
    if(wifi_config_flag){
      // call wifi configure setting 
      wifi_config_setting();
    }else if(alarm_config_flag){
      //call alarm setting
      alarm_range_setting();
      fgalert_message = 1;        // to block send SMS at initial state
    }
  }
  //_____________Checking for alarm system_____________
  if(((temperature < temperature_under) || (temperature > temperature_over) || (humidity > humi_over) || (humidity < humi_under) || (flameDetected) || (gasValue >= gas_over))){
    if((digitalRead(alarmOn_Off)) && (fgalert_message)){
      digitalWrite(Buzzer_pin, HIGH);
    }else{
      digitalWrite(Buzzer_pin, LOW);
    }
    if(fgalert_message){
      alert_message();
      // Serial.println("message sent!");
    }
    // tone(Buzzer_pin, 100); // tone control 0-100
  }
  normal_display(temperature, humidity, flameDetected, gasValue);
  sendToData_tingspeak();
  // Blynk.run();
  // timer.run();
  // Print to Serial Monitor
  // Serial.print("Temperature: "); Serial.print(temp); Serial.println("°C");
  // Serial.print("Humidity: "); Serial.print(humidity); Serial.println("%");
  // Serial.print("Flame: "); Serial.println(flameDetected ? "DETECTED!" : "Safe");
  // Serial.print("Gas Level: "); Serial.println(gasValue);
  // Serial.println("---------------------");
}
//_______________thingspeak
void sendToThingSpeak(float temp, float hum, int gas) {
  HTTPClient http;
  
  // Construct the URL with all three field values
  String url = thingSpeakServer;
  url += "?api_key=" + apiKey;
  url += "&field1=" + String(temp);
  url += "&field2=" + String(hum);
  url += "&field3=" + String(gas);
  url += "&field4=" + String(flame_value);
  Serial.println("Sending to ThingSpeak: " + url);
  
  http.begin(url);
  int httpResponseCode = http.GET();
  
  if (httpResponseCode > 0) {
    Serial.print("ThingSpeak update successful. HTTP Code: ");
    Serial.println(httpResponseCode);
    String response = http.getString();
    Serial.println("Entry ID: " + response);
  } else {
    Serial.print("Error sending to ThingSpeak. Code: ");
    Serial.println(httpResponseCode);
  }
  http.end();
}
//Alarm Message
void alert_message(){
  if((temperature < temperature_under) && (temp_sms_flag == 0)){
    sendSMS("The current temperature has fallen below the minimum limit of 20°C. Please take necessary action.");
  }
  if((temperature > temperature_over) && (temp_sms_flag == 0)){
    sendSMS("The current temperature has risen above the maximum limit of 25°C. Please take necessary action.");
  }
  if((humidity > humi_over) && (humi_sms_flag == 0)){
    sendSMS("The current humidity level is above the recommended maximum of 50%. Please take necessary action.");
  }
  if((humidity < humi_under) && (humi_sms_flag == 0)){
    sendSMS("The current humidity level of is below the recommended minimum of 30%. Please take necessary action.");
  }
  if((gasValue >= gas_over) && (gas_sms_flag == 0)){
    sendSMS("Gas has been detected at dangerous level. Please take necessary action");
  }
  if((flameDetected) && (flame_sms_flag == 0)){
    sendSMS("Flame sensor has been triggered! Please take necessary action");
  }
  
  if((temperature < temperature_under) || (temperature > temperature_over)){
    temp_sms_flag = 1;
  }else{
    temp_sms_flag = 0;
  }
  if((humidity > humi_over) || (humidity < humi_under)){
    humi_sms_flag = 1;
  }else{
    humi_sms_flag = 0;
  }
  if(gasValue >= gas_over){
    gas_sms_flag = 1;
  }else{
    gas_sms_flag = 0;
  }
  if(flameDetected){
    flame_sms_flag = 1;
  }else{
    flame_sms_flag = 0;
  }
}
// Load WiFi credentials from Preferences
void loadCredentials() {
  String savedSSID = preferences.getString("ssid", "");
  String savedPASS = preferences.getString("password", "");
  
  if (savedSSID.length() > 0) {
    savedSSID.toCharArray(save_ssid, sizeof(save_ssid));
    savedPASS.toCharArray(save_pass, sizeof(save_pass));
    Serial.println("Loaded credentials from Preferences:");
    Serial.print("SSID: "); Serial.println(save_ssid);
    Serial.print("Password: "); Serial.println(save_pass);
  } else {
    Serial.println("No saved credentials found");
  }
}

// Function to send AT commands to SIM900A
String sendATCommand(String command) {
  Serial.print("Sending: ");
  Serial.println(command);
  
  sim900a.println(command);
  
  // Wait for response
  delay(500);
  
  // Read response
  String response = "";
  while (sim900a.available()) {
    response += char(sim900a.read());
  }
  
  Serial.print("Response: ");
  Serial.println(response);
  
  return response;
}

// Function to send SMS
void sendSMS(String message) {
  // Serial.println("Sending SMS...");
  
  // Set SMS mode to text
  sendATCommand("AT+CMGF=1");
  delay(500);
  
  // Set the phone number
  sendATCommand("AT+CMGS=\"" + PHONE_NUMBER + "\"");
  delay(500);
  
  // Send the message content
  sim900a.print(message);
  delay(500);
  
  // Send Ctrl+Z to indicate end of message (ASCII 26)
  sim900a.write(26);
  delay(500);
  
  // Serial.println("SMS sent!");
}

// Connect to WiFi
bool connectToWiFi() {
  // Serial.print("Connecting to ");
  // Serial.println(save_ssid);
  
  WiFi.begin(save_ssid, save_pass);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    // Serial.print(".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    // Serial.println("\nConnected!");
    // Serial.print("IP address: ");
    // Serial.println(WiFi.localIP());
    // configMode = false;
    return true;
  } else {
    // Serial.println("\nFailed to connect");
    return false;
  }
}
void sendToData_tingspeak(){
  if(WiFi.status() == WL_CONNECTED) {
    // Serial.println("\nConnected!");
    // Serial.print("IP address: ");
    // Serial.println(WiFi.localIP());
    // configMode = false;
    sendToThingSpeak(temperature, humidity, gasValue);
    wifiStatus = 1;
    if(WiFi_connect_flag == 0){
      display.clearDisplay();
      display.setTextSize(1);
      display.setTextColor(SSD1306_WHITE);
      display.setCursor(0, 0);
      display.println("WiFi is connected");
      display.display();
      delay(1000);
      sendSMS("WiFi connected");
      // Blynk.config(auth);
      // if(Blynk.connect(3000)){
      //   // Serial.println("Blynk connected");
      //   sendSMS("Blynk connected");
      // }else{
      //   // Serial.println("Blynk not connected");
      //   sendSMS("Blynk not connected");
      // }
      WiFi_connect_flag = 1;
    }
  } else {
    wifiStatus = 0;
    // Serial.println("\nFailed to connect");
    if(WiFi_connect_flag){
      display.clearDisplay();
      display.setTextSize(1);
      display.setTextColor(SSD1306_WHITE);
      display.setCursor(0, 0);
      display.println("WiFi not connected");
      display.display();
      delay(1000);
      sendSMS("WiFi is not connected");
      WiFi_connect_flag = 0;
    }
    
  }
}
// void sendSensorData() {
//   // Send to Blynk
//   Blynk.virtualWrite(V0, temperature);        // Temperature gauge
//   Blynk.virtualWrite(V1, humidity);     // Motion detection (0 or 1)
//   Blynk.virtualWrite(V2, gasValue);         // Light level
//   // if((flameDetected) && (!blynk_noti_flag)){
//   //   Blynk.logEvent("flame_alert", "🔥 FIRE ALERT! Flame detected!");
//   //   blynk_noti_flag = 1;
//   // }else if(flameDetected == 0){
//   //   blynk_noti_flag = 0;
//   // }
//   WiFi_connection_check();
//   // Blynk.virtualWrite(V3, "Sensor OK");        // Status message
//   // Serial.println("Data sent to Blynk!");
// }

int gas_level_cal(int val){
  int gas_temp_val;
  if(val >= 2300){
    gas_temp_val = 7;
  }else if(val >= 2000){
    gas_temp_val = 6;
  }else if(val >= 1800){
    gas_temp_val = 5;
  }else if(val >= 1630){
    gas_temp_val = 4;
  }else if(val >= 1460){
    gas_temp_val = 3;
  }else if(val >= 1290){
    gas_temp_val = 2;
  }else if(val >= 1200){
    gas_temp_val = 1;
  }
  return gas_temp_val;
}
void drawTable() {
  display.clearDisplay();
  // Draw table header
  // display.setCursor(10, 0);
  // display.print("Parameter");
  display.setCursor(65, 0);
  display.print("Over");
  display.setCursor(95, 0);
  display.print("Under");
  
  // Draw horizontal lines
  display.drawLine(0, 10, 128, 10, WHITE); // Below header
  display.drawLine(0, 30, 128, 30, WHITE); // Below first row
  display.drawLine(0, 50, 128, 50, WHITE); // Below second row
  
  // Draw vertical lines
  display.drawLine(60, 10, 60, 64, WHITE); // Between parameter and values
  display.drawLine(100, 10, 100, 64, WHITE); // Between over and under
  
  // Row 1: Gas
  display.setCursor(5, 15);
  display.print("Gas");
  display.setCursor(65, 15);
  display.print(gas_over);
  display.setCursor(105, 15);
  // display.print(gas_under);
  
  // Row 2: Temperature
  display.setCursor(5, 35);
  display.print("Temp");
  display.setCursor(65, 35);
  display.print(temperature_over);display.print("'C");
  display.setCursor(105, 35);
  display.print(temperature_under);display.print("'C");
  
  // Row 3: Humidity
  display.setCursor(5, 55);
  display.print("Humidity");
  display.setCursor(65, 55);
  display.print(humi_over);display.print("%");
  display.setCursor(105, 55);
  display.print(humi_under);display.print("%");
  display.display();
}
void wifi_config_setting(){
  while(wifi_config_flag){
    // enter_tmr = millis() + 4000;
    // if(enter_tmr > millis()){
      display.clearDisplay();
      display.setTextSize(1);
      display.setTextColor(SSD1306_WHITE);
      display.setCursor(0, 0);
      display.println("Connect-> Safety");
      display.println("");
      display.println(" Configure WiFi");
      display.display();
      delay(1000);
      wm.resetSettings();
      // 1. Set the correct WiFi mode
      WiFi.mode(WIFI_STA); // Explicitly set to station mode
    //2. Disconnect and clear any previous saved WiFi connections
    //The 'true' argument erases the stored credentials from the ESP's flash.
    WiFi.disconnect(true);
      // Optional: Add a small delay to let the disconnect process complete
    delay(1000);
    wm.autoConnect("Home Safety");
    loadCredentials();
    WiFi.reconnect();
    if(connectToWiFi()){
      // Blynk.config(auth);
      // if(Blynk.connect(3000)){
      //   Serial.println("Blynk connected");
      //   sendSMS("Blynk connected");
      // }else{
      //   Serial.println("Blynk not connected");
      //   sendSMS("Blynk not connected");
      // }
      sendSMS("WiFi connected!");
      Serial.println("wifi connected ok");
    }else{
      sendSMS("WiFi not connected!");
      Serial.println("wifi not connected ok");
    }
    // // }else if((enter_tmr - 3000) > millis()){
    //   display.clearDisplay();
    //   display.setTextSize(1);
    //   display.setTextColor(SSD1306_WHITE);
    //   display.setCursor(0, 0);
    //   display.println("Searching..");
    //   display.display();
    //   delay(1000);
    // // }else if((enter_tmr - 2000) > millis()){
    //   display.clearDisplay();
    //   display.setTextSize(1);
    //   display.setTextColor(SSD1306_WHITE);
    //   display.setCursor(0, 0);
    //   display.println("Searching...");
    //   display.display();
    //   delay(1000);
    // // }else if((enter_tmr - 1000) > millis()){
    //   display.clearDisplay();
    //   display.setTextSize(1);
    //   display.setTextColor(SSD1306_WHITE);
    //   display.setCursor(0, 0);
    //   display.println("Searching....");
    //   display.display();
    //   delay(1000);
    // // }else{
    //   display.clearDisplay();
    //   display.setTextSize(1);
    //   display.setTextColor(SSD1306_WHITE);
    //   display.setCursor(0, 0);
    //   display.println("Searching.....");
    //   display.display();
    //   delay(1000);

      wifi_config_flag = 0;
    // }
    // to get ssid and password
  }
}
void alarm_range_setting(){
  while(alarm_config_flag){
    enter_tmr = millis() + 3000;
    enter_check_flag = 1;
    short_press_flag = 1;
    short_press_display_flag = 0;
    while(digitalRead(enter_button)){
      if((enter_tmr < millis()) && (enter_check_flag)){
        enter_check_flag = 0;
        if((short_press_display_flag) && (alarm_setting_cnt == 0)){
          alarm_setting_cnt = 3;
          short_press_display_flag = 0;
        }else{
          alarm_setting_cnt--;
        }
        if(alarm_setting_cnt == 0){   // for temperature
          temp_set_flag = 1;
          temp_over = temperature_over;
          temp_under = temperature_under;
          alarm_enter_display(alarm_setting_cnt);
          over_under_set();
        }else if(alarm_setting_cnt == 1){  // for humidity
          humi_set_flag = 1;
          temp_over  = humi_over;
          temp_under = humi_under;
          alarm_enter_display(alarm_setting_cnt);
          over_under_set();
        }else if(alarm_setting_cnt == 2){ // for gas
          gas_set_flag = 1;
          temp_over = gas_over;
          alarm_enter_display(alarm_setting_cnt);
          over_under_set();
        }else if(alarm_setting_cnt == 3){ // to exit
          alarm_config_flag = 0;
          alarm_enter_display(alarm_setting_cnt);
          alarm_setting_cnt = 0;
        }
      }else if(((enter_tmr - 2955) < millis()) && (short_press_flag)){
        short_press_flag = 0;
        short_press_display_flag = 1;
        alarm_setting_cnt++;
        if(alarm_setting_cnt > 3){
          alarm_setting_cnt = 0;
        }
      }
    }
    if(short_press_display_flag || over_under_exit_flag){
      over_under_exit_flag = 0;
      alarm_select_display(alarm_setting_cnt);
    }
  }
}


void over_under_set(){
  if(temp_set_flag){  // to get old temperature over value
      temp_value = temperature_over;
  }else if(humi_set_flag){ // to get old humi over value
      temp_value = humi_over;
  }else if(gas_set_flag){  // to get old gas over value
      temp_value = gas_over;
  }
  while(temp_set_flag || humi_set_flag || gas_set_flag){
    //to add over,under points
    if(digitalRead(up_button)){
      unsigned long int press_tmr = millis();
      while(digitalRead(up_button));  //to skip long press and  switch debounce
        temp_value++;
      if((gas_set_flag) && (temp_value > 10)){ // gas value limit
        temp_value = 0;
      }else if(temp_value > 70){ // temp,humi value limit
        temp_value = 0;
      }
    }
    if(digitalRead(down_button)){
      while(digitalRead(down_button));  //to skip long press and  switch debounce
     if(temp_value > 0){
        temp_value--;
      }
    }
    enter_tmr = millis() + 3000;
    while(digitalRead(enter_button)){
      if(enter_tmr < millis()){
        over_under_save_flag = 1;
        display.clearDisplay();
        display.setTextSize(1);
        display.setTextColor(SSD1306_WHITE);
        display.setCursor(0, 0);
        display.println("successfully Saved!");display.println("");
        display.display();
      }
    }
    if(over_under_cnt == 0){
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0);
    if(temp_set_flag){
    temperature_over = temp_value;
    display.println("   Temperature");display.println("");
    }else if(humi_set_flag){
    humi_over = temp_value;
    display.println("   Humidity");display.println("");
    }else if(gas_set_flag){
    gas_over = temp_value;
    display.println("   Gas");display.println("");
    }
    if(gas_set_flag){
      display.print("Over_value :"); display.println(temp_value);display.println("");
    }else if(temp_set_flag){
      display.print("=>Over_value :"); display.println(temp_value);display.println("");
      display.print("  Under_value:"); display.println(temperature_under);display.println("");
    }else if(humi_set_flag){
      display.print("=>Over_value :"); display.println(temp_value);display.println("");
      display.print("  Under_value:"); display.println(humi_under);display.println("");
    }
    // display.print("  Exit");
    display.display();
    }else if(over_under_cnt == 1){
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0);
    if(temp_set_flag){
    temperature_under = temp_value;
    display.println("   Temperature");display.println("");
    }else if(humi_set_flag){
    humi_under = temp_value;
    display.println("   Humidity");display.println("");
    }
    if(temp_set_flag){
      display.print("  Over_value :"); display.println(temperature_over);display.println("");
      display.print("=>Under_value:"); display.println(temp_value);display.println("");
    }else if(humi_set_flag){
      display.print("  Over_value :"); display.println(humi_over);display.println("");
      display.print("=>Under_value:"); display.println(temp_value);display.println("");
    }
    
    // display.print("  Exit");
    display.display();
    }

   if(over_under_save_flag){
      over_under_save_flag = 0;
      if(temp_set_flag){  // to get old temperature under value
        temp_value = temperature_under;
      }else if(humi_set_flag){ // to get old humi under value
        temp_value = humi_under;
      }
      if(gas_set_flag){
        over_under_cnt += 2; // to skip under value set for gas value
      }else {
        over_under_cnt++;
      }
    }

    if(over_under_cnt > 1){
      temp_set_flag = 0; // goback next setting or exit
      humi_set_flag = 0;
      gas_set_flag  = 0;
      over_under_cnt= 0;
      alarm_setting_cnt++;
      if(alarm_setting_cnt > 3){
          alarm_setting_cnt = 0;
      }
      over_under_exit_flag = 1; // to goback alarm setting after saving over/under value
    }
  }
}

void setting_mode(){
  while(setting_flag){ 
    enter_tmr = millis() + 3000; // adding long press wati time (3s)
    short_press_flag = 1;
    short_press_display_flag = 0;
    while(digitalRead(enter_button)){         // checking long press
      if((enter_tmr < millis()) && (setting_flag)){
        setting_cnt--; // to subtract 1 from short press
        short_press_display_flag = 0;
        if(setting_cnt == 0){
          wifi_config_flag = 1;
          setting_flag = 0; // clear setting flag
          setting_enter_display(setting_cnt);
        }else if(setting_cnt == 1){
          alarm_config_flag = 1;
          setting_flag = 0; // clear setting flag
          setting_enter_display(setting_cnt);
        }else if(setting_cnt == 2){
          setting_flag = 0;
          setting_enter_display(setting_cnt);
        }
      }else if(((enter_tmr - 2955) < millis()) && (short_press_flag)){ // checking short press
        short_press_flag = 0;
        short_press_display_flag = 1;
        setting_cnt++;
        if(setting_cnt > 2){
          setting_cnt = 0;
        }
      }
    }
    if(short_press_display_flag){   //display update when setting select changes
      setting_select_display(setting_cnt);
    }
  }
  setting_cnt = 0; // clear setting_cnt to restrart from 1
}
void alarm_enter_display(int selection){
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  switch(selection){
    case 0:
      display.println("   Temperature");display.println("");
      display.print("=>Over_value :"); display.println(temp_over);display.println("");
      display.print("  Under_value:"); display.println(temp_under);display.println("");
      break;
    case 1:
      display.println("   Humidity");display.println("");
      display.print("=>Over_value :"); display.println(temp_over);display.println("");
      display.print("  Under_value:"); display.println(temp_under);display.println("");
      break;
    case 2:
      display.println("   Gas");display.println("");
      display.print("Over_value :"); display.println(temp_over);display.println("");
      // display.print("  Under_value:"); display.println(temp_under);display.println("");
      break;
    case 3:
      display.println("Exiting");
      break;
  }
  display.display();
}
void alarm_select_display(int selection){
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  switch(selection){
    case 0:
      display.print("=>1:"); display.println("Temperature");display.println("");
      display.print("  2:"); display.println("Humidity");display.println("");
      display.print("  3:"); display.println("Gas");display.println("");
      display.print("  4:"); display.println("Exit");
      break;
    case 1:
      display.print("  1:"); display.println("Temperature");display.println("");
      display.print("=>2:"); display.println("Humidity");display.println("");
      display.print("  3:"); display.println("Gas");display.println("");
      display.print("  4:"); display.println("Exit");
      break;
    case 2:
      display.print("  1:"); display.println("Temperature");display.println("");
      display.print("  2:"); display.println("Humidity");display.println("");
      display.print("=>3:"); display.println("Gas");display.println("");
      display.print("  4:"); display.println("Exit");
      break;
    case 3:
      display.print("  1:"); display.println("Temperature");display.println("");
      display.print("  2:"); display.println("Humidity");display.println("");
      display.print("  3:"); display.println("Gas");display.println("");
      display.print("=>4:"); display.println("Exit");
      break;
  }
  display.display();
}

void setting_enter_display(int selection){
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  switch(selection){
    case 0:
      display.println("   Wifi_Configure");display.println("");
      break;
    case 1:
      display.print("=>1:"); display.println("Temperature");display.println("");
      display.print("  2:"); display.println("Humidity");display.println("");
      display.print("  3:"); display.println("Gas");display.println("");
      display.print("  4:"); display.println("Exit");
      break;
    case 2:
      display.println("   Exit ");display.println("");
      break;
  }
  display.display();
}
void setting_select_display(int selection){
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  switch(selection){
    case 0:
      display.println("   Setting Mode");display.println("");
      display.print("=>1:"); display.println("Wifi Config");display.println("");
      display.print("  2:"); display.println("ALarm Ranges");display.println("");
      display.print("  3:"); display.println("Exit");
      break;
    case 1:
      display.println("   Setting Mode");display.println("");
      display.print("  1:"); display.println("Wifi Config");display.println("");
      display.print("=>2:"); display.println("ALarm Ranges");display.println("");
      display.print("  3:"); display.println("Exit");
      break;
    case 2:
      display.println("   Setting Mode");display.println("");
      display.print("  1:"); display.println("Wifi Config");display.println("");
      display.print("  2:"); display.println("ALarm Ranges");display.println("");
      display.print("=>3:"); display.println("Exit");
      break;
  }
  display.display();
}

void normal_display(float temp, float humi, bool flame, int gas){
  // Clear the display
  display.clearDisplay();
  
  // Display WiFi status with icon
  display.setTextSize(1);
  display.setCursor(0, 0);
  
  if (wifiStatus) {
    // Draw WiFi icon (simplified)
    display.drawCircle(120, 4, 2, SSD1306_WHITE);
    display.drawCircle(120, 4, 4, SSD1306_WHITE);
    display.drawCircle(120, 4, 6, SSD1306_WHITE);
    display.drawLine(120, 0, 120, 2, SSD1306_WHITE);
    display.setCursor(100, 0);
    // display.print(wifiRSSI);
  } else {
    // Draw disconnected WiFi icon
    display.drawCircle(120, 4, 2, SSD1306_WHITE);
    display.drawCircle(120, 4, 4, SSD1306_WHITE);
    display.drawLine(118, 0, 122, 6, SSD1306_WHITE);
    display.drawLine(122, 0, 118, 6, SSD1306_WHITE);
  }
  
  // Display temperature and humidity
  display.setCursor(0, 10);
  display.print("Temp: ");
  display.print(temp, 1);
  display.println(" C");
  
  display.print("Hum:  ");
  display.print(humi, 1);
  display.println(" %");
  
  // Display gas and flame values
  display.print("Gas:  ");
  display.println(gas);
  
  display.print("Flame: ");
  display.println(flame);
  
  // Display status with appropriate emphasis
  display.setTextSize(1);
  display.setCursor(0, 45);
  display.print("Status: ");
  
  if (flame) {
    display.setTextColor(SSD1306_WHITE);
    display.println("statusMessage");
  } else {
    display.setTextColor(SSD1306_BLACK, SSD1306_WHITE); // Inverted text for warning
    display.println("statusMessage");
    display.setTextColor(SSD1306_WHITE); // Reset text color
  }
  
  // Display WiFi status text
  display.setCursor(0, 55);
  display.print("WiFi: ");
  display.print(wifiStatus);
  
  // Update display
  display.display();
}
/*
void normal_display(float temp, float humi, bool flame, int gas){
  // Update OLED Display
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  // Display Temperature & Humidity
  display.setCursor(0, 0);
  display.print("Temp: "); display.print(temp); display.println(" C");display.println("");
  display.print("Humidity: "); display.print(humi); display.println(" %");display.println("");
  
  // Display Flame Status
  // display.setCursor(0, 20);
  display.print("Flame: ");
  if(flame) {
    display.setTextColor(SSD1306_WHITE, SSD1306_BLACK); // Highlight if flame detected
    display.println("DETECTED!");display.println("");
  } else {
    display.println("Safe");display.println("");
  }
  
  // Display Gas Level (Bar Graph)
  // display.setCursor(0, 35);
  display.print("Gas: ");
  display.println(gas);display.println("");
  
  // Draw Gas Level Bar
  // int gasBarWidth = map(gas, 0, 4095, 0, 100);
  // display.drawRect(0, 45, 100, 10, SSD1306_WHITE);
  // display.fillRect(0, 45, gasBarWidth, 10, SSD1306_WHITE);
  display.display();
  delay(2000); // Update every 2 seconds
}
*/